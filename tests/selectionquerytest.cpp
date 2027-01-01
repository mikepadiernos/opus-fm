// SPDX-License-Identifier: GPL-3.0-or-later

#include "selectionquery.h"

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

class SelectionQueryTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_dir.isValid());
        for (const QString &name : {QStringLiteral("report.txt"), QStringLiteral("photo.png"), QStringLiteral("report-old.txt")}) {
            QFile file(m_dir.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
            m_paths.append(file.fileName());
        }
    }

    void rejectsQueriesItCantRun()
    {
        QVERIFY(!SelectionQuery::validate(SearchQuery::Query::parse(QStringLiteral("report AND"))).isEmpty());
        QVERIFY(SelectionQuery::validate(SearchQuery::Query::parse(QStringLiteral("content:x"))).contains(QStringLiteral("content criteria")));
        QVERIFY(SelectionQuery::validate(SearchQuery::Query::parse(QStringLiteral("report"))).isEmpty());

        const SelectionQuery::Result result = SelectionQuery::match(SearchQuery::Query::parse(QStringLiteral("content:x")), m_paths, {}, {}, {});
        QVERIFY(!result.error.isEmpty());
        QVERIFY(result.matches.isEmpty());
    }

    void matchesThePathsAndReportsProgress()
    {
        QList<int> reported;
        const SelectionQuery::Result result =
            SelectionQuery::match(SearchQuery::Query::parse(QStringLiteral("report NOT old")), m_paths, {}, {}, {}, {}, [&reported](int checked) {
                reported.append(checked);
            });
        QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
        QVERIFY(!result.canceled);
        QCOMPARE(result.matches, QList<int>{0});
        QCOMPARE(reported.first(), 0);
        QCOMPARE(reported.last(), int(m_paths.size()));
    }

    void stopsWhenCanceled()
    {
        int asked = 0;
        const SelectionQuery::Result result = SelectionQuery::match(SearchQuery::Query::parse(QStringLiteral("report")), m_paths, {}, {}, {}, [&asked] {
            return ++asked > 1;
        });
        QVERIFY(result.canceled);
        QVERIFY(result.matches.isEmpty());
        QCOMPARE(asked, 2);
    }

private:
    QTemporaryDir m_dir;
    QStringList m_paths;
};

QTEST_GUILESS_MAIN(SelectionQueryTest)

#include "selectionquerytest.moc"
