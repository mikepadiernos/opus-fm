// SPDX-License-Identifier: GPL-3.0-or-later

// Benchmarks of core code that runs once per item, such as per search result
// or per listed file. They time fixed, generated inputs, so runs can be compared
// under the same conditions; they have no time limits and pass on any machine.
// See docs/development/core-benchmarks.md.

#include "namefilter.h"
#include "searchquery.h"
#include "searchranking.h"
#include "textmatch.h"

#ifdef OPUSFM_RUST_PROTOTYPE
#include "opus_searchquery.h"
#endif

#include <QFileInfo>
#include <QStandardPaths>
#include <QTest>

namespace
{
// Live search stops at this many results; see livesearch.cpp.
constexpr int ResultCount = 5000;

// Varied, realistic file names: words, separators, camel case, numbers,
// accents and extensions, generated the same way on every run.
QStringList fileNames(int count)
{
    const QStringList words{QStringLiteral("report"),
                            QStringLiteral("Invoice"),
                            QStringLiteral("holiday"),
                            QStringLiteral("Résumé"),
                            QStringLiteral("budget"),
                            QStringLiteral("meetingNotes"),
                            QStringLiteral("screenshot"),
                            QStringLiteral("draft"),
                            QStringLiteral("Übersicht"),
                            QStringLiteral("project"),
                            QStringLiteral("backup"),
                            QStringLiteral("IMG")};
    const QStringList separators{QStringLiteral("-"), QStringLiteral("_"), QStringLiteral(" "), QStringLiteral(".")};
    const QStringList extensions{QStringLiteral(".pdf"), QStringLiteral(".txt"), QStringLiteral(".jpg"), QStringLiteral(".tar.gz"), QStringLiteral(".md")};
    QStringList names;
    names.reserve(count);
    for (int i = 0; i < count; ++i) {
        QString name = words.at(i % words.size());
        name += separators.at((i / 3) % separators.size()) + words.at((i * 7 + 3) % words.size());
        if (i % 4 == 0) {
            name += separators.at(i % separators.size()) + QString::number(2000 + i % 27);
        }
        names.append(name + extensions.at((i / 5) % extensions.size()));
    }
    return names;
}

QStringList paths(int count)
{
    QStringList result;
    const QStringList names = fileNames(count);
    result.reserve(names.size());
    for (qsizetype i = 0; i < names.size(); ++i) {
        result.append(QStringLiteral("/home/user/Documents/folder%1/%2").arg(i % 40).arg(names.at(i)));
    }
    return result;
}

const QString typicalQuery = QStringLiteral("report OR (name:*.pdf AND size:>1MiB) modified:2026-01 -draft type:image/*");
}

class CoreBenchmark : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    // Ranking runs on the GUI thread once a search finishes, over every result.
    void rankResults_data()
    {
        QTest::addColumn<QStringList>("terms");
        // Found in many names, so most are scored by substring.
        QTest::newRow("substring") << QStringList{QStringLiteral("report")};
        // In no name, as after a content search, so every name is also checked
        // by spelling and by scattered letters.
        QTest::newRow("no-substring") << QStringList{QStringLiteral("quarterly")};
        QTest::newRow("several-terms") << QStringList{QStringLiteral("budget"), QStringLiteral("notes"), QStringLiteral("2014")};
    }

    void rankResults()
    {
        QFETCH(QStringList, terms);
        const QStringList results = paths(ResultCount);
        QStringList ranked;
        QBENCHMARK {
            ranked = SearchRanking::rank(results, terms);
        }
        QCOMPARE(ranked.size(), results.size());
    }

    // Parsing and writing the normalized query, which is what the Rust
    // prototype returns. Only C++ checks MIME types against the MIME database.
    void parseQuery_data()
    {
        QTest::addColumn<QString>("text");
        QTest::newRow("typical") << typicalQuery;
        QTest::newRow("no-type") << QStringLiteral("report OR (name:*.pdf AND size:>1MiB) modified:2026-01 -draft");
    }

    void parseQuery()
    {
        QFETCH(QString, text);
        const QDateTime now(QDate(2026, 12, 2), QTime(12, 0));
        QString normalized;
        QBENCHMARK {
            normalized = SearchQuery::Query::parse(text, now).toString();
        }
        QVERIFY(!normalized.isEmpty());
    }

#ifdef OPUSFM_RUST_PROTOTYPE
    void parseQueryRust_data()
    {
        parseQuery_data();
    }

    void parseQueryRust()
    {
        QFETCH(QString, text);
        OpusSearchQuery::Result result;
        QBENCHMARK {
            result = OpusSearchQuery::check(text);
        }
        QCOMPARE(result.status, OPUS_QUERY_VALID);
    }
#endif

    // Filtering a folder listing checks every name as the filter text changes.
    void filterNames_data()
    {
        QTest::addColumn<QString>("filter");
        QTest::newRow("text") << QStringLiteral("report");
        QTest::newRow("globs") << QStringLiteral("*.pdf *.md IMG*");
    }

    void filterNames()
    {
        QFETCH(QString, filter);
        const QStringList names = fileNames(ResultCount);
        const NameFilter nameFilter(filter, NameFilter::Scope::Files);
        int matched = 0;
        QBENCHMARK {
            matched = 0;
            for (const QString &name : names) {
                matched += nameFilter.matches(name, false) ? 1 : 0;
            }
        }
        QVERIFY(matched > 0 && matched < names.size());
    }

    // Settings and toolbar searches fold each text they compare.
    void foldText()
    {
        const QStringList names = fileNames(ResultCount);
        const QStringList terms = TextMatch::terms(QStringLiteral("resume"));
        int matched = 0;
        QBENCHMARK {
            matched = 0;
            for (const QString &name : names) {
                matched += TextMatch::containsAll({TextMatch::folded(name)}, terms) ? 1 : 0;
            }
        }
        QVERIFY(matched > 0);
    }
};

QTEST_GUILESS_MAIN(CoreBenchmark)

#include "corebenchmark.moc"
