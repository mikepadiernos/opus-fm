// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsvalidation.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using Severity = SettingsValidation::Problem::Severity;

class SettingsValidationTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void dateFormat_data()
    {
        QTest::addColumn<QString>("format");
        QTest::addColumn<bool>("valid");
        QTest::newRow("empty uses the default") << QString() << true;
        QTest::newRow("ISO") << u"yyyy-MM-dd"_s << true;
        QTest::newRow("day name only") << u"dddd"_s << true;
        QTest::newRow("quoted text and a field") << u"'Week of' d MMM"_s << true;
        QTest::newRow("no fields") << u"--"_s << false;
        QTest::newRow("fields only inside quotes") << u"'dd MM'"_s << false;
        QTest::newRow("time fields only") << u"HH:mm"_s << false;
        QTest::newRow("escaped quote then a field") << u"'' y"_s << true;
    }

    void dateFormat()
    {
        QFETCH(QString, format);
        QFETCH(bool, valid);
        const auto problem = SettingsValidation::dateFormat(format);
        QCOMPARE(!problem, valid);
        QCOMPARE(problem.isError(), !valid);
        QCOMPARE(problem.message.isEmpty(), valid);
    }

    void timeFormat_data()
    {
        QTest::addColumn<QString>("format");
        QTest::addColumn<bool>("valid");
        QTest::newRow("empty uses the default") << QString() << true;
        QTest::newRow("24-hour") << u"HH:mm:ss"_s << true;
        QTest::newRow("12-hour") << u"h:mm AP"_s << true;
        QTest::newRow("date fields only") << u"yyyy"_s << false;
        QTest::newRow("quoted fields") << u"'hh'"_s << false;
    }

    void timeFormat()
    {
        QFETCH(QString, format);
        QFETCH(bool, valid);
        QCOMPARE(!SettingsValidation::timeFormat(format), valid);
    }

    void fileNames()
    {
        QVERIFY(!SettingsValidation::fileNameSuffix(QString()));
        QVERIFY(!SettingsValidation::fileNameSuffix(u" (link)"_s));
        QVERIFY(SettingsValidation::fileNameSuffix(u"/link"_s).isError());

        QVERIFY(!SettingsValidation::fileName(u"checksums.sha256"_s));
        for (const QString &name : {QString(), u"sums/all.sha256"_s, u"."_s, u".."_s, QString(QChar::Null)}) {
            QVERIFY2(SettingsValidation::fileName(name).isError(), qPrintable(name));
        }
    }

    void folders()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const QString file = root.filePath(u"file"_s);
        QFile touch(file);
        QVERIFY(touch.open(QIODevice::WriteOnly));
        touch.close();
        const QString missing = root.filePath(u"missing"_s);

        QVERIFY(!SettingsValidation::folder(QUrl::fromLocalFile(root.path())));
        QVERIFY(SettingsValidation::folder(QUrl()).isError());
        QVERIFY(!SettingsValidation::folder(QUrl(), {.emptyAllowed = true}));
        QVERIFY(SettingsValidation::folder(QUrl::fromLocalFile(file)).isError());
        // Remote folders aren't checked.
        QVERIFY(!SettingsValidation::folder(QUrl(u"sftp://example.invalid/home"_s)));

        const auto absent = SettingsValidation::folder(QUrl::fromLocalFile(missing));
        QCOMPARE(absent.severity, Severity::Warning);
        const auto created = SettingsValidation::folder(QUrl::fromLocalFile(missing), {.createdWhenNeeded = true});
        QCOMPARE(created.severity, Severity::Warning);
        QVERIFY(created.message != absent.message);

        QVERIFY(!SettingsValidation::folderPath(QString(), {.emptyAllowed = true}));
        QVERIFY(!SettingsValidation::folderPath(root.path()));
        QVERIFY(SettingsValidation::folderPath(u"relative/folder"_s, {.emptyAllowed = true}).isError());
        QCOMPARE(SettingsValidation::folderPath(missing).severity, Severity::Warning);
    }
};

QTEST_GUILESS_MAIN(SettingsValidationTest)
#include "settingsvalidationtest.moc"
