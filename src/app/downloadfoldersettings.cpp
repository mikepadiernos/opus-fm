// SPDX-License-Identifier: GPL-3.0-or-later

// Preferences › Tools › Downloads: folders by type, the Downloads window and the floating drop zone (M44).

#include "downloadfoldersettings.h"

#include "downloadfolders.h"
#include "settingsdialog.h"
#include "settingswidgets.h"
#include "symbolicicon.h"

#include <KLineEdit>
#include <KLocalizedString>
#include <KUrlRequester>

#include <QCheckBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;
using SettingsWidgets::bound;
using SettingsWidgets::checkBox;
using SettingsWidgets::explainUnavailable;

namespace
{
QString displayFolder(const QUrl &folder)
{
    return folder.toDisplayString(QUrl::PreferLocalFile | QUrl::RemovePassword);
}
}

DownloadTypeFolderEditor::DownloadTypeFolderEditor(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QGridLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    const QList<DownloadCategories::Category> categories = DownloadCategories::all();
    for (const DownloadCategories::Category category : categories) {
        const int row = layout->rowCount();
        auto *requester = new KUrlRequester(this);
        requester->setObjectName(u"downloadTypeFolder_"_s + DownloadCategories::id(category));
        requester->setMode(KFile::Directory);
        const QUrl defaultFolder = DownloadFolders::defaultFolder(category);
        requester->setPlaceholderText(defaultFolder.isEmpty() ? i18nc("@info:placeholder", "The download folder") : displayFolder(defaultFolder));
        requester->setAccessibleName(DownloadCategories::name(category));
        requester->lineEdit()->setAccessibleName(DownloadCategories::name(category));
        requester->button()->setAccessibleName(
            i18nc("@info accessible name: %1 is a download category", "%1, choose a folder", DownloadCategories::name(category)));
        auto *label = new QLabel(i18nc("@label:chooser %1 is a download category", "%1:", DownloadCategories::name(category)), this);
        label->setBuddy(requester->lineEdit());
        layout->addWidget(label, row, 0);
        layout->addWidget(requester, row, 1);
        connect(requester, &KUrlRequester::textChanged, this, &DownloadTypeFolderEditor::foldersChanged);
        m_requesters.insert(category, requester);
    }
    layout->setColumnStretch(1, 1);
}

QStringList DownloadTypeFolderEditor::folders() const
{
    QMap<DownloadCategories::Category, QUrl> chosen;
    for (auto it = m_requesters.cbegin(); it != m_requesters.cend(); ++it) {
        const QUrl folder = it.value()->url();
        if (!it.value()->text().trimmed().isEmpty() && folder.isValid()) {
            chosen.insert(it.key(), folder);
        }
    }
    return DownloadFolders::folderEntries(chosen);
}

void DownloadTypeFolderEditor::setFolders(const QStringList &entries)
{
    if (entries == folders()) {
        return;
    }
    const QMap<DownloadCategories::Category, QUrl> chosen = DownloadFolders::foldersFromEntries(entries);
    for (auto it = m_requesters.cbegin(); it != m_requesters.cend(); ++it) {
        const QSignalBlocker blocker(it.value());
        const QUrl folder = chosen.value(it.key());
        if (folder.isEmpty()) {
            it.value()->clear();
        } else {
            it.value()->setUrl(folder);
        }
    }
    Q_EMIT foldersChanged();
}

KUrlRequester *DownloadTypeFolderEditor::requester(DownloadCategories::Category category) const
{
    return m_requesters.value(category);
}

DownloadTypeRuleEditor::DownloadTypeRuleEditor(QWidget *parent)
    : QWidget(parent)
    , m_list(new QTreeWidget(this))
    , m_pattern(new QLineEdit(this))
    , m_folder(new KUrlRequester(this))
    , m_add(new QPushButton(SymbolicIcon::fromTheme(u"list-add"_s), i18nc("@action:button", "Add"), this))
    , m_remove(new QPushButton(SymbolicIcon::fromTheme(u"list-remove"_s), i18nc("@action:button", "Remove"), this))
    , m_up(new QPushButton(SymbolicIcon::fromTheme(u"go-up"_s), i18nc("@action:button", "Move Up"), this))
    , m_down(new QPushButton(SymbolicIcon::fromTheme(u"go-down"_s), i18nc("@action:button", "Move Down"), this))
{
    m_list->setObjectName(u"downloadTypeRules"_s);
    m_list->setAccessibleName(i18nc("@label", "Folder rules"));
    m_list->setColumnCount(2);
    m_list->setHeaderLabels({i18nc("@title:column", "Type or Pattern"), i18nc("@title:column", "Folder")});
    m_list->setRootIsDecorated(false);
    m_list->setUniformRowHeights(true);
    m_list->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_list->header()->setStretchLastSection(true);
    m_pattern->setObjectName(u"downloadTypeRulePattern"_s);
    m_pattern->setPlaceholderText(i18nc("@info:placeholder", "Type or pattern, such as image/* or *.iso"));
    m_pattern->setAccessibleName(i18nc("@label", "Type or pattern of the new rule"));
    m_pattern->setClearButtonEnabled(true);
    m_folder->setObjectName(u"downloadTypeRuleFolder"_s);
    m_folder->setMode(KFile::Directory);
    m_folder->setPlaceholderText(i18nc("@info:placeholder", "Folder"));
    m_folder->setAccessibleName(i18nc("@label", "Folder of the new rule"));
    m_folder->lineEdit()->setAccessibleName(i18nc("@label", "Folder of the new rule"));
    m_folder->button()->setAccessibleName(i18nc("@info accessible name", "Folder of the new rule, choose a folder"));
    m_add->setObjectName(u"downloadTypeRuleAdd"_s);
    m_add->setToolTip(i18nc("@info:tooltip", "Add a rule that saves files of this type or pattern in this folder"));
    m_remove->setObjectName(u"downloadTypeRuleRemove"_s);
    m_remove->setToolTip(i18nc("@info:tooltip", "Remove the selected rule"));
    m_up->setObjectName(u"downloadTypeRuleUp"_s);
    m_up->setToolTip(i18nc("@info:tooltip", "Check the selected rule earlier"));
    m_down->setObjectName(u"downloadTypeRuleDown"_s);
    m_down->setToolTip(i18nc("@info:tooltip", "Check the selected rule later"));

    auto *layout = new QGridLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_list, 0, 0, 1, 2);
    auto *buttons = new QVBoxLayout;
    buttons->addWidget(m_remove);
    buttons->addWidget(m_up);
    buttons->addWidget(m_down);
    buttons->addStretch();
    layout->addLayout(buttons, 0, 2);
    layout->addWidget(m_pattern, 1, 0);
    layout->addWidget(m_folder, 1, 1);
    layout->addWidget(m_add, 1, 2);
    layout->setColumnStretch(1, 1);

    connect(m_pattern, &QLineEdit::textChanged, this, &DownloadTypeRuleEditor::updateButtons);
    connect(m_folder, &KUrlRequester::textChanged, this, &DownloadTypeRuleEditor::updateButtons);
    connect(m_pattern, &QLineEdit::returnPressed, m_add, &QPushButton::click);
    connect(m_add, &QPushButton::clicked, this, [this] {
        if (addRule(m_pattern->text().trimmed(), m_folder->url())) {
            m_pattern->clear();
            m_folder->clear();
        }
    });
    connect(m_remove, &QPushButton::clicked, this, [this] {
        delete m_list->currentItem();
        updateButtons();
        Q_EMIT rulesChanged();
    });
    connect(m_up, &QPushButton::clicked, this, [this] {
        moveCurrent(-1);
    });
    connect(m_down, &QPushButton::clicked, this, [this] {
        moveCurrent(1);
    });
    connect(m_list, &QTreeWidget::currentItemChanged, this, &DownloadTypeRuleEditor::updateButtons);
    updateButtons();
}

QStringList DownloadTypeRuleEditor::rules() const
{
    QList<DownloadFolders::Rule> rules;
    for (int i = 0; i < m_list->topLevelItemCount(); ++i) {
        const QTreeWidgetItem *item = m_list->topLevelItem(i);
        rules.append({item->text(0), item->data(1, Qt::UserRole).toUrl()});
    }
    return DownloadFolders::ruleEntries(rules);
}

void DownloadTypeRuleEditor::setRules(const QStringList &entries)
{
    if (entries == rules()) {
        return;
    }
    m_list->clear();
    const QList<DownloadFolders::Rule> rules = DownloadFolders::rulesFromEntries(entries);
    for (const DownloadFolders::Rule &rule : rules) {
        auto *item = new QTreeWidgetItem(m_list, {rule.pattern, displayFolder(rule.folder)});
        item->setData(1, Qt::UserRole, rule.folder);
    }
    updateButtons();
    Q_EMIT rulesChanged();
}

bool DownloadTypeRuleEditor::addRule(const QString &pattern, const QUrl &folder)
{
    if (!DownloadFolders::isValidPattern(pattern) || !folder.isValid() || folder.isEmpty()) {
        return false;
    }
    for (int i = 0; i < m_list->topLevelItemCount(); ++i) {
        if (m_list->topLevelItem(i)->text(0).compare(pattern, Qt::CaseInsensitive) == 0) {
            return false;
        }
    }
    auto *item = new QTreeWidgetItem(m_list, {pattern, displayFolder(folder)});
    item->setData(1, Qt::UserRole, folder);
    m_list->setCurrentItem(item);
    updateButtons();
    Q_EMIT rulesChanged();
    return true;
}

void DownloadTypeRuleEditor::updateButtons()
{
    const QString pattern = m_pattern->text().trimmed();
    m_add->setEnabled(DownloadFolders::isValidPattern(pattern) && !m_folder->text().trimmed().isEmpty());
    const int row = m_list->currentItem() ? m_list->indexOfTopLevelItem(m_list->currentItem()) : -1;
    m_remove->setEnabled(row >= 0);
    m_up->setEnabled(row > 0);
    m_down->setEnabled(row >= 0 && row < m_list->topLevelItemCount() - 1);
}

void DownloadTypeRuleEditor::moveCurrent(int offset)
{
    const int row = m_list->currentItem() ? m_list->indexOfTopLevelItem(m_list->currentItem()) : -1;
    const int target = row + offset;
    if (row < 0 || target < 0 || target >= m_list->topLevelItemCount()) {
        return;
    }
    QTreeWidgetItem *item = m_list->takeTopLevelItem(row);
    m_list->insertTopLevelItem(target, item);
    m_list->setCurrentItem(item);
    updateButtons();
    Q_EMIT rulesChanged();
}

QGroupBox *SettingsDialog::createDownloadFoldersGroup()
{
    auto *group = new QGroupBox(i18nc("@title:group", "Folders by Type"));
    group->setObjectName(u"downloadFoldersGroup"_s);
    auto *form = new QFormLayout(group);
    auto *byType = checkBox(u"DownloadTypeFolders"_s, i18nc("@option:check", "Save each file type in its own folder"));
    form->addRow(QString(), byType);
    auto *folders = bound(new DownloadTypeFolderEditor, u"DownloadTypeFolderList"_s, "folders");
    form->addRow(i18nc("@label", "Category folders:"), folders);
    auto *rules = bound(new DownloadTypeRuleEditor, u"DownloadTypeRules"_s, "rules");
    form->addRow(i18nc("@label", "Rules:"), rules);
    const QString needsTypes = i18nc("@info:tooltip", "Available when Save each file type in its own folder is on");
    for (QWidget *dependent : {static_cast<QWidget *>(folders), static_cast<QWidget *>(rules)}) {
        explainUnavailable(dependent, needsTypes);
        dependent->setEnabled(byType->isChecked());
        connect(byType, &QCheckBox::toggled, dependent, &QWidget::setEnabled);
    }
    auto *notice = new QLabel(i18nc("@info",
                                    "A category folder left empty uses the folder shown in grey: Videos, Music, Pictures or Documents, or the download "
                                    "folder for other files. Rules use a MIME type such as application/pdf, a group such as image/*, or a file name "
                                    "pattern such as *.iso. They are checked from the top, and the first that matches a file chooses its folder. The type "
                                    "is guessed from the file name, so add a pattern for files whose names have no extension."));
    notice->setObjectName(u"downloadFoldersNotice"_s);
    notice->setWordWrap(true);
    form->addRow(notice);
    return group;
}

QGroupBox *SettingsDialog::createDownloadsWindowGroup()
{
    auto *group = new QGroupBox(i18nc("@title:group", "Downloads Window"));
    group->setObjectName(u"downloadsWindowGroup"_s);
    auto *layout = new QVBoxLayout(group);
    layout->addWidget(checkBox(u"DownloadToolbarLabels"_s, i18nc("@option:check", "Show text labels on the toolbar")));
    layout->addWidget(checkBox(u"DownloadDetailsVisible"_s, i18nc("@option:check", "Show the details of the selected download")));
    return group;
}

QGroupBox *SettingsDialog::createDownloadDropZoneGroup()
{
    auto *group = new QGroupBox(i18nc("@title:group", "Floating Drop Zone"));
    group->setObjectName(u"downloadDropZoneGroup"_s);
    auto *form = new QFormLayout(group);
    auto *show = checkBox(u"DownloadDropZone"_s, i18nc("@option:check", "Show a floating drop zone above other windows"));
    form->addRow(QString(), show);
    auto *opacity = new QSpinBox;
    opacity->setObjectName(u"kcfg_DownloadDropZoneOpacity"_s);
    opacity->setRange(20, 100);
    opacity->setSingleStep(5);
    opacity->setSuffix(i18nc("@item:valuesuffix percent", " %"));
    form->addRow(i18nc("@label:spinbox", "Opacity when not in use:"), opacity);
    explainUnavailable(opacity, i18nc("@info:tooltip", "Available when Show a floating drop zone above other windows is on"));
    opacity->setEnabled(show->isChecked());
    connect(show, &QCheckBox::toggled, opacity, &QWidget::setEnabled);
    auto *notice = new QLabel(i18nc("@info",
                                    "Drag links from a browser onto the drop zone to download them, and point at it to see the latest download. It is "
                                    "fully opaque while the pointer is over it. Drag its edge to move it. On Wayland, add a KWin window rule to keep it "
                                    "above other windows if it falls behind them."));
    notice->setObjectName(u"downloadDropZoneNotice"_s);
    notice->setWordWrap(true);
    form->addRow(notice);
    return group;
}
