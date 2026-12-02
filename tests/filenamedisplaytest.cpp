// SPDX-License-Identifier: GPL-3.0-or-later

#include "filenamedisplay.h"

#include <QTest>

using namespace Qt::StringLiterals;

class FileNameDisplayTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void leavesOrdinaryNamesAlone()
    {
        for (const QString &name : {u"report.pdf"_s,
                                    u"two words.txt"_s,
                                    u"تقرير.pdf"_s,
                                    u"日本語のファイル.txt"_s,
                                    u"Ελληνικά.txt"_s,
                                    u"👩\u200D💻 notes.md"_s,
                                    u"می\u200Cخواهم.txt"_s,
                                    u".hidden"_s,
                                    QString()}) {
            QVERIFY2(!FileNameDisplay::needsVisibleForm(name), qPrintable(name));
            QCOMPARE(FileNameDisplay::visible(name), name);
            QVERIFY2(FileNameDisplay::notes(name).isEmpty(), qPrintable(name));
            QVERIFY(FileNameDisplay::toolTip(name).isEmpty());
        }
    }

    void showsDirectionCharacters()
    {
        // The classic spoof: photo, U+202E, then gpj.exe reads as photoexe.jpg.
        const QString name = u"photo\u202Egpj.exe"_s;
        QVERIFY(FileNameDisplay::needsVisibleForm(name));
        QCOMPARE(FileNameDisplay::visible(name), u"photo[U+202E]gpj.exe"_s);
        QCOMPARE(FileNameDisplay::visible(u"a\u2066b\u2069\u200Fc\u061C"_s), u"a[U+2066]b[U+2069][U+200F]c[U+061C]"_s);
        QVERIFY(FileNameDisplay::notes(name).constFirst().contains(u"text direction"_s));
    }

    void showsControlAndInvisibleCharacters()
    {
        QCOMPARE(FileNameDisplay::visible(u"line\nbreak\ttab\x7f"_s), u"line\u240Abreak\u2409tab\u2421"_s);
        QCOMPARE(FileNameDisplay::visible(u"c1\u0085"_s), u"c1[U+0085]"_s);
        QCOMPARE(FileNameDisplay::visible(u"zero\u200Bwidth\uFEFF\u00AD"_s), u"zero[U+200B]width[U+FEFF][U+00AD]"_s);
        const QStringList notes = FileNameDisplay::notes(u"a\nb\u200B"_s);
        QCOMPARE(notes.size(), 2);
        QVERIFY(notes.at(0).contains(u"control characters"_s));
        QVERIFY(notes.at(1).contains(u"invisible"_s));
    }

    void showsSpacesAtEitherEnd()
    {
        QCOMPARE(FileNameDisplay::visible(u" report.pdf "_s), u"\u2423report.pdf\u2423"_s);
        QCOMPARE(FileNameDisplay::visible(u"\u00A0report.pdf"_s), u"[U+00A0]report.pdf"_s);
        QCOMPARE(FileNameDisplay::visible(u"   "_s), u"\u2423\u2423\u2423"_s);
        // Spaces inside the name stay.
        QCOMPARE(FileNameDisplay::visible(u" two words"_s), u"\u2423two words"_s);
        QVERIFY(FileNameDisplay::notes(u"report.pdf "_s).constFirst().contains(u"begins or ends with a space"_s));
    }

    void notesNamesThatLookLikeOthers()
    {
        // Spaces inside the name and look-alike scripts are explained but shown as they are.
        const QString spaces = u"two  spaces\u00A0here.txt"_s;
        QVERIFY(!FileNameDisplay::needsVisibleForm(spaces));
        QCOMPARE(FileNameDisplay::visible(spaces), spaces);
        const QStringList notes = FileNameDisplay::notes(spaces);
        QCOMPARE(notes.size(), 2);
        QVERIFY(notes.at(0).contains(u"other than an ordinary space"_s));
        QVERIFY(notes.at(1).contains(u"several spaces"_s));

        // A Cyrillic “а” in an otherwise Latin name.
        const QString mixed = u"p\u0430ypal.html"_s;
        QCOMPARE(FileNameDisplay::visible(mixed), mixed);
        QCOMPARE(FileNameDisplay::notes(mixed), QStringList{u"The name mixes Latin and Cyrillic letters, which can look alike."_s});
        QVERIFY(FileNameDisplay::notes(u"aα\u0430"_s).constFirst().contains(u"Latin, Greek and Cyrillic"_s));
        // Scripts in separate words, such as a Greek name with a Latin extension, aren't mixed.
        QVERIFY(FileNameDisplay::notes(u"Ελληνικά.txt"_s).isEmpty());
        QVERIFY(FileNameDisplay::notes(u"Отчёт report.odt"_s).isEmpty());
    }

    void toolTipStartsWithTheVisibleName()
    {
        QCOMPARE(FileNameDisplay::toolTip(u"x\u202Ey"_s),
                 u"x[U+202E]y\nThe name contains characters that change the text direction, so it, and its extension, could look different."_s);
    }

    void isolatesNamesInText()
    {
        QCOMPARE(FileNameDisplay::inText(u"تقرير"_s), u"\u2068تقرير\u2069"_s);
        QCOMPARE(FileNameDisplay::inText(u"a\u202Eb"_s), u"\u2068a[U+202E]b\u2069"_s);
    }
};

QTEST_GUILESS_MAIN(FileNameDisplayTest)

#include "filenamedisplaytest.moc"
