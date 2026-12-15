// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QStringList>
#include <QWidget>

class HiddenItemsList;
class QPushButton;

/**
 * Holds the ContextMenuOrder setting for KConfigDialog, which binds it through
 * the order property. ContextMenuEditor shows the order; this field is hidden.
 */
class ContextMenuOrderField : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QStringList order READ order WRITE setOrder NOTIFY orderChanged USER true)

public:
    explicit ContextMenuOrderField(QWidget *parent = nullptr);

    /// The order to save: empty when it matches the default order.
    QStringList order() const;
    void setOrder(const QStringList &order);

Q_SIGNALS:
    void orderChanged();

private:
    QStringList m_order;
};

/**
 * Edits the order and visibility of the Plasma Opus context-menu entries.
 *
 * The editor itself is not bound to a setting: its list() is bound to
 * HiddenContextActions and its orderField() to ContextMenuOrder, because
 * KConfigDialog does not look inside a widget it manages. Entries can be
 * dragged or moved with the Move Up and Move Down buttons; Reset restores the
 * default order and shows every entry. The KDE service-menu entry can be
 * moved but not hidden here.
 */
class ContextMenuEditor : public QWidget
{
    Q_OBJECT

public:
    explicit ContextMenuEditor(QWidget *parent = nullptr);

    /// The entry ids in the order shown.
    QStringList shownOrder() const;
    void setOrder(const QStringList &order);
    HiddenItemsList *list() const;
    ContextMenuOrderField *orderField() const;
    /// Restores the default order and shows every entry.
    void reset();

private:
    void arrange(const QStringList &order);
    void moveCurrent(int offset);
    void updateButtons();

    HiddenItemsList *m_list;
    ContextMenuOrderField *m_field;
    QPushButton *m_up;
    QPushButton *m_down;
};
