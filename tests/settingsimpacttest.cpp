// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsimpact.h"
#include "settings.h"

#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;
using SettingsImpact::Impact;

class SettingsImpactTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void everyEntryExists()
    {
        const auto impacts = SettingsImpact::impacts(Settings::self());
        QVERIFY(!impacts.isEmpty());
        for (auto it = impacts.cbegin(); it != impacts.cend(); ++it) {
            QVERIFY2(Settings::self()->findItem(it.key()), qPrintable(it.key()));
        }
    }

    void impactsFollowWhereTheCodeReadsTheSetting()
    {
        // main.cpp applies the translation settings before the first window.
        QCOMPARE(SettingsImpact::impactOf(Settings::self(), u"InterfaceLanguage"_s), Impact::Restart);
        QCOMPARE(SettingsImpact::impactOf(Settings::self(), u"TranslationDirection"_s), Impact::Restart);
        // FolderView::loadFolderFormat() re-reads the view defaults for folders without a format.
        QCOMPARE(SettingsImpact::impactOf(Settings::self(), u"DefaultViewMode"_s), Impact::NewWindowsAndNextFolder);
        QCOMPARE(SettingsImpact::impactOf(Settings::self(), u"ShowHiddenFiles"_s), Impact::NewWindowsAndNextFolder);
        QCOMPARE(SettingsImpact::impactOf(Settings::self(), u"ShowPreviews"_s), Impact::NewWindows);
        QCOMPARE(SettingsImpact::impactOf(Settings::self(), u"GalleryInitialZoom"_s), Impact::NewGalleries);
        QCOMPARE(SettingsImpact::impactOf(Settings::self(), u"RemoteDriveMountAtLogin"_s), Impact::NextLogin);
        QCOMPARE(SettingsImpact::impactOf(Settings::self(), u"MaximumPreviewSize"_s), Impact::KioSettings);
        QCOMPARE(SettingsImpact::impactOf(Settings::self(), u"GlobalShortcut"_s), Impact::GlobalShortcuts);
    }

    void settingsThatApplyAtOnceAreOmitted()
    {
        QCOMPARE(SettingsImpact::impactOf(Settings::self(), u"ConfirmClosingMultipleTabs"_s), std::nullopt);
        QCOMPARE(SettingsImpact::impactOf(Settings::self(), u"NoSuchEntry"_s), std::nullopt);
    }

    void onlyConfigurationOtherApplicationsReadIsShared()
    {
        QVERIFY(SettingsImpact::sharedWithOtherApplications(Impact::KioSettings));
        QVERIFY(SettingsImpact::sharedWithOtherApplications(Impact::ServiceMenus));
        QVERIFY(SettingsImpact::sharedWithOtherApplications(Impact::Places));
        // Plasma lists these, but only Plasma Opus uses them.
        QVERIFY(!SettingsImpact::sharedWithOtherApplications(Impact::GlobalShortcuts));
        QVERIFY(!SettingsImpact::sharedWithOtherApplications(Impact::NextLogin));
        QVERIFY(!SettingsImpact::sharedWithOtherApplications(Impact::Restart));
    }

    void everyImpactIsDescribed()
    {
        for (const Impact impact : {Impact::Restart,
                                    Impact::NewWindowsAndNextFolder,
                                    Impact::NewWindows,
                                    Impact::NewGalleries,
                                    Impact::NextLogin,
                                    Impact::KioSettings,
                                    Impact::GlobalShortcuts,
                                    Impact::ServiceMenus,
                                    Impact::Places}) {
            const QString text = SettingsImpact::describe(impact);
            QVERIFY2(!text.isEmpty() && text.endsWith(u'.'), qPrintable(text));
        }
    }
};

QTEST_GUILESS_MAIN(SettingsImpactTest)

#include "settingsimpacttest.moc"
