// SPDX-License-Identifier: GPL-3.0-or-later

#include "removalselection.h"

#include <QTest>

namespace
{
QList<QUrl> files(const QStringList &names)
{
    QList<QUrl> urls;
    for (const QString &name : names) {
        urls.append(QUrl::fromLocalFile(QStringLiteral("/folder/") + name));
    }
    return urls;
}
}

class RemovalSelectionTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void successors_data()
    {
        QTest::addColumn<QStringList>("order");
        QTest::addColumn<QStringList>("removed");
        QTest::addColumn<QStringList>("expected");

        const QStringList order{QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c"), QStringLiteral("d"), QStringLiteral("e")};
        QTest::newRow("one item") << order << QStringList{QStringLiteral("b")}
                                  << QStringList{QStringLiteral("c"), QStringLiteral("d"), QStringLiteral("e"), QStringLiteral("a")};
        QTest::newRow("a run") << order << QStringList{QStringLiteral("b"), QStringLiteral("c")}
                               << QStringList{QStringLiteral("d"), QStringLiteral("e"), QStringLiteral("a")};
        QTest::newRow("gaps take the first removed place")
            << order << QStringList{QStringLiteral("d"), QStringLiteral("b")} << QStringList{QStringLiteral("c"), QStringLiteral("e"), QStringLiteral("a")};
        QTest::newRow("last item falls back to the previous")
            << order << QStringList{QStringLiteral("e")} << QStringList{QStringLiteral("d"), QStringLiteral("c"), QStringLiteral("b"), QStringLiteral("a")};
        QTest::newRow("the end of the list") << order << QStringList{QStringLiteral("d"), QStringLiteral("e")}
                                             << QStringList{QStringLiteral("c"), QStringLiteral("b"), QStringLiteral("a")};
        QTest::newRow("everything") << order << order << QStringList{};
        QTest::newRow("nothing listed is removed") << order << QStringList{QStringLiteral("z")} << QStringList{};
        QTest::newRow("nothing removed") << order << QStringList{} << QStringList{};
        QTest::newRow("empty listing") << QStringList{} << QStringList{QStringLiteral("a")} << QStringList{};
    }

    void successors()
    {
        QFETCH(QStringList, order);
        QFETCH(QStringList, removed);
        QFETCH(QStringList, expected);
        QCOMPARE(RemovalSelection::successors(files(order), files(removed)), files(expected));
    }

    void leavesOutItemsInsideRemovedFolders()
    {
        // An expanded folder in the details view lists its items right after it.
        const QList<QUrl> order = files({QStringLiteral("a"),
                                         QStringLiteral("docs"),
                                         QStringLiteral("docs/one"),
                                         QStringLiteral("docs/sub/two"),
                                         QStringLiteral("docsish"),
                                         QStringLiteral("z")});
        QCOMPARE(RemovalSelection::successors(order, files({QStringLiteral("docs")})),
                 files({QStringLiteral("docsish"), QStringLiteral("z"), QStringLiteral("a")}));
    }

    void ignoresTrailingSlashes()
    {
        const QList<QUrl> order{QUrl(QStringLiteral("file:///folder/a")), QUrl(QStringLiteral("file:///folder/b/")), QUrl(QStringLiteral("file:///folder/c"))};
        QCOMPARE(RemovalSelection::successors(order, {QUrl(QStringLiteral("file:///folder/b"))}),
                 (QList<QUrl>{QUrl(QStringLiteral("file:///folder/c")), QUrl(QStringLiteral("file:///folder/a"))}));
    }

    void keepsRemoteUrls()
    {
        const QList<QUrl> order{QUrl(QStringLiteral("sftp://host/srv/a")),
                                QUrl(QStringLiteral("sftp://host/srv/b")),
                                QUrl(QStringLiteral("sftp://host/srv/c"))};
        QCOMPARE(RemovalSelection::successors(order, {QUrl(QStringLiteral("sftp://host/srv/b"))}),
                 (QList<QUrl>{QUrl(QStringLiteral("sftp://host/srv/c")), QUrl(QStringLiteral("sftp://host/srv/a"))}));
    }
};

QTEST_GUILESS_MAIN(RemovalSelectionTest)
#include "removalselectiontest.moc"
