// SPDX-License-Identifier: GPL-3.0-or-later

#include "actionhelp.h"

#include <KLocalizedString>

#include <QHash>

namespace
{
QString viewModeNote()
{
    return i18nc("@info:whatsthis",
                 "Each pane keeps its own view, so the two panes can differ. New windows use the view mode chosen in Preferences › View › General.");
}

const QHash<QString, QString> &actionTexts()
{
    static const QHash<QString, QString> texts{
        {QStringLiteral("toggle_view_mode"),
         i18nc("@info:whatsthis",
               "Switches the active pane between the Details view, which lists items with columns, and the Icons view. View › Compact View and "
               "View › Card View offer two more layouts.")
             + QLatin1Char(' ') + viewModeNote()},
        {QStringLiteral("compact_view"), i18nc("@info:whatsthis", "Shows the active pane's folder in the Compact view.") + QLatin1Char(' ') + viewModeNote()},
        {QStringLiteral("card_view"), i18nc("@info:whatsthis", "Shows the active pane's folder as cards.") + QLatin1Char(' ') + viewModeNote()},
        {QStringLiteral("show_flat"),
         i18nc("@info:whatsthis",
               "Lists the files of the active pane's folder and of all its subfolders together, without the folders themselves. The choice is "
               "remembered for each location.")},
        {QStringLiteral("toggle_yazi_mode"),
         i18nc("@info:whatsthis",
               "Shows the active pane's folder in columns with its parent folder, for keyboard browsing. View › Yazi Mode Options sets the "
               "preview, the parent column and Vim keys.")},
        {QStringLiteral("dual_layout"), i18nc("@info:whatsthis", "Shows a second pane, so two folders are open at once. Turn it off to work in one pane.")},
        {QStringLiteral("stacked_layout"), i18nc("@info:whatsthis", "Places the second pane below the first rather than beside it.")},
        {QStringLiteral("switch_pane"),
         i18nc("@info:whatsthis",
               "Makes the other pane active and moves the keyboard focus to it. Actions such as Copy to Other Pane use the active pane's "
               "selection and the other pane's folder.")},
        {QStringLiteral("focus_first_pane"),
         i18nc("@info:whatsthis", "Makes the first pane, on the left or at the top, active and moves the keyboard focus to it.")},
        {QStringLiteral("focus_second_pane"),
         i18nc("@info:whatsthis", "Makes the second pane, on the right or at the bottom, active and moves the keyboard focus to it.")},
        {QStringLiteral("copy_to_other_pane"),
         i18nc("@info:whatsthis", "Copies the items selected in the active pane into the folder the other pane shows. Its tooltip names both folders.")},
        {QStringLiteral("move_to_other_pane"),
         i18nc("@info:whatsthis", "Moves the items selected in the active pane into the folder the other pane shows. Its tooltip names both folders.")},
        {QStringLiteral("swap_panes"),
         i18nc("@info:whatsthis",
               "Exchanges the two panes: their current tabs, or their whole sides, as chosen in Default pane swap in Preferences › Interface › "
               "Folders and Tabs.")},
        {QStringLiteral("link_panes"),
         i18nc("@info:whatsthis",
               "While linked, opening a folder in one pane opens the matching folder in the other, relative to the folders both panes started "
               "in. The panes unlink when a matching folder is missing or navigation leaves either folder.")},
        {QStringLiteral("dim_inactive_pane"),
         i18nc("@info:whatsthis",
               "Dims the pane that isn't active, so the active one stands out. Inactive pane opacity in Preferences › Interface › Folders and "
               "Tabs sets how much.")},
        {QStringLiteral("show_filter_bar"),
         i18nc("@info:whatsthis",
               "Shows a field that filters the active pane's folder by name. The count beside it shows how many items the filter shows; "
               "Edit › Clear Filter removes it. To look in subfolders or other locations, use Search.")},
        {QStringLiteral("new_tab"), i18nc("@info:whatsthis", "Opens a new tab in the active pane. Each pane has its own tabs.")},
        {QStringLiteral("panel_layout"), i18nc("@info:whatsthis", "Chooses whether Places and Folders share one Combined Panel or appear as separate panels.")},
        {QStringLiteral("customize_combined_panel"), i18nc("@info:whatsthis", "Chooses the sections the Combined Panel shows.")},
        {QStringLiteral("customize_main_toolbar"),
         i18nc("@info:whatsthis",
               "Lets you change the main toolbar and the pane toolbars: drag actions from the Toolbar Actions list onto a toolbar, drag items to "
               "reorder them, or right-click an item and choose Remove from Toolbar. Without the mouse, use Add to Toolbar and the Items on "
               "This Toolbar list. Removing an item keeps its saved command. Choose it again when you are done.")},
        {QStringLiteral("keyboard_hints"),
         i18nc("@info:whatsthis",
               "Labels the visible files and folders, location segments, tabs and places with keys to type, so you can reach them without the mouse.")},
        {QStringLiteral("keyboard_map"),
         i18nc("@info:whatsthis", "Lists every action with its shortcuts. Search them by name or by pressing keys, and export a printable reference.")},
        {QStringLiteral("show_shortcut_hints"),
         i18nc("@info:whatsthis", "Shows or hides the keys that work where the keyboard focus is, over the active pane.")},
    };
    return texts;
}
}

namespace ActionHelp
{
QStringList actionNames()
{
    QStringList names = actionTexts().keys();
    names.sort();
    return names;
}

QString text(const QString &actionName)
{
    return actionTexts().value(actionName);
}

QString text(Region region)
{
    switch (region) {
    case Region::FolderList:
        return i18nc("@info:whatsthis",
                     "The folder list shows the pane's folder. The View menu changes how it is shown: Details, Icons, Compact or Cards, flat, or in "
                     "Yazi columns. Right-click an item for what you can do with it, or the empty space for the folder.");
    case Region::TabBar:
        return i18nc("@info:whatsthis", "Each pane has its own tabs. Drag a tab to reorder it, and right-click one to duplicate, rename, pin or close it.");
    case Region::LocationBar:
        return i18nc("@info:whatsthis", "Shows where the pane is. Click a folder in the path to go there; Edit Location lets you type a location instead.");
    case Region::FilterBar:
        return i18nc("@info:whatsthis",
                     "Filters this pane's folder by name. The count shows how many items the filter shows, and the button beside it chooses whether "
                     "it applies to files, folders or both. The Clear name filter button removes only this filter; hidden files and ignored names stay "
                     "hidden.");
    }
    return {};
}

QString withShortcut(const QString &help, const QList<QKeySequence> &shortcuts)
{
    for (const QKeySequence &shortcut : shortcuts) {
        if (!shortcut.isEmpty()) {
            return i18nc("@info:whatsthis %1 is help text, %2 a keyboard shortcut", "%1\n\nShortcut: %2", help, shortcut.toString(QKeySequence::NativeText));
        }
    }
    return help;
}
}
