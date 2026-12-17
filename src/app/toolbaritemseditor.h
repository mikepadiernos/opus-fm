// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QIcon>
#include <QList>
#include <QPair>
#include <QPointer>
#include <QString>
#include <QWidget>

class QAction;
class QComboBox;
class QListWidget;
class QPushButton;

/**
 * The Items on This Toolbar part of the Toolbar Actions panel (#493): the
 * entries of one toolbar, in order, with buttons and keys to move, remove and
 * change them without dragging.
 *
 * The editor only lists and asks; ToolbarCustomizer changes the toolbars and
 * then calls setItems() again.
 */
class ToolbarItemsEditor : public QWidget
{
    Q_OBJECT

public:
    struct Item {
        QPointer<QAction> action;
        QString label;
        QIcon icon;
        QString toolTip;
        /// Whether the entry has options, which separators and spaces don't.
        bool hasOptions = true;
    };

    explicit ToolbarItemsEditor(QWidget *parent = nullptr);

    /// Lists the toolbars to choose from, as keys and titles, keeping the current one when it is still listed.
    void setToolbars(const QList<QPair<QString, QString>> &toolbars);
    QString currentToolbar() const;
    void setCurrentToolbar(const QString &key);
    /// Lists the entries of the current toolbar, keeping the current entry when it is still listed.
    void setItems(const QList<Item> &items);
    QAction *currentAction() const;
    void setCurrentAction(QAction *action);

Q_SIGNALS:
    void toolbarChanged(const QString &key);
    /// Asks to move @p action one place earlier (@p offset -1) or later (+1).
    void moveRequested(QAction *action, int offset);
    void removeRequested(QAction *action);
    void optionsRequested(QAction *action, const QPoint &globalPosition);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void updateButtons();
    void requestOptions(const QPoint &globalPosition);

    QComboBox *m_toolbars = nullptr;
    QListWidget *m_list = nullptr;
    QPushButton *m_earlier = nullptr;
    QPushButton *m_later = nullptr;
    QPushButton *m_remove = nullptr;
    QPushButton *m_options = nullptr;
    QList<Item> m_items;
};
