// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QStringList>
#include <QUrl>

/**
 * Where the help for a part of Plasma Opus is, in the user documentation the
 * application installs under its data folder as Markdown, and online.
 */
namespace HelpTopics
{
/// A section of an installed document.
struct Topic {
    /// The document's path in the source tree, such as "docs/guides/keyboard.md".
    QString document;
    /// The GitHub-style anchor of a heading in it, or empty for its start.
    QString section;

    bool operator==(const Topic &other) const = default;
};

/// The parts of the application that open help on a topic of their own.
enum class Context {
    /// The main window, with no more specific part focused.
    MainWindow,
    /// A pane in Yazi mode.
    YaziMode,
    /// The Tags panel.
    TagPanel,
    /// The Keyboard Map dialog.
    KeyboardMap,
    /// The keymap import review.
    KeymapImport,
    /// The Nextcloud accounts dialog.
    NextcloudAccounts,
};

/// The help for @p context.
Topic forContext(Context context);

/**
 * The help for the tab with the key @p tabKey of the settings page identified
 * by @p pageId, the untranslated icon name that is unique to each page, or the
 * page's own help when the tab has none. Unknown pages get the interface help.
 */
Topic forSettingsPage(const QString &pageId, const QString &tabKey);

/// The identifiers of the settings pages, in the order Preferences shows them.
QStringList settingsPageIds();

/// The keys of the tabs of the settings page @p pageId that have help of their own.
QStringList settingsTabKeys(const QString &pageId);

/// Every document the application installs, relative to the help folder.
QStringList installedDocuments();

/// The GitHub-style anchor of a heading with the text @p heading.
QString slug(const QString &heading);

/**
 * The anchors of @p headings in order, with "-1", "-2" and so on added to
 * repeated ones, as GitHub numbers them.
 */
QStringList slugs(const QStringList &headings);

/// The local path of @p document, or an empty string when it isn't installed.
QString localPath(const QString &document);

/// The address of @p topic in the online documentation.
QUrl onlineUrl(const Topic &topic);

/**
 * The topic a link @p link in @p fromDocument points to, with its path
 * relative to the source tree, or an empty document for external links and
 * links that leave the source tree. A link with only an anchor stays in
 * @p fromDocument.
 */
Topic resolveLink(const QString &fromDocument, const QString &link);

/**
 * @p markdown made readable in the help, without the images it doesn't
 * load and the HTML blocks Qt renders badly. Images that @p document refers
 * to and that are installed with the help, PNG and JPEG screenshots, stay as
 * images of their local file; other images become their alternative text.
 * Picture sources are dropped, HTML links, bold text and paragraphs become
 * Markdown, and GitHub alert markers become a bold label.
 * @param document the installed document @p markdown comes from, used to find
 *        its images; without it, every image becomes its text
 */
QString prepareMarkdown(const QString &markdown, const QString &document = QString());

/// The folder the help is installed in, or an empty string when it isn't installed.
QString installedRoot();
}
