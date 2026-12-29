// SPDX-License-Identifier: GPL-3.0-or-later

#include "appimagelauncher.h"
#include "applicationpackagedialog.h"
#include "apppackages.h"
#include "fileoperations.h"
#include "mainwindow.h"
#include "packagetools.h"
#include "settings.h"

#include <KDesktopFile>
#include <KFileItem>
#include <KFilePlacesModel>
#include <KFilePlacesView>
#include <KIO/ListJob>
#include <KIO/StatJob>
#include <KSharedConfig>

#include <QApplication>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

using namespace Qt::StringLiterals;
using AppPackages::Command;
using Choice = AppImageLauncher::Choice;

namespace
{
class FakeTools : public PackageTools
{
public:
    QList<Command> runs;
    QList<Command> launches;

    bool hasProgram(const QString &) const override
    {
        return true;
    }
    void run(const Command &command, const QString &, QObject *, std::function<void(const Result &)> done) override
    {
        runs.append(command);
        done(Result{true, 0, {}});
    }
    void launch(const Command &command, QObject *, std::function<void(const QString &)> done) override
    {
        launches.append(command);
        done({});
    }
};

bool writeFile(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

/// A type 2 AppImage header, enough for its MIME type and identification.
QByteArray appImageBytes()
{
    return QByteArray(
               "\x7f"
               "ELF\x02\x01\x01\x00"
               "AI\x02",
               11)
        + QByteArray(64, '\0');
}

QList<KIO::UDSEntry> list(const QUrl &url)
{
    QList<KIO::UDSEntry> entries;
    KIO::ListJob *job = KIO::listDir(url, KIO::HideProgressInfo);
    QObject::connect(job, &KIO::ListJob::entries, job, [&entries](KIO::Job *, const KIO::UDSEntryList &list) {
        entries += list;
    });
    if (!job->exec()) {
        qWarning() << job->errorString();
    }
    return entries;
}

QStringList names(const QList<KIO::UDSEntry> &entries)
{
    QStringList result;
    for (const KIO::UDSEntry &entry : entries) {
        if (entry.stringValue(KIO::UDSEntry::UDS_NAME) != "."_L1) {
            result.append(entry.stringValue(KIO::UDSEntry::UDS_NAME));
        }
    }
    return result;
}
}

class ApplicationsUiTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        qputenv("KIO_ENABLE_WORKER_THREADS", "0");
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_dir.isValid());
        m_locations = {m_dir.filePath(u"flatpak"_s),
                       m_dir.filePath(u"system-flatpak"_s),
                       m_dir.filePath(u"snap"_s),
                       m_dir.filePath(u"menu"_s),
                       m_dir.filePath(u"icons"_s)};
        // The Applications worker lists these folders, in this order.
        const QString system = m_dir.filePath(u"xdg/applications"_s);
        QVERIFY(writeFile(system + u"/org.kde.kate.desktop"_s, "[Desktop Entry]\nType=Application\nName=Kate\nExec=true\nIcon=kate\n"));
        QVERIFY(writeFile(m_dir.filePath(u"xdg/flatpak/exports/share/applications/org.example.Viewer.desktop"_s),
                          "[Desktop Entry]\nType=Application\nName=Viewer\nExec=true\n"));
        // The fixtures come first; the system folders stay for the MIME database.
        qputenv("XDG_DATA_DIRS",
                (m_dir.filePath(u"xdg"_s) + u':' + m_dir.filePath(u"xdg/flatpak/exports/share"_s) + u":/usr/local/share:/usr/share"_s).toLocal8Bit());
    }

    void init()
    {
        Settings::self()->setDefaults();
        Settings::setAppImageFolder(QUrl::fromLocalFile(m_dir.filePath(u"Applications"_s)));
        Settings::setAppImageReadDetails(false);
        Settings::self()->save();
    }

    void integratedAppImagesRunAtOnce()
    {
        const QString appImage = m_dir.filePath(u"Applications/Integrated.AppImage"_s);
        QVERIFY(writeFile(appImage, appImageBytes()));
        QVERIFY(AppPackages::writeIntegration(appImage, {}, {}, m_locations).isEmpty());
        FakeTools tools;
        auto *launcher = new AppImageLauncher(&tools, m_locations);
        bool asked = false;
        launcher->setQuestion([&asked](const QString &, const QString &, bool *) {
            asked = true;
            return Choice::Cancel;
        });
        QSignalSpy finished(launcher, &AppImageLauncher::finished);
        launcher->open(appImage, nullptr);
        QVERIFY(!asked);
        QCOMPARE(finished.size(), 1);
        QCOMPARE(finished.first().at(0).toString(), appImage);
        QCOMPARE(tools.launches, (QList<Command>{Command{appImage, {}}}));
        QVERIFY(QFileInfo(appImage).isExecutable());
    }

    void integrateAndRunMovesTheAppImage()
    {
        const QString download = m_dir.filePath(u"Downloads/Tool-1.0.AppImage"_s);
        QVERIFY(writeFile(download, appImageBytes()));
        FakeTools tools;
        auto *launcher = new AppImageLauncher(&tools, m_locations);
        QString askedFolder;
        launcher->setQuestion([&askedFolder](const QString &name, const QString &folder, bool *) {
            askedFolder = folder;
            return name == "Tool-1.0"_L1 ? Choice::IntegrateAndRun : Choice::Cancel;
        });
        QSignalSpy finished(launcher, &AppImageLauncher::finished);
        launcher->open(download, nullptr);
        QCOMPARE(finished.size(), 1);
        const QString moved = m_dir.filePath(u"Applications/Tool-1.0.AppImage"_s);
        QCOMPARE(askedFolder, m_dir.filePath(u"Applications"_s));
        QCOMPARE(finished.first().at(0).toString(), moved);
        QVERIFY(!QFile::exists(download));
        QVERIFY(QFileInfo(moved).isExecutable());
        QCOMPARE(AppPackages::integrationFiles(moved, m_locations).size(), 1);
        QCOMPARE(tools.launches, (QList<Command>{Command{moved, {}}}));
        // Without reading details, the runtime isn't run.
        QVERIFY(tools.runs.isEmpty());
    }

    void runOnceChangesNothingElse()
    {
        const QString download = m_dir.filePath(u"Downloads/Once.AppImage"_s);
        QVERIFY(writeFile(download, appImageBytes()));
        FakeTools tools;
        auto *launcher = new AppImageLauncher(&tools, m_locations);
        launcher->setQuestion([](const QString &, const QString &, bool *) {
            return Choice::RunOnce;
        });
        QSignalSpy finished(launcher, &AppImageLauncher::finished);
        launcher->open(download, nullptr);
        QCOMPARE(finished.first().at(0).toString(), download);
        QVERIFY(QFileInfo(download).isExecutable());
        QVERIFY(AppPackages::integrationFiles(download, m_locations).isEmpty());
    }

    void cancelLeavesTheAppImageAndRememberingSkipsTheQuestion()
    {
        const QString download = m_dir.filePath(u"Downloads/Later.AppImage"_s);
        QVERIFY(writeFile(download, appImageBytes()));
        FakeTools tools;
        auto *launcher = new AppImageLauncher(&tools, m_locations);
        launcher->setQuestion([](const QString &, const QString &, bool *) {
            return Choice::Cancel;
        });
        QSignalSpy canceled(launcher, &AppImageLauncher::finished);
        launcher->open(download, nullptr);
        QCOMPARE(canceled.size(), 1);
        QVERIFY(canceled.first().at(0).toString().isEmpty());
        QVERIFY(tools.launches.isEmpty());
        QVERIFY(!QFileInfo(download).isExecutable());

        auto *remembering = new AppImageLauncher(&tools, m_locations);
        remembering->setQuestion([](const QString &, const QString &, bool *remember) {
            *remember = true;
            return Choice::RunOnce;
        });
        remembering->open(download, nullptr);
        QCOMPARE(Settings::appImageOpening(), Settings::EnumAppImageOpening::RunOnce);
        auto *next = new AppImageLauncher(&tools, m_locations);
        bool asked = false;
        next->setQuestion([&asked](const QString &, const QString &, bool *) {
            asked = true;
            return Choice::Cancel;
        });
        next->open(download, nullptr);
        QVERIFY(!asked);
        QCOMPARE(tools.launches.size(), 2);
    }

    void integratingInPlaceWhenMovingIsOff()
    {
        Settings::setAppImageOpening(Settings::EnumAppImageOpening::IntegrateAndRun);
        Settings::setAppImageMoveOnIntegrate(false);
        const QString download = m_dir.filePath(u"Downloads/Stay.AppImage"_s);
        QVERIFY(writeFile(download, appImageBytes()));
        FakeTools tools;
        auto *launcher = new AppImageLauncher(&tools, m_locations);
        QSignalSpy finished(launcher, &AppImageLauncher::finished);
        launcher->open(download, nullptr);
        QCOMPARE(finished.first().at(0).toString(), download);
        QCOMPARE(AppPackages::integrationFiles(download, m_locations).size(), 1);
    }

    void handlesOnlyAppImagesWhileActionsAreOn()
    {
        const QString appImage = m_dir.filePath(u"Downloads/Check.AppImage"_s);
        QVERIFY(writeFile(appImage, appImageBytes()));
        QVERIFY(AppImageLauncher::handles(appImage, u"application/vnd.appimage"_s));
        QVERIFY(AppImageLauncher::handles(appImage, QString()));
        QVERIFY(!AppImageLauncher::handles(m_dir.filePath(u"xdg/applications/org.kde.kate.desktop"_s), QString()));
        Settings::setAppImageActions(false);
        QVERIFY(!AppImageLauncher::handles(appImage, u"application/vnd.appimage"_s));
    }

    void openingAnAppImageFromAPaneAsks()
    {
        const QString appImage = m_dir.filePath(u"Downloads/Pane.AppImage"_s);
        QVERIFY(writeFile(appImage, appImageBytes()));
        QWidget window;
        bool asked = false;
        QTimer::singleShot(0, &window, [&asked] {
            for (QWidget *widget : QApplication::topLevelWidgets()) {
                if (widget->objectName() == "appImageLaunchDialog"_L1 && widget->isVisible()) {
                    asked = widget->findChild<QPushButton *>(u"appImageIntegrate"_s) && widget->findChild<QPushButton *>(u"appImageRunOnce"_s);
                    static_cast<QDialog *>(widget)->reject();
                }
            }
        });
        FileOperations::open(KFileItem(QUrl::fromLocalFile(appImage)), &window);
        QVERIFY(asked);
        QVERIFY(!QFileInfo(appImage).isExecutable());
    }

    void removeAppImageTrashesItAndItsEntry()
    {
        const QString appImage = m_dir.filePath(u"Applications/Remove.AppImage"_s);
        QVERIFY(writeFile(appImage, appImageBytes()));
        QVERIFY(QFile::setPermissions(appImage, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QVERIFY(AppPackages::writeIntegration(appImage, {}, {}, m_locations).isEmpty());
        FakeTools tools;
        ApplicationPackageDialog dialog(appImage, u"application/vnd.appimage"_s, &tools, m_locations);
        dialog.setConfirmation([](const QString &, const QString &, const QString &) {
            return true;
        });
        dialog.trigger(AppPackages::Action::Uninstall);
        QTRY_VERIFY(!dialog.isBusy());
        QVERIFY(!QFile::exists(appImage));
        QVERIFY(AppPackages::integrationFiles(appImage, m_locations).isEmpty());

        // An AppImage without update information says so instead of updating.
        const QString plain = m_dir.filePath(u"Applications/Plain.AppImage"_s);
        QVERIFY(writeFile(plain, appImageBytes()));
        ApplicationPackageDialog update(plain, u"application/vnd.appimage"_s, &tools, m_locations);
        update.setConfirmation([](const QString &, const QString &, const QString &) {
            return true;
        });
        update.trigger(AppPackages::Action::Update);
        QTRY_VERIFY(!update.isBusy());
        QVERIFY(QFile::exists(plain));
    }

    void listsApplicationsThroughKio()
    {
        const QList<KIO::UDSEntry> root = list(QUrl(u"opus-applications:/"_s));
        const QStringList rootNames = names(root);
        QVERIFY2(rootNames.contains(u"distribution"_s), qPrintable(rootNames.join(u", "_s)));
        QVERIFY(rootNames.contains(u"flatpak"_s));
        QVERIFY(rootNames.contains(u"org.kde.kate.desktop"_s));
        QVERIFY(rootNames.contains(u"org.example.Viewer.desktop"_s));
        QVERIFY(!rootNames.contains(u"snap"_s));
        for (const KIO::UDSEntry &entry : root) {
            if (entry.stringValue(KIO::UDSEntry::UDS_NAME) == "org.kde.kate.desktop"_L1) {
                QCOMPARE(entry.stringValue(KIO::UDSEntry::UDS_DISPLAY_NAME), u"Kate"_s);
                QCOMPARE(entry.stringValue(KIO::UDSEntry::UDS_ICON_NAME), u"kate"_s);
                QCOMPARE(entry.stringValue(KIO::UDSEntry::UDS_LOCAL_PATH), m_dir.filePath(u"xdg/applications/org.kde.kate.desktop"_s));
                QCOMPARE(entry.stringValue(KIO::UDSEntry::UDS_MIME_TYPE), u"application/x-desktop"_s);
            }
        }
        QCOMPARE(names(list(QUrl(u"opus-applications:/flatpak"_s))), QStringList{u"org.example.Viewer.desktop"_s});
        const QStringList all = names(list(QUrl(u"opus-applications:/all"_s)));
        QVERIFY(all.contains(u"org.kde.kate.desktop"_s));
        QVERIFY(!all.contains(u"flatpak"_s));

        KIO::StatJob *stat = KIO::stat(QUrl(u"opus-applications:/flatpak/org.example.Viewer.desktop"_s), KIO::HideProgressInfo);
        QVERIFY(stat->exec());
        QCOMPARE(stat->statResult().stringValue(KIO::UDSEntry::UDS_DISPLAY_NAME), u"Viewer"_s);
        KIO::StatJob *missing = KIO::stat(QUrl(u"opus-applications:/nothing.desktop"_s), KIO::HideProgressInfo);
        QVERIFY(!missing->exec());
    }

    void placesShowApplications()
    {
        MainWindow window;
        auto *places = qobject_cast<KFilePlacesModel *>(window.findChild<KFilePlacesView *>()->model());
        QVERIFY(places);
        const auto applicationsUrls = [places] {
            QList<QUrl> urls;
            for (int row = 0; row < places->rowCount(); ++row) {
                if (places->url(places->index(row, 0)).scheme() == "opus-applications"_L1) {
                    urls.append(places->url(places->index(row, 0)));
                }
            }
            return urls;
        };
        QCOMPARE(applicationsUrls(), QList<QUrl>{QUrl(u"opus-applications:/"_s)});

        Settings::setApplicationsPlaceSources(false);
        window.applySettings();
        QCOMPARE(applicationsUrls(), QList<QUrl>{QUrl(u"opus-applications:/all"_s)});

        Settings::setApplicationsPlace(false);
        window.applySettings();
        QVERIFY(applicationsUrls().isEmpty());

        // Removing the entry from Places turns it off, like the setting.
        Settings::setApplicationsPlace(true);
        Settings::setApplicationsPlaceSources(true);
        window.applySettings();
        QCOMPARE(applicationsUrls().size(), 1);
        for (int row = 0; row < places->rowCount(); ++row) {
            if (places->url(places->index(row, 0)).scheme() == "opus-applications"_L1) {
                places->removePlace(places->index(row, 0));
                break;
            }
        }
        QVERIFY(!Settings::applicationsPlace());
    }

private:
    QTemporaryDir m_dir;
    AppPackages::Locations m_locations;
};

QTEST_MAIN(ApplicationsUiTest)

#include "applicationsuitest.moc"
