// SPDX-License-Identifier: GPL-3.0-or-later

#include "installedapplications.h"

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using InstalledApplications::Application;
using InstalledApplications::Source;

namespace
{
bool writeEntry(const QString &path, const QByteArray &extra, const QByteArray &name)
{
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        return false;
    }
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write("[Desktop Entry]\nType=Application\nName=" + name + "\nExec=true\n" + extra) > 0;
}
}

class InstalledApplicationsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_dir.isValid());
        const QString home = m_dir.filePath(u"home"_s);
        const QString user = home + u"/.local/share/applications"_s;
        const QString system = m_dir.filePath(u"usr/share/applications"_s);
        const QString flatpak = m_dir.filePath(u"var/lib/flatpak/exports/share/applications"_s);
        const QString brew = m_dir.filePath(u"linuxbrew/share/applications"_s);
        QVERIFY(writeEntry(system + u"/org.kde.kate.desktop"_s, "Icon=kate\nComment=Text editor\n", "Kate"));
        // The user's entry with the same identifier hides the system one.
        QVERIFY(writeEntry(system + u"/shadowed.desktop"_s, {}, "System Shadowed"));
        QVERIFY(writeEntry(user + u"/shadowed.desktop"_s, "Hidden=true\n", "User Shadowed"));
        QVERIFY(writeEntry(user + u"/my-script.desktop"_s, {}, "My Script"));
        QVERIFY(writeEntry(system + u"/kde4/old.desktop"_s, {}, "Nested"));
        QVERIFY(writeEntry(system + u"/nodisplay.desktop"_s, "NoDisplay=true\n", "Hidden Helper"));
        QVERIFY(writeEntry(system + u"/gnome-only.desktop"_s, "OnlyShowIn=GNOME;\n", "GNOME Only"));
        QVERIFY(writeEntry(system + u"/not-kde.desktop"_s, "NotShowIn=KDE;\n", "Not KDE"));
        QVERIFY(writeEntry(system + u"/missing.desktop"_s, "TryExec=/nonexistent/program\n", "Missing Program"));
        QVERIFY(writeEntry(system + u"/aur-app.desktop"_s, {}, "AUR App"));
        QFile link(system + u"/link.desktop"_s);
        QVERIFY(link.open(QIODevice::WriteOnly));
        link.write("[Desktop Entry]\nType=Link\nName=Link\nURL=https://kde.org\n");
        link.close();
        QVERIFY(writeEntry(flatpak + u"/org.mozilla.firefox.desktop"_s, {}, "Firefox"));
        QVERIFY(writeEntry(system + u"/snap_app.desktop"_s, "X-SnapInstanceName=snapapp\n", "Snap App"));
        QVERIFY(writeEntry(user + u"/appimagekit_0123-tool.desktop"_s, "X-AppImage-Path=" + home.toUtf8() + "/Applications/Tool.AppImage\n", "Tool"));
        QVERIFY(writeEntry(brew + u"/brewed.desktop"_s, {}, "Brewed"));
        QVERIFY(writeEntry(m_dir.filePath(u"nix/store/abc/share/applications/nixed.desktop"_s), {}, "Nixed"));

        m_environment.applicationDirs = {user, system, flatpak, brew, m_dir.filePath(u"nix/store/abc/share/applications"_s), m_dir.filePath(u"missing"_s)};
        m_environment.home = home;
        m_environment.desktops = {u"KDE"_s};
        m_environment.foreignFiles = {system + u"/aur-app.desktop"_s};
        m_environment.homebrewPrefixes = {m_dir.filePath(u"linuxbrew"_s)};
    }

    void listsTheMenuApplications()
    {
        const QList<Application> applications = InstalledApplications::list(m_environment);
        QStringList names;
        for (const Application &application : applications) {
            names.append(application.name);
        }
        QCOMPARE(names, QStringList({u"AUR App"_s, u"Brewed"_s, u"Firefox"_s, u"Kate"_s, u"My Script"_s, u"Nested"_s, u"Nixed"_s, u"Snap App"_s, u"Tool"_s}));
        const auto find = [&applications](const QString &name) {
            return *std::find_if(applications.cbegin(), applications.cend(), [&name](const Application &application) {
                return application.name == name;
            });
        };
        QCOMPARE(find(u"Kate"_s).id, u"org.kde.kate.desktop"_s);
        QCOMPARE(find(u"Kate"_s).icon, u"kate"_s);
        QCOMPARE(find(u"Kate"_s).comment, u"Text editor"_s);
        QCOMPARE(find(u"Nested"_s).id, u"kde4-old.desktop"_s);
        QCOMPARE(find(u"Tool"_s).appImage, m_environment.home + u"/Applications/Tool.AppImage"_s);
    }

    void classifiesSources()
    {
        const QList<Application> applications = InstalledApplications::list(m_environment);
        QHash<QString, Source> sources;
        for (const Application &application : applications) {
            sources.insert(application.name, application.source);
        }
        QCOMPARE(sources.value(u"Kate"_s), Source::Distribution);
        QCOMPARE(sources.value(u"AUR App"_s), Source::Foreign);
        QCOMPARE(sources.value(u"Firefox"_s), Source::Flatpak);
        QCOMPARE(sources.value(u"Snap App"_s), Source::Snap);
        QCOMPARE(sources.value(u"Tool"_s), Source::AppImage);
        QCOMPARE(sources.value(u"Brewed"_s), Source::Homebrew);
        QCOMPARE(sources.value(u"My Script"_s), Source::User);
        // A path under /nix/ is from Nix only when it is the real /nix, so the fixture's temporary copy isn't.
        QCOMPARE(InstalledApplications::sourceOf(u"/nix/store/abc-firefox/share/applications/firefox.desktop"_s, m_environment), Source::Nix);
        QCOMPARE(InstalledApplications::sourceOf(u"/var/lib/snapd/desktop/applications/x.desktop"_s, m_environment), Source::Snap);
    }

    void namesSourcesAndFolders()
    {
        for (const Source source : InstalledApplications::sources()) {
            Source parsed = Source::Distribution;
            QVERIFY(InstalledApplications::fromId(InstalledApplications::id(source), &parsed));
            QCOMPARE(parsed, source);
            QVERIFY(!InstalledApplications::title(source).isEmpty());
            QVERIFY(!InstalledApplications::iconName(source).isEmpty());
        }
        Source unused;
        QVERIFY(!InstalledApplications::fromId(u"all"_s, &unused));
        QVERIFY(!InstalledApplications::fromId(u"../etc"_s, &unused));
    }

private:
    QTemporaryDir m_dir;
    InstalledApplications::Environment m_environment;
};

QTEST_GUILESS_MAIN(InstalledApplicationsTest)

#include "installedapplicationstest.moc"
