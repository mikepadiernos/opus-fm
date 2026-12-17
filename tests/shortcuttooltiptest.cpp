// SPDX-License-Identifier: GPL-3.0-or-later

#include "shortcuttooltip.h"

#include <QTest>

class ShortcutToolTipTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void appendsTheShortcut()
    {
        const QKeySequence shortcut(Qt::CTRL | Qt::Key_T);
        QCOMPARE(ShortcutToolTip::text(QStringLiteral("Open a new tab"), shortcut),
                 QStringLiteral("Open a new tab (%1)").arg(shortcut.toString(QKeySequence::NativeText)));
    }

    void leavesTheTooltipWithoutAShortcut()
    {
        QCOMPARE(ShortcutToolTip::text(QStringLiteral("Open gallery"), QKeySequence()), QStringLiteral("Open gallery"));
        QCOMPARE(ShortcutToolTip::text(QStringLiteral("Open gallery"), QList<QKeySequence>{}), QStringLiteral("Open gallery"));
        QCOMPARE(ShortcutToolTip::text(QStringLiteral("Open gallery"), QList<QKeySequence>{QKeySequence()}), QStringLiteral("Open gallery"));
    }

    void usesTheFirstAssignedShortcut()
    {
        const QKeySequence second(Qt::Key_F3);
        QCOMPARE(ShortcutToolTip::text(QStringLiteral("Search"), {QKeySequence(), second, QKeySequence(Qt::Key_F4)}),
                 QStringLiteral("Search (%1)").arg(second.toString(QKeySequence::NativeText)));
    }

    void namesTheShortcutWithoutATooltip()
    {
        const QKeySequence shortcut(Qt::Key_F4);
        QCOMPARE(ShortcutToolTip::text(QString(), shortcut), shortcut.toString(QKeySequence::NativeText));
    }
};

QTEST_GUILESS_MAIN(ShortcutToolTipTest)

#include "shortcuttooltiptest.moc"
