// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingshelp.h"
#include "settings.h"

#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;

class SettingsHelpTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void everyEntryExists()
    {
        const auto help = SettingsHelp::help(Settings::self());
        QVERIFY(help.size() >= 20);
        for (auto it = help.cbegin(); it != help.cend(); ++it) {
            QVERIFY2(Settings::self()->findItem(it.key()), qPrintable(it.key()));
        }
    }

    void helpIsConcise()
    {
        const auto help = SettingsHelp::help(Settings::self());
        for (auto it = help.cbegin(); it != help.cend(); ++it) {
            const QString &text = it.value();
            QVERIFY2(text.endsWith(u'.'), qPrintable(it.key()));
            QVERIFY2(text.size() <= 160, qPrintable(it.key() + u": "_s + QString::number(text.size())));
            QVERIFY2(text == text.trimmed() && !text.contains(u"  "_s), qPrintable(it.key()));
            QVERIFY2(!text.contains(u"..."_s), qPrintable(it.key()));
            // At most two sentences.
            QVERIFY2(text.count(u". "_s) <= 1, qPrintable(it.key()));
        }
    }

    void helpFollowsTheCode()
    {
        // Symlinks::defaultName() falls back to "%1 - link".
        QVERIFY(SettingsHelp::helpFor(Settings::self(), u"SymlinkSuffix"_s).contains(u"target - link"_s));
        // TagSearch::selectedTags() never adds descendants for tag=.
        QVERIFY(SettingsHelp::helpFor(Settings::self(), u"TagMatchesChildTags"_s).contains(u"tag=Name"_s));
        // MetadataImportDialog only enables its Edit Embedded Metadata… button.
        QVERIFY(SettingsHelp::helpFor(Settings::self(), u"AllowEmbeddedMetadataWrites"_s).contains(u"Edit Embedded Metadata…"_s));
    }

    void obviousSettingsHaveNone()
    {
        QCOMPARE(SettingsHelp::helpFor(Settings::self(), u"ConfirmClosingMultipleTabs"_s), QString());
        QCOMPARE(SettingsHelp::helpFor(Settings::self(), u"NoSuchEntry"_s), QString());
    }
};

QTEST_GUILESS_MAIN(SettingsHelpTest)

#include "settingshelptest.moc"
