// SPDX-License-Identifier: GPL-3.0-or-later

#include "startupprofiler.h"
#include "folderview.h"
#include "settings.h"
#include "settingsdialog.h"
#include "startupprofile.h"

#include <KFilePlacesModel>

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace
{
/// The marks of the written profile, by name, in order.
QList<std::pair<QString, double>> writtenMarks(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QList<std::pair<QString, double>> marks;
    const QJsonArray array = QJsonDocument::fromJson(file.readAll().trimmed()).object().value(u"marks"_s).toArray();
    for (const QJsonValue &value : array) {
        marks.append({value.toObject().value(u"name"_s).toString(), value.toObject().value(u"ms"_s).toDouble()});
    }
    return marks;
}

double at(const QList<std::pair<QString, double>> &marks, const QString &name)
{
    for (const auto &[mark, ms] : marks) {
        if (mark == name) {
            return ms;
        }
    }
    return -1;
}
}

class StartupProfilerTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_dir.isValid());
        m_profile = m_dir.filePath(u"profile.jsonl"_s);
        qputenv("OPUSFM_STARTUP_PROFILE", QFile::encodeName(m_profile));
        StartupProfile::begin();
        QVERIFY(StartupProfile::marked(u"main"_s));
    }

    void cleanupTestCase()
    {
        qunsetenv("OPUSFM_STARTUP_PROFILE");
    }

    void optionsFromEnvironment()
    {
        qputenv("OPUSFM_STARTUP_PROFILE_SETTINGS", "1");
        qputenv("OPUSFM_STARTUP_PROFILE_PAGES", "yes");
        qputenv("OPUSFM_STARTUP_PROFILE_QUIT", "0");
        StartupProfiler::Options options = StartupProfiler::optionsFromEnvironment();
        QVERIFY(options.settings);
        QVERIFY(options.pages);
        QVERIFY(!options.quit);

        // Pages are shown only in Preferences.
        qunsetenv("OPUSFM_STARTUP_PROFILE_SETTINGS");
        options = StartupProfiler::optionsFromEnvironment();
        QVERIFY(!options.settings);
        QVERIFY(!options.pages);
        qunsetenv("OPUSFM_STARTUP_PROFILE_PAGES");
        qunsetenv("OPUSFM_STARTUP_PROFILE_QUIT");
    }

    void followsTheWindowPanesAndPreferences()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        for (int i = 0; i < 20; ++i) {
            QFile file(folder.filePath(u"file%1.txt"_s.arg(i)));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }

        QWidget window;
        auto *layout = new QVBoxLayout(&window);
        auto *view = new FolderView(&window);
        layout->addWidget(view);
        connect(view, &FolderView::listingReady, this, [] {
            StartupProfile::mark(u"test/listed"_s);
        });
        KFilePlacesModel places;
        QPointer<SettingsDialog> dialog;
        StartupProfiler::Options options;
        options.settings = true;
        options.pages = true;
        auto *profiler = new StartupProfiler(
            &window,
            [&] {
                dialog = new SettingsDialog(&places, &window);
                dialog->show();
                return dialog.data();
            },
            options,
            &window);
        QSignalSpy finished(profiler, &StartupProfiler::finished);
        view->setUrl(QUrl::fromLocalFile(folder.path()));
        window.show();
        QVERIFY(finished.wait(60000));
        QVERIFY(profiler->isFinished());
        QVERIFY(dialog);
        const QStringList pages = dialog->pageIds();

        // Not quitting, so the profile is written when asked.
        QVERIFY(StartupProfile::finish({{u"label"_s, u"test"_s}}));
        const auto marks = writtenMarks(m_profile);
        QStringList names;
        for (const auto &[name, ms] : marks) {
            names.append(name);
        }
        const QStringList steps{u"main"_s,
                                u"window-exposed"_s,
                                u"window-interactive"_s,
                                u"panes-ready"_s,
                                u"settings-requested"_s,
                                u"settings/begin"_s,
                                u"settings/page:window"_s,
                                u"settings/end"_s,
                                u"settings-constructed"_s,
                                u"settings-exposed"_s,
                                u"settings-ready"_s,
                                u"done"_s};
        double previous = -1;
        for (const QString &step : steps) {
            QVERIFY2(names.contains(step), qPrintable(step + u" in "_s + names.join(u", "_s)));
            QVERIFY2(at(marks, step) >= previous, qPrintable(step));
            previous = at(marks, step);
        }
        // The panes are ready only once the folder is listed.
        QVERIFY(names.contains(u"test/listed"_s));
        QVERIFY(at(marks, u"panes-ready"_s) >= at(marks, u"test/listed"_s));
        // Every page is shown once, in order, after the first is ready.
        QVERIFY(!pages.isEmpty());
        for (const QString &page : pages) {
            QCOMPARE(names.count(u"page:"_s + page), 1);
            QVERIFY(at(marks, u"page:"_s + page) >= at(marks, u"settings-ready"_s));
        }
        QVERIFY(!names.contains(u"panes-timeout"_s));
        QVERIFY(!names.contains(u"settings-timeout"_s));
    }

    // The profile was written by the test above; later marks are still recorded.
    void finishesWithoutADialog()
    {
        QWidget window;
        StartupProfiler::Options options;
        options.settings = true;
        int requests = 0;
        auto *profiler = new StartupProfiler(
            &window,
            [&]() -> QWidget * {
                ++requests;
                return nullptr;
            },
            options,
            &window);
        QSignalSpy finished(profiler, &StartupProfiler::finished);
        window.show();
        QVERIFY(finished.wait(10000));
        QCOMPARE(requests, 1);
        QVERIFY(profiler->isFinished());
        QVERIFY(!StartupProfile::marked(u"settings-timeout"_s));
    }

    void settingsThatNeverAppearTimeOut()
    {
        QWidget window;
        QWidget hidden;
        StartupProfiler::Options options;
        options.settings = true;
        options.timeout = std::chrono::milliseconds(100);
        auto *profiler = new StartupProfiler(
            &window,
            [&]() -> QWidget * {
                return &hidden;
            },
            options,
            &window);
        QSignalSpy finished(profiler, &StartupProfiler::finished);
        window.show();
        QVERIFY(finished.wait(10000));
        QVERIFY(StartupProfile::marked(u"settings-timeout"_s));
        QVERIFY(profiler->isFinished());
    }

private:
    QTemporaryDir m_dir;
    QString m_profile;
};

QTEST_MAIN(StartupProfilerTest)

#include "startupprofilertest.moc"
