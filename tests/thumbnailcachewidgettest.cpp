// SPDX-License-Identifier: GPL-3.0-or-later

#include "thumbnailcachewidget.h"

#include <QDir>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class ThumbnailCacheWidgetTest : public QObject
{
    Q_OBJECT

    static void writeFile(const QString &path, int size)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(QByteArray(size, 'x')), qint64(size));
    }

    static QString status(const ThumbnailCacheWidget &widget)
    {
        return widget.findChild<QLabel *>(u"thumbnailCacheStatus"_s)->text();
    }

    static QPushButton *clearButton(const ThumbnailCacheWidget &widget)
    {
        return widget.findChild<QPushButton *>(u"thumbnailCacheClear"_s);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void measuresWhenShownAndClearsAfterConfirmation()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkpath(u"normal"_s));
        QVERIFY(QDir(dir.path()).mkpath(u"large"_s));
        writeFile(dir.filePath(u"normal/a.png"_s), 1000);
        writeFile(dir.filePath(u"large/b.png"_s), 3000);

        ThumbnailCacheWidget widget;
        QCOMPARE(widget.folder(), QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + u"/thumbnails"_s);
        QStringList questions;
        bool answer = false;
        widget.setConfirmation([&questions, &answer](const QString &question) {
            questions.append(question);
            return answer;
        });
        widget.setFolder(dir.path());
        QVERIFY(status(widget).contains(u"Measuring"_s));
        QVERIFY(!clearButton(widget)->isEnabled());
        QTRY_VERIFY(!widget.isBusy());
        QVERIFY2(status(widget).contains(u"2 thumbnails"_s), qPrintable(status(widget)));
        QVERIFY(clearButton(widget)->isEnabled());
        const QString note = widget.findChild<QLabel *>(u"thumbnailCacheNote"_s)->text();
        QVERIFY(note.contains(u"Dolphin"_s));
        QVERIFY(note.contains(QDir::toNativeSeparators(dir.path())));

        // Declining keeps the cache.
        clearButton(widget)->click();
        QCOMPARE(questions.size(), 1);
        QVERIFY(questions.constFirst().contains(u"Dolphin"_s));
        QVERIFY(!widget.isBusy());
        QVERIFY(QFile::exists(dir.filePath(u"normal/a.png"_s)));

        // Confirming clears it off the GUI thread, then measures it again.
        answer = true;
        clearButton(widget)->click();
        QCOMPARE(questions.size(), 2);
        QVERIFY(status(widget).contains(u"Clearing"_s));
        QVERIFY(!clearButton(widget)->isEnabled());
        QTRY_VERIFY(!widget.isBusy());
        QVERIFY2(status(widget).contains(u"Freed"_s), qPrintable(status(widget)));
        QVERIFY(status(widget).contains(u"empty"_s));
        QVERIFY(!clearButton(widget)->isEnabled());
        QVERIFY(!QFile::exists(dir.filePath(u"normal/a.png"_s)));
        QVERIFY(QDir(dir.filePath(u"normal"_s)).exists());

        // An empty cache isn't offered for clearing.
        widget.clearCache();
        QCOMPARE(questions.size(), 2);
    }

    void showingMeasuresAgain()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        ThumbnailCacheWidget widget;
        widget.setFolder(dir.path());
        QTRY_VERIFY(!widget.isBusy());
        QVERIFY(status(widget).contains(u"empty"_s));
        writeFile(dir.filePath(u"a.png"_s), 10);
        widget.show();
        QVERIFY(QTest::qWaitForWindowExposed(&widget));
        // The last answer stays while measuring again.
        QTRY_VERIFY(!widget.isBusy());
        QVERIFY2(status(widget).contains(u"one thumbnail"_s), qPrintable(status(widget)));
    }
};

QTEST_MAIN(ThumbnailCacheWidgetTest)

#include "thumbnailcachewidgettest.moc"
