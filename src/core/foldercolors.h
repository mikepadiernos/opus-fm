// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QColor>
#include <QIcon>
#include <QString>
#include <QStringList>

class KFileItem;
class QUrl;

/**
 * Folder colours set in Folder Appearance and stored in a folder's Plasma
 * Opus metadata, and how they are shown on folder icons and names.
 */
namespace FolderColors
{
/// How folder colours are shown, matching the FolderColorStyle setting.
enum class Style {
    /// A coloured variant of the theme's folder icon, or a tinted icon.
    Icon,
    /// A coloured dot on the folder icon.
    Badge,
    /// Coloured folder names; icons are unchanged.
    Name,
    /// Folder colours are not shown.
    Hidden,
};

/// The folder colour style configured in Settings.
Style configured();

/**
 * The colour of a local folder: its own colour from Folder Appearance, or
 * else the colour of the first matching folder colour rule. Invalid when
 * neither applies. Results are cached for two seconds, since views ask for
 * them whenever rows are drawn.
 */
QColor color(const QString &localPath);
/// The colour of @p url when it is a local folder, otherwise invalid.
QColor color(const QUrl &url);
/// Forgets cached folder colours and reads the rules again, such as after a folder colour or the settings change.
void clearCache();

/**
 * The icon theme's coloured variant of a plain folder icon, such as
 * "folder-red", for the label colour nearest to @p color.
 * @returns an empty string for other icons, invalid colours or themes
 *          without the variant
 */
QString themedIconName(const QString &iconName, const QColor &color);

/**
 * Shows @p color on a folder icon in @p style. Without a colour, or in the
 * Name and Hidden styles, the folder follows the accent colour, as
 * followAccent() does; a badge is drawn on the accent-coloured folder.
 * @param icon the icon as the view would draw it, including overlays
 * @param iconName the item's icon name, used for themed variants
 * @param overlays the item's emblems; icons with emblems are tinted rather
 *        than replaced, so the emblems stay visible
 * @returns @p icon unchanged for previews and other icons that aren't the
 *          theme's icon for @p iconName
 */
QIcon decorate(const QIcon &icon, const QString &iconName, const QStringList &overlays, const QColor &color, Style style);

/**
 * Whether @p iconName is a folder icon that follows the accent colour: plain
 * and special folders ("folder", "folder-documents", "inode-directory"), and
 * the home and desktop folders.
 */
bool isFolderIconName(const QString &iconName);

/**
 * Recolours a folder icon to the application palette's accent colour, as
 * Breeze's folders follow it through ColorScheme-Accent, so icon themes whose
 * folders keep their own colour follow it too. Only the icon's dominant hue
 * changes; greys, outlines, other hues and transparency are kept, and
 * lightness differences within that hue are preserved. Selected pixmaps blend
 * the accent with the selection text colour as KDE does, and disabled pixmaps
 * are left to the source icon. The colours are read when the icon is drawn,
 * so accent changes apply on the next repaint.
 * @returns @p icon unchanged when the FolderIconsFollowAccent setting is off,
 *          for null icons and for icons that aren't folders
 */
QIcon followAccent(const QIcon &icon, const QString &iconName);

/// A round dot of @p color, for places that show a colour without an icon.
QIcon dot(const QColor &color);

/**
 * Darkens a folder icon when the final component of @p url begins
 * with a dot. The caller must ensure the URL identifies a folder.
 * @returns the original icon for other URLs
 */
QIcon shadeHidden(const QIcon &icon, const QUrl &url);

/**
 * Applies the configured local folder colour, or else the accent colour, and
 * shades dot-prefixed folders.
 * @returns @p icon unchanged for files
 */
QIcon decorate(const QIcon &icon, const KFileItem &item);

/**
 * The colour for the name of a local folder item when the configured style
 * colours names, made readable on @p background; otherwise invalid.
 */
QColor nameColor(const KFileItem &item, const QColor &background);
}
