// SPDX-License-Identifier: GPL-3.0-or-later

// SettingsDialog: the Yazi mode pages, key presets and their conflicts.

#include "settingsdialog.h"

#include "folderpreview.h"
#include "listfilterfield.h"
#include "pane.h"
#include "settings.h"
#include "settingseffect.h"
#include "settingswidgets.h"
#include "yazimode.h"

#include <KActionCollection>
#include <KLocalizedString>
#include <KStandardAction>
#include <KXMLGUIFactory>
#include <KXmlGuiWindow>

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QToolBar>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
using SettingsWidgets::bound;
using SettingsWidgets::checkBox;
using SettingsWidgets::comboBox;

/**
 * The shortcuts of @p window's actions and of its panes' toolbar actions,
 * which a Yazi mode key preset can shadow. Actions whose shortcuts work only
 * while their own widget has the focus are left out.
 */
QList<YaziMode::ActionShortcuts> windowShortcuts(QWidget *window)
{
    auto *mainWindow = qobject_cast<KXmlGuiWindow *>(window);
    if (!mainWindow) {
        return {};
    }
    QList<QAction *> actions = mainWindow->actionCollection()->actions();
    const QList<Pane *> panes = mainWindow->findChildren<Pane *>();
    for (Pane *pane : panes) {
        const QList<QAction *> toolbarActions = pane->toolBar()->actions();
        for (QAction *action : toolbarActions) {
            if (!actions.contains(action)) {
                actions.append(action);
            }
        }
    }
    QList<YaziMode::ActionShortcuts> found;
    for (const QAction *action : std::as_const(actions)) {
        if (action->shortcuts().isEmpty() || action->shortcutContext() == Qt::WidgetShortcut) {
            continue;
        }
        QString text = KLocalizedString::removeAcceleratorMarker(action->text());
        if (text.isEmpty()) {
            text = action->objectName();
        }
        found.append({action->objectName(), text, action->shortcuts()});
    }
    return found;
}

YaziMode::Preset yaziPreset(int setting)
{
    return setting == Settings::EnumYaziKeyPreset::Vim ? YaziMode::Preset::Vim : YaziMode::Preset::Standard;
}
}

QWidget *SettingsDialog::createYaziActivationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("yaziActivationPage"));
    auto *layout = new QVBoxLayout(page);
    const auto addPane = [page, layout](const QString &title, const QString &side) {
        auto *group = new QGroupBox(title, page);
        auto *groupLayout = new QVBoxLayout(group);
        groupLayout->addWidget(checkBox(QStringLiteral("Yazi%1PaneDefault").arg(side), i18nc("@option:check", "Use Yazi mode by default")));
        groupLayout->addWidget(checkBox(QStringLiteral("Yazi%1PaneRestore").arg(side), i18nc("@option:check", "Restore the mode from the last session")));
        layout->addWidget(group);
    };
    addPane(i18nc("@title:group", "First Pane"), QStringLiteral("Left"));
    addPane(i18nc("@title:group", "Second Pane"), QStringLiteral("Right"));
    auto *notice = new QLabel(i18nc("@info",
                                    "When a window opens, a pane that restores its mode starts in Yazi mode if it was in Yazi mode when the last "
                                    "session was saved. Otherwise, or when Interface › Folders and Tabs › On startup doesn't restore the last "
                                    "session, the pane starts with its default. Switching to a workspace or restoring its layout still applies "
                                    "the workspace's Yazi mode behavior, as chosen on the Workspace Layouts tab. Open panes keep their mode; use "
                                    "View › Yazi Mode to change it."),
                              page);
    notice->setObjectName(QStringLiteral("yaziActivationNotice"));
    notice->setWordWrap(true);
    layout->addWidget(notice);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createYaziColumnsPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("yaziColumnsPage"));
    auto *layout = new QVBoxLayout(page);
    const auto notice = [page](const QString &name, const QString &text) {
        auto *label = new QLabel(text, page);
        label->setObjectName(name);
        label->setWordWrap(true);
        return label;
    };

    auto *shown = new QGroupBox(i18nc("@title:group", "Shown Columns"), page);
    auto *shownLayout = new QVBoxLayout(shown);
    shownLayout->addWidget(checkBox(QStringLiteral("YaziParentColumnVisible"), i18nc("@option:check", "Show the parent column")));
    shownLayout->addWidget(checkBox(QStringLiteral("YaziPreviewVisible"), i18nc("@option:check", "Show the preview column")));
    shownLayout->addWidget(
        notice(QStringLiteral("yaziShownColumnsNotice"),
               i18nc("@info",
                     "The current folder's column is always shown. A pane whose parent or preview column was shown or hidden "
                     "with View › Yazi Mode Options › Yazi Parent Column or View › Yazi Mode Options › Yazi Preview keeps its own choice.")));
    layout->addWidget(shown);

    auto *widths = new QGroupBox(i18nc("@title:group", "Column Widths"), page);
    auto *widthsLayout = new QVBoxLayout(widths);
    m_yaziColumnRatios = bound(new YaziColumnRatiosEditor, QStringLiteral("YaziColumnRatios"), "ratios");
    widthsLayout->addWidget(m_yaziColumnRatios);
    widthsLayout->addWidget(notice(QStringLiteral("yaziColumnWidthsNotice"),
                                   i18nc("@info",
                                         "Only the proportions of the widths matter. Dragging the edge between two columns in a pane gives that "
                                         "pane its own widths, in pixels, and half a second later makes them the widths shown here. Other open "
                                         "panes use these widths when they are applied, and new windows start with them.")));
    layout->addWidget(widths);

    auto *narrow = new QGroupBox(i18nc("@title:group", "Narrow Panes"), page);
    auto *narrowLayout = new QVBoxLayout(narrow);
    narrowLayout->addWidget(notice(QStringLiteral("yaziNarrowPanesNotice"),
                                   i18nc("@info",
                                         "The columns adapt to each pane's own width, so the other file pane is never resized or hidden. In "
                                         "a pane narrower than about %1 pixels, the preview column is hidden first; below about %2 pixels, "
                                         "the parent column is hidden too, so the current column stays at least %3 pixels wide. Hidden "
                                         "columns return when the pane is widened.",
                                         YaziMode::ThreeColumnWidth,
                                         YaziMode::TwoColumnWidth,
                                         YaziMode::MinimumCurrentWidth)));
    layout->addWidget(narrow);
    layout->addStretch();

    // Dragging a column's edge saves new widths while the dialog may be open; show them unless the widths were changed here.
    m_savedYaziColumnRatios = Settings::yaziColumnRatios();
    connect(Settings::self(), &Settings::configChanged, m_yaziColumnRatios, [this] {
        const QList<int> saved = Settings::yaziColumnRatios();
        if (m_yaziColumnRatios->ratios() == m_savedYaziColumnRatios) {
            m_yaziColumnRatios->setRatios(saved);
        }
        m_savedYaziColumnRatios = saved;
    });
    return page;
}

QWidget *SettingsDialog::createYaziKeyboardPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("yaziKeyboardPage"));
    auto *layout = new QVBoxLayout(page);
    const auto notice = [page](const QString &name, const QString &text) {
        auto *label = new QLabel(text, page);
        label->setObjectName(name);
        label->setWordWrap(true);
        return label;
    };

    auto *preset = new QGroupBox(i18nc("@title:group", "Key Preset"), page);
    auto *presetLayout = new QVBoxLayout(preset);
    m_yaziKeyPreset = comboBox(QStringLiteral("YaziKeyPreset"),
                               {i18nc("@item:inlistbox Yazi mode key preset", "Standard keys"),
                                i18nc("@item:inlistbox Yazi mode key preset", "Yazi-style keys (Vim-style movement and multi-key actions)")});
    m_yaziKeyPreset->setAccessibleName(i18nc("@label:listbox accessible name", "Key preset"));
    presetLayout->addWidget(m_yaziKeyPreset);
    presetLayout->addWidget(notice(QStringLiteral("yaziKeyPresetNotice"),
                                   i18nc("@info",
                                         "The preset applies to both panes whenever they are in Yazi mode. View › Yazi Mode Options › Vim-Style Keys "
                                         "in Yazi Mode switches between the presets too. The keys of a preset are fixed and can't be "
                                         "changed one by one.")));
    layout->addWidget(preset);

    auto *keys = new QGroupBox(i18nc("@title:group", "Preset Keys"), page);
    auto *keysLayout = new QVBoxLayout(keys);
    m_yaziKeyBindings = new QTreeWidget(keys);
    m_yaziKeyBindings->setObjectName(QStringLiteral("yaziKeyBindings"));
    m_yaziKeyBindings->setAccessibleName(i18nc("@label accessible name", "Keys of the chosen preset"));
    m_yaziKeyBindings->setHeaderLabels({i18nc("@title:column", "Keys"), i18nc("@title:column", "Command")});
    m_yaziKeyBindings->setRootIsDecorated(false);
    m_yaziKeyBindings->setUniformRowHeights(true);
    m_yaziKeyBindings->setMinimumHeight(m_yaziKeyBindings->fontMetrics().height() * 12);
    keysLayout->addWidget(new ListFilterField(m_yaziKeyBindings,
                                              i18nc("@label accessible name", "Filter preset keys"),
                                              i18nc("@info:placeholder", "Filter by key or command…"),
                                              keys));
    keysLayout->addWidget(m_yaziKeyBindings);
    m_yaziKeyCounts = notice(QStringLiteral("yaziKeyCountsNotice"),
                             i18nc("@info",
                                   "Type a number before a command to repeat it, as in 5j. Digits from 1 to 9 begin a count, so "
                                   "they don't jump to an item whose name starts with them."));
    keysLayout->addWidget(m_yaziKeyCounts);
    layout->addWidget(keys);

    auto *conflicts = new QGroupBox(i18nc("@title:group", "Conflicts"), page);
    auto *conflictsLayout = new QVBoxLayout(conflicts);
    m_yaziKeyConflictSummary = notice(QStringLiteral("yaziKeyConflictSummary"), {});
    conflictsLayout->addWidget(m_yaziKeyConflictSummary);
    m_yaziKeyConflicts = new QListWidget(conflicts);
    m_yaziKeyConflicts->setObjectName(QStringLiteral("yaziKeyConflicts"));
    m_yaziKeyConflicts->setAccessibleName(i18nc("@label accessible name", "Conflicts of the chosen preset"));
    m_yaziKeyConflicts->setWordWrap(true);
    conflictsLayout->addWidget(m_yaziKeyConflicts);
    conflictsLayout->addWidget(notice(QStringLiteral("yaziKeyConflictsNotice"),
                                      i18nc("@info",
                                            "A window shortcut listed here doesn't run while a Yazi mode column has the keyboard "
                                            "focus, because the preset uses its first key. It still runs from the menus and "
                                            "toolbars, and from the keyboard when the focus is elsewhere, such as in a pane that "
                                            "isn't in Yazi mode. To use it in Yazi mode too, give the action another shortcut.")));
    auto *configureShortcuts = new QPushButton(i18nc("@action:button", "Configure Keyboard Shortcuts…"), conflicts);
    configureShortcuts->setObjectName(QStringLiteral("yaziConfigureShortcuts"));
    SettingsEffect::mark(configureShortcuts, SettingsEffect::Kind::External, SettingsEffect::shortcutsWindow());
    auto *mainWindow = qobject_cast<KXmlGuiWindow *>(parentWidget());
    const QPointer<QAction> shortcutsAction =
        mainWindow ? mainWindow->actionCollection()->action(KStandardAction::name(KStandardAction::KeyBindings)) : nullptr;
    configureShortcuts->setEnabled(!shortcutsAction.isNull());
    // Preferences stays open, so the conflicts update once the shortcuts are saved.
    connect(configureShortcuts, &QPushButton::clicked, this, [shortcutsAction] {
        if (shortcutsAction) {
            shortcutsAction->trigger();
        }
    });
    if (mainWindow && mainWindow->guiFactory()) {
        connect(mainWindow->guiFactory(), &KXMLGUIFactory::shortcutsSaved, this, &SettingsDialog::updateYaziKeyPreview);
    }
    auto *buttonRow = new QHBoxLayout;
    buttonRow->addWidget(configureShortcuts);
    buttonRow->addStretch();
    conflictsLayout->addLayout(buttonRow);
    layout->addWidget(conflicts);

    layout->addWidget(notice(QStringLiteral("yaziKeyboardAccessibilityNotice"),
                             i18nc("@info",
                                   "Keys are never taken from typing: the preset applies only while a Yazi mode column has the "
                                   "keyboard focus, and not in line edits, search and filter fields, the location bar, editors, "
                                   "spin boxes, drop-down lists, the terminal or while renaming an item in place. Neither preset "
                                   "uses Tab or Shift+Tab, so they keep switching panes and moving the keyboard focus. Escape "
                                   "cancels keys typed toward a longer key sequence; otherwise it does what it does elsewhere, "
                                   "such as clearing the selection or cancelling a search started from the columns.")));
    layout->addStretch();

    connect(m_yaziKeyPreset, &QComboBox::currentIndexChanged, this, [this] {
        m_confirmedYaziKeyPreset = -1;
        updateYaziKeyPreview();
    });
    // View › Yazi Mode Options › Vim-Style Keys in Yazi Mode saves the preset while the dialog may be open; show it unless the preset was changed here.
    m_savedYaziKeyPreset = Settings::yaziKeyPreset();
    connect(Settings::self(), &Settings::configChanged, m_yaziKeyPreset, [this] {
        const int saved = Settings::yaziKeyPreset();
        if (m_yaziKeyPreset->currentIndex() == m_savedYaziKeyPreset && saved != m_savedYaziKeyPreset) {
            m_yaziKeyPreset->setCurrentIndex(saved);
            // KConfigDialogManager only notices the user choosing a preset.
            updateButtons();
        }
        m_savedYaziKeyPreset = saved;
    });
    updateYaziKeyPreview();
    return page;
}

void SettingsDialog::updateYaziKeyPreview()
{
    const int preset = std::max(0, m_yaziKeyPreset->currentIndex());
    const YaziMode::Keymap keymap = YaziMode::presetKeymap(yaziPreset(preset));

    // One row per command, listing its keys, in the order of the preset.
    QList<std::pair<YaziMode::Command, QStringList>> rows;
    for (const YaziMode::Binding &binding : keymap.bindings) {
        auto row = std::find_if(rows.begin(), rows.end(), [&binding](const auto &candidate) {
            return candidate.first == binding.command;
        });
        if (row == rows.end()) {
            rows.append(std::pair{binding.command, QStringList()});
            row = rows.end() - 1;
        }
        row->second.append(YaziMode::sequenceText(binding.keys));
    }
    m_yaziKeyBindings->clear();
    for (const auto &[command, keys] : std::as_const(rows)) {
        auto *item = new QTreeWidgetItem(m_yaziKeyBindings, {keys.join(i18nc("@item separator of keys", ", ")), YaziMode::commandText(command)});
        item->setData(0, Qt::UserRole, YaziMode::commandId(command));
    }
    m_yaziKeyBindings->resizeColumnToContents(0);
    m_yaziKeyCounts->setVisible(keymap.counts);

    const QStringList conflicts = yaziKeyConflicts(preset);
    m_yaziKeyConflicts->clear();
    m_yaziKeyConflicts->addItems(conflicts);
    m_yaziKeyConflicts->setVisible(!conflicts.isEmpty());
    m_yaziKeyConflictSummary->setText(conflicts.isEmpty() ? i18nc("@info", "No conflicts: every key of the preset works, and so do the window's shortcuts.")
                                                          : i18ncp("@info",
                                                                   "This preset has 1 conflict while a Yazi mode column has the keyboard focus:",
                                                                   "This preset has %1 conflicts while a Yazi mode column has the keyboard focus:",
                                                                   conflicts.size()));
}

QStringList SettingsDialog::yaziKeyConflicts(int preset) const
{
    const YaziMode::Keymap keymap = YaziMode::presetKeymap(yaziPreset(preset));
    return keymapConflicts(keymap, YaziMode::shadowedShortcuts(keymap, windowActionShortcuts()));
}

QList<YaziMode::ActionShortcuts> SettingsDialog::windowActionShortcuts() const
{
    return windowShortcuts(parentWidget());
}

QStringList SettingsDialog::keymapConflicts(const YaziMode::Keymap &keymap, const QList<YaziMode::ShadowedShortcut> &shadowed)
{
    const auto keysText = [&keymap](int binding) {
        return YaziMode::sequenceText(keymap.bindings.at(binding).keys);
    };
    const auto commandText = [&keymap](int binding) {
        return YaziMode::commandText(keymap.bindings.at(binding).command);
    };
    QStringList found;
    const QList<YaziMode::Conflict> conflicts = YaziMode::conflicts(keymap);
    for (const YaziMode::Conflict &conflict : conflicts) {
        if (conflict.second < 0) {
            found.append(
                i18nc("@item %1 keys, %2 Yazi mode command", "%1 can't be typed, so “%2” doesn't run", keysText(conflict.first), commandText(conflict.first)));
        } else {
            found.append(i18nc("@item %1 and %3 keys, %2 and %4 Yazi mode commands",
                               "%1 for “%2” and %3 for “%4” begin the same way, so one of them doesn't run",
                               keysText(conflict.first),
                               commandText(conflict.first),
                               keysText(conflict.second),
                               commandText(conflict.second)));
        }
    }
    for (const YaziMode::ShadowedShortcut &shortcut : shadowed) {
        const QString shortcutText = shortcut.shortcut.toString(QKeySequence::NativeText);
        const QString key = YaziMode::keyText(YaziMode::normalizedKey(shortcut.shortcut[0]));
        const auto single = std::find_if(shortcut.bindings.cbegin(), shortcut.bindings.cend(), [&keymap](int binding) {
            return keymap.bindings.at(binding).keys.size() == 1;
        });
        if (single != shortcut.bindings.cend() && shortcut.shortcut.count() == 1) {
            found.append(i18nc("@item %1 shortcut, %2 window action, %3 Yazi mode command",
                               "%1 runs “%3” instead of “%2”",
                               shortcutText,
                               shortcut.text,
                               commandText(*single)));
        } else if (single != shortcut.bindings.cend()) {
            found.append(i18nc("@item %1 shortcut, %2 window action, %3 its first key, %4 Yazi mode command",
                               "%1 doesn't run “%2”: %3 runs “%4”",
                               shortcutText,
                               shortcut.text,
                               key,
                               commandText(*single)));
        } else if (!shortcut.bindings.isEmpty()) {
            QStringList examples;
            for (int binding : std::as_const(shortcut.bindings)) {
                if (examples.size() < 3) {
                    examples.append(keysText(binding));
                }
            }
            found.append(i18nc("@item %1 shortcut, %2 window action, %3 its first key, %4 key sequences such as gg, gh",
                               "%1 doesn't run “%2”: %3 begins key sequences such as %4",
                               shortcutText,
                               shortcut.text,
                               key,
                               examples.join(i18nc("@item separator of keys", ", "))));
        } else {
            found.append(i18nc("@item %1 shortcut, %2 window action, %3 its first key, a digit",
                               "%1 doesn't run “%2”: %3 begins a count, which repeats the next command",
                               shortcutText,
                               shortcut.text,
                               key));
        }
    }
    return found;
}

bool SettingsDialog::confirmYaziKeyPreset()
{
    const int chosen = m_yaziKeyPreset->currentIndex();
    if (chosen == Settings::yaziKeyPreset() || chosen == m_confirmedYaziKeyPreset) {
        return true;
    }
    const QStringList conflicts = yaziKeyConflicts(chosen);
    if (conflicts.isEmpty()
        || m_confirmYaziKeys(i18nc("@info %1 key preset",
                                   "While a Yazi mode column has the keyboard focus, “%1” has these conflicts. To keep a window "
                                   "shortcut working there, give its action another shortcut in Configure Keyboard Shortcuts. "
                                   "Apply the preset anyway?",
                                   m_yaziKeyPreset->currentText()),
                             conflicts)) {
        m_confirmedYaziKeyPreset = chosen;
        return true;
    }
    m_yaziKeyPreset->setCurrentIndex(Settings::yaziKeyPreset());
    updateButtons();
    return false;
}

QWidget *SettingsDialog::createYaziPreviewPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("yaziPreviewPage"));
    auto *layout = new QVBoxLayout(page);
    const auto notice = [page](const QString &name, const QString &text) {
        auto *label = new QLabel(text, page);
        label->setObjectName(name);
        label->setWordWrap(true);
        return label;
    };

    auto *content = new QGroupBox(i18nc("@title:group", "Preview Column"), page);
    auto *contentLayout = new QVBoxLayout(content);
    auto *contentForm = new QFormLayout;
    QComboBox *contentChoice = comboBox(QStringLiteral("YaziPreviewContent"),
                                        {i18nc("@item:inlistbox Yazi preview column content", "The focused item's preview"),
                                         i18nc("@item:inlistbox Yazi preview column content", "The focused item's file information")});
    contentForm->addRow(i18nc("@label:listbox", "Show:"), contentChoice);
    contentLayout->addLayout(contentForm);
    contentLayout->addWidget(notice(QStringLiteral("yaziPreviewContentNotice"),
                                    i18nc("@info",
                                          "A pane switched with View › Yazi Mode Options › File Information in Yazi Preview, or with i with the "
                                          "Yazi-style keys, keeps its own choice; other open panes follow this one when it is "
                                          "applied. Whether the preview column is shown is set on the Columns tab.")));
    layout->addWidget(content);

    auto *previews = new QGroupBox(i18nc("@title:group", "Preview Settings"), page);
    auto *previewsLayout = new QVBoxLayout(previews);
    previewsLayout->addWidget(notice(QStringLiteral("yaziPreviewSettingsNotice"),
                                     i18nc("@info",
                                           "The preview column shows the preview panel's previews with its settings: Interface › "
                                           "Previews sets audio and video autoplay, formatted HTML and Markdown, line numbers, syntax "
                                           "highlighting and Maximum text in preview panel, which also limits remote text "
                                           "downloads. Gallery › Display sets the image background, and Tagging › Embedded "
                                           "Metadata the properties read from images and media. Skip files larger than, Show "
                                           "previews for and Show previews in remote folders apply to thumbnails in the folder "
                                           "view, not to the preview column. Other remote files are downloaded up to fixed size "
                                           "limits, and a folder's preview lists at most %1 entries.",
                                           FolderPreview::EntryLimit)));
    auto *showPreviews = new QPushButton(i18nc("@action:button", "Go to Interface › Previews"), previews);
    showPreviews->setObjectName(QStringLiteral("yaziShowPreviewSettings"));
    connect(showPreviews, &QPushButton::clicked, this, [this] {
        setCurrentPage(m_toolbarPage);
        m_toolbarTabs->setCurrentWidget(findChild<QWidget *>(QStringLiteral("previewsPage")));
    });
    auto *buttonRow = new QHBoxLayout;
    buttonRow->addWidget(showPreviews);
    buttonRow->addStretch();
    previewsLayout->addLayout(buttonRow);
    layout->addWidget(previews);

    auto *information = new QGroupBox(i18nc("@title:group", "File Information"), page);
    auto *informationLayout = new QVBoxLayout(information);
    informationLayout->addWidget(notice(QStringLiteral("yaziInformationNotice"),
                                        i18nc("@info",
                                              "File information shows the item's type, size, modification date, permissions, "
                                              "owner and group, and the target of a link, rather than the fields chosen in "
                                              "Interface › Information Panel. In a tag library, it adds the library's fields, "
                                              "and the item's tags when Tagging › Tags › Show the tags of the selected item is "
                                              "checked.")));
    layout->addWidget(information);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createYaziWorkspaceLayoutsPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("yaziWorkspaceLayoutsPage"));
    auto *layout = new QVBoxLayout(page);
    const auto notice = [page](const QString &name, const QString &text) {
        auto *label = new QLabel(text, page);
        label->setObjectName(name);
        label->setWordWrap(true);
        return label;
    };

    auto *restore = new QGroupBox(i18nc("@title:group", "Restore When Switching Workspaces"), page);
    auto *restoreLayout = new QVBoxLayout(restore);
    restoreLayout->addWidget(checkBox(QStringLiteral("YaziWorkspaceRestoreMode"), i18nc("@option:check", "Each pane's Yazi mode")));
    restoreLayout->addWidget(checkBox(QStringLiteral("YaziWorkspaceRestoreColumns"),
                                      i18nc("@option:check", "Each pane's Yazi columns: preview column, preview content, parent column and widths")));
    restoreLayout->addWidget(notice(QStringLiteral("yaziWorkspaceRestoreNotice"),
                                    i18nc("@info",
                                          "These options apply when switching to a workspace whose behaviors include Yazi mode, or "
                                          "restoring its saved layout. A part that isn't restored keeps the pane's current state. They "
                                          "never change the pane's view mode, tabs or locations, which follow the Workspaces options, "
                                          "and never change a workspace's saved layout or behaviors: saving a layout still records each "
                                          "pane's Yazi mode and columns.")));
    layout->addWidget(restore);

    auto *defaults = new QGroupBox(i18nc("@title:group", "New Workspaces"), page);
    auto *defaultsLayout = new QVBoxLayout(defaults);
    m_yaziWorkspaceDefault = notice(QStringLiteral("yaziWorkspaceDefault"), {});
    defaultsLayout->addWidget(m_yaziWorkspaceDefault);
    defaultsLayout->addWidget(notice(QStringLiteral("yaziWorkspaceBehaviorNotice"),
                                     i18nc("@info",
                                           "Whether new workspaces include the Yazi mode behavior is chosen with the other behaviors "
                                           "they start with, under Workspaces › Behaviors. Existing workspaces keep their own "
                                           "choice; change it in View › Workspaces › Manage Workspaces…, under Workspace Behaviors.")));
    auto *showBehaviors = new QPushButton(i18nc("@action:button", "Go to Workspaces › Behaviors"), defaults);
    showBehaviors->setObjectName(QStringLiteral("yaziShowWorkspaceBehaviors"));
    connect(showBehaviors, &QPushButton::clicked, this, [this] {
        setCurrentPage(m_workspacePage);
        m_workspaceTabs->setCurrentWidget(findChild<QWidget *>(QStringLiteral("workspaceBehaviorsPage")));
    });
    auto *buttonRow = new QHBoxLayout;
    buttonRow->addWidget(showBehaviors);
    buttonRow->addStretch();
    defaultsLayout->addLayout(buttonRow);
    layout->addWidget(defaults);
    layout->addStretch();
    return page;
}

void SettingsDialog::updateYaziWorkspaceDefault()
{
    const auto *mode = findChild<QComboBox *>(QStringLiteral("kcfg_WorkspaceDefaultBehaviorMode"));
    const auto *yazi = findChild<QCheckBox *>(QStringLiteral("kcfg_WorkspaceDefaultYaziMode"));
    if (!m_yaziWorkspaceDefault || !mode || !yazi) {
        return;
    }
    QString text;
    switch (mode->currentIndex()) {
    case Settings::EnumWorkspaceDefaultBehaviorMode::All:
        text = i18nc("@info", "New workspaces apply all behaviors, so they restore Yazi mode as chosen above.");
        break;
    case Settings::EnumWorkspaceDefaultBehaviorMode::Selected:
        text = yazi->isChecked() ? i18nc("@info", "New workspaces apply selected behaviors, including Yazi mode, so they restore it as chosen above.")
                                 : i18nc("@info",
                                         "New workspaces apply selected behaviors without Yazi mode, so switching to them keeps "
                                         "each pane's Yazi mode and columns.");
        break;
    default:
        text = i18nc("@info", "New workspaces apply no behaviors, so switching to them keeps each pane's Yazi mode and columns.");
        break;
    }
    m_yaziWorkspaceDefault->setText(text);
}

QWidget *SettingsDialog::createYaziResetRow()
{
    auto *row = new QWidget;
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins({});
    auto *reset = new QPushButton(QIcon::fromTheme(QStringLiteral("edit-reset")), i18nc("@action:button", "Restore Yazi Mode Defaults"), row);
    reset->setObjectName(QStringLiteral("resetYaziMode"));
    reset->setToolTip(i18nc("@info:tooltip", "Sets every option on the Yazi Mode tabs to its default. Apply or OK saves the change; Cancel discards it."));
    connect(reset, &QPushButton::clicked, this, [this] {
        if (m_confirmYaziReset(i18nc("@info",
                                     "Restore the defaults of every option on the Yazi Mode tabs? When applied, open panes also drop the "
                                     "columns, preview content and widths chosen for them and follow the defaults, but stay in or out of "
                                     "Yazi mode. Saved workspaces with their layouts and behaviors, the Yazi mode behavior of new "
                                     "workspaces under Workspaces › Behaviors, keyboard shortcuts and other settings are kept. Until they "
                                     "are applied, Cancel in Preferences discards the defaults."))) {
            resetYaziModeToDefaults();
        }
    });
    layout->addWidget(reset, 0, Qt::AlignTop);
    auto *note = new QLabel(i18nc("@info",
                                  "Saved workspaces, the Yazi mode behavior of new workspaces under Workspaces › Behaviors, "
                                  "keyboard shortcuts and other settings are kept."),
                            row);
    note->setObjectName(QStringLiteral("yaziResetNotice"));
    note->setWordWrap(true);
    layout->addWidget(note, 1);
    return row;
}

void SettingsDialog::resetYaziModeToDefaults()
{
    m_yaziResetPending = true;
    setEditorValues(YaziMode::defaultSettings(Settings::self()));
}

void SettingsDialog::setYaziResetConfirmation(std::function<bool(const QString &)> confirm)
{
    m_confirmYaziReset = std::move(confirm);
}

int SettingsDialog::yaziShadowedShortcutCount(int preset) const
{
    return YaziMode::shadowedShortcuts(YaziMode::presetKeymap(yaziPreset(preset)), windowShortcuts(parentWidget())).size();
}
