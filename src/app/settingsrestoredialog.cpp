// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsrestoredialog.h"

#include <KLocalizedString>

#include <QDialogButtonBox>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
QLabel *notice(const QString &name, const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setObjectName(name);
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
    return label;
}

/// A group box listing @p items, one per line.
QGroupBox *listGroup(const QString &name, const QString &title, const QStringList &items, QWidget *parent)
{
    auto *group = new QGroupBox(title, parent);
    auto *layout = new QVBoxLayout(group);
    QStringList lines;
    for (const QString &item : items) {
        lines.append(i18nc("@item bulleted list item", "• %1", item));
    }
    QLabel *label = notice(name, lines.join(QLatin1Char('\n')), group);
    label->setAccessibleName(title);
    layout->addWidget(label);
    return group;
}
}

SettingsRestoreDialog::SettingsRestoreDialog(const QString &fileName, const SettingsBackup::Preview &preview, bool changesPending, QWidget *parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("settingsRestoreDialog"));
    setWindowTitle(i18nc("@title:window %1 file name", "Restore Settings from %1", fileName));
    auto *layout = new QVBoxLayout(this);

    const int groups = preview.changes.size();
    QString summary = i18nc("@info",
                            "Restoring replaces the Plasma Opus settings and window and panel layouts with those in the backup when Plasma Opus "
                            "starts again. Nothing changes until then.");
    if (preview.compared) {
        summary += QLatin1Char(' ')
            + (groups == 0
                   ? i18nc("@info", "The backup matches the saved settings, so restoring changes nothing.")
                   : i18ncp("@info", "Compared with the saved settings, 1 group changes.", "Compared with the saved settings, %1 groups change.", groups));
    }
    layout->addWidget(notice(QStringLiteral("settingsRestoreSummary"), summary, this));

    auto *changesGroup = new QGroupBox(i18nc("@title:group", "Replaced from the Backup"), this);
    changesGroup->setObjectName(QStringLiteral("settingsRestoreChangesGroup"));
    auto *changesLayout = new QVBoxLayout(changesGroup);
    auto *changes = new QTreeWidget(changesGroup);
    changes->setObjectName(QStringLiteral("settingsRestoreChanges"));
    changes->setAccessibleName(i18nc("@label accessible name", "Settings groups the restore replaces"));
    changes->setHeaderLabels({i18nc("@title:column settings group", "Group"), i18nc("@title:column", "In"), i18nc("@title:column", "Change")});
    changes->setRootIsDecorated(false);
    changes->setUniformRowHeights(true);
    changes->setMinimumHeight(changes->fontMetrics().height() * 8);
    for (const SettingsBackup::Change &change : preview.changes) {
        auto *item = new QTreeWidgetItem(changes,
                                         {change.group.isEmpty() ? i18nc("@item settings outside any group", "(No group)") : change.group,
                                          change.layout ? i18nc("@item:intable", "Layouts") : i18nc("@item:intable", "Settings"),
                                          describe(change)});
        item->setToolTip(0, item->text(0));
    }
    changes->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    changes->header()->setStretchLastSection(false);
    changes->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    changes->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    changes->setVisible(!preview.changes.isEmpty());
    changesLayout->addWidget(changes);
    changesLayout->addWidget(notice(QStringLiteral("settingsRestoreChangesNotice"),
                                    i18nc("@info",
                                          "Groups are named as in the opus-file-managerrc and opus-file-managerstaterc files. Settings saved "
                                          "before Plasma Opus starts again are replaced too."),
                                    changesGroup));
    changesGroup->setVisible(preview.compared);
    layout->addWidget(changesGroup);

    layout->addWidget(listGroup(QStringLiteral("settingsRestoreIncluded"), i18nc("@title:group", "In the Backup"), preview.included, this));
    layout->addWidget(listGroup(QStringLiteral("settingsRestoreKept"), i18nc("@title:group", "Kept as They Are Now"), preview.kept, this));
    layout->addWidget(listGroup(QStringLiteral("settingsRestoreShared"), i18nc("@title:group", "Not in the Backup and Not Changed"), preview.shared, this));

    QLabel *pending = notice(QStringLiteral("settingsRestorePendingNotice"),
                             i18nc("@info",
                                   "Preferences has changes that aren't applied. They aren't part of this comparison, and the restore "
                                   "replaces them too if you apply them before Plasma Opus starts again."),
                             this);
    pending->setVisible(changesPending);
    layout->addWidget(pending);
    layout->addWidget(notice(QStringLiteral("settingsRestoreRestartNotice"),
                             i18nc("@info",
                                   "The restore waits until Plasma Opus starts again; you can quit now or later. Restoring another "
                                   "backup first replaces this one."),
                             this));

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    m_restore = buttons->addButton(i18nc("@action:button", "Restore on Next Launch"), QDialogButtonBox::AcceptRole);
    m_restore->setObjectName(QStringLiteral("settingsRestoreConfirm"));
    m_restore->setIcon(QIcon::fromTheme(QStringLiteral("document-revert")));
    buttons->button(QDialogButtonBox::Cancel)->setDefault(true);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
    resize(sizeHint().expandedTo(QSize(fontMetrics().averageCharWidth() * 90, 0)));
}

QString SettingsRestoreDialog::describe(const SettingsBackup::Change &change)
{
    switch (change.kind) {
    case SettingsBackup::Change::Kind::Added:
        return i18ncp("@item:intable", "1 setting added", "%1 settings added", change.entries);
    case SettingsBackup::Change::Kind::Removed:
        return i18ncp("@item:intable", "1 setting removed", "%1 settings removed", change.entries);
    case SettingsBackup::Change::Kind::Changed:
        break;
    }
    return i18ncp("@item:intable", "1 setting changes", "%1 settings change", change.entries);
}
