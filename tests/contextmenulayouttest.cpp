// SPDX-License-Identifier: GPL-3.0-or-later

#include "contextmenulayout.h"

#include <QTest>

class ContextMenuLayoutTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void defaultOrderIsCompleteAndGrouped()
    {
        const QStringList order = ContextMenuLayout::defaultOrder();
        QVERIFY(!order.isEmpty());
        QCOMPARE(QSet<QString>(order.cbegin(), order.cend()).size(), order.size());
        for (const QString &id : order) {
            QVERIFY2(!ContextMenuLayout::group(id).isEmpty(), qPrintable(id));
        }
        QCOMPARE(order.last(), QStringLiteral("properties"));
        QVERIFY(order.indexOf(QStringLiteral("copy_path")) < order.indexOf(ContextMenuLayout::ServiceMenus));
        QCOMPARE(ContextMenuLayout::group(QStringLiteral("cut")), ContextMenuLayout::group(QStringLiteral("paste")));
        QVERIFY(ContextMenuLayout::group(QStringLiteral("rename")) != ContextMenuLayout::group(QStringLiteral("paste")));
        QVERIFY(ContextMenuLayout::group(QStringLiteral("unknown")).isEmpty());
    }

    void serviceMenusCannotBeHidden()
    {
        QVERIFY(ContextMenuLayout::isHideable(QStringLiteral("rename")));
        QVERIFY(!ContextMenuLayout::isHideable(ContextMenuLayout::ServiceMenus));
        QVERIFY(!ContextMenuLayout::isHideable(QStringLiteral("unknown")));
    }

    void emptyOrderIsTheDefault()
    {
        QCOMPARE(ContextMenuLayout::normalized({}), ContextMenuLayout::defaultOrder());
        QVERIFY(ContextMenuLayout::stored(ContextMenuLayout::defaultOrder()).isEmpty());
        QVERIFY(ContextMenuLayout::stored({}).isEmpty());
    }

    void savedOrderDropsUnknownAndRepeatedIds()
    {
        QStringList order = ContextMenuLayout::defaultOrder();
        order.move(order.indexOf(QStringLiteral("properties")), 0);
        order.insert(3, QStringLiteral("removed_entry"));
        order.append(QStringLiteral("properties"));
        const QStringList result = ContextMenuLayout::normalized(order);
        QCOMPARE(result.size(), ContextMenuLayout::defaultOrder().size());
        QCOMPARE(result.first(), QStringLiteral("properties"));
        QVERIFY(!result.contains(QStringLiteral("removed_entry")));
        QCOMPARE(ContextMenuLayout::stored(order), result);
    }

    void missingIdsKeepTheirDefaultNeighbour()
    {
        // An order saved before "create_symlink" and "properties" existed, with Delete moved first.
        QStringList order = ContextMenuLayout::defaultOrder();
        order.removeAll(QStringLiteral("create_symlink"));
        order.removeAll(QStringLiteral("properties"));
        order.removeAll(QStringLiteral("new_menu"));
        order.move(order.indexOf(QStringLiteral("delete")), 0);
        const QStringList result = ContextMenuLayout::normalized(order);
        QCOMPARE(result.at(result.indexOf(QStringLiteral("batch_rename")) + 1), QStringLiteral("create_symlink"));
        QCOMPARE(result.at(result.indexOf(ContextMenuLayout::ServiceMenus) + 1), QStringLiteral("properties"));
        // An entry with no earlier default neighbour goes first.
        QCOMPARE(result.first(), QStringLiteral("new_menu"));
        QCOMPARE(result.at(1), QStringLiteral("delete"));
    }
};

QTEST_GUILESS_MAIN(ContextMenuLayoutTest)

#include "contextmenulayouttest.moc"
