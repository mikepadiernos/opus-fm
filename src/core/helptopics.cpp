// SPDX-License-Identifier: GPL-3.0-or-later

#include "helptopics.h"

#include <QDir>
#include <QHash>
#include <QRegularExpression>
#include <QStandardPaths>

namespace
{
const QString Readme = QStringLiteral("README.md");
const QString Keyboard = QStringLiteral("docs/guides/keyboard.md");
const QString Tagging = QStringLiteral("docs/guides/tagging.md");
const QString Yazi = QStringLiteral("docs/guides/yazi-mode.md");
const QString Plasma = QStringLiteral("docs/integrations/kde-plasma.md");
const QString Nextcloud = QStringLiteral("docs/integrations/nextcloud.md");
const QString Caveats = QStringLiteral("docs/CAVEATS.md");

/// Where the installed documents are, under the generic data folders.
const QString HelpFolder = QStringLiteral("opus-file-manager/help/");

const QString OnlineRoot = QStringLiteral("https://github.com/mikepadiernos/plasma-opus/blob/main/");

struct SettingsPage {
    QString id;
    HelpTopics::Topic page;
    /// The help for the page's tabs by their keys, where it differs from the page's.
    QHash<QString, HelpTopics::Topic> tabs;
};

const QList<SettingsPage> &settingsPages()
{
    static const QList<SettingsPage> pages = [] {
        const HelpTopics::Topic interface{Readme, QStringLiteral("customize-the-interface")};
        const HelpTopics::Topic personalize{Readme, QStringLiteral("personalize")};
        const HelpTopics::Topic terminals{Plasma, QStringLiteral("terminals-and-command-history")};
        return QList<SettingsPage>{
            {QStringLiteral("configure"), interface, {}},
            {QStringLiteral("preferences-desktop-locale"), interface, {}},
            {QStringLiteral("document-save"), interface, {}},
            {QStringLiteral("window"), interface, {}},
            {QStringLiteral("preferences-desktop-theme"), personalize, {}},
            {QStringLiteral("org.kde.opusfilemanager"), personalize, {}},
            {QStringLiteral("view-list-icons"), {Readme, QStringLiteral("browse-and-preview")}, {}},
            {QStringLiteral("view-file-columns"),
             {Yazi, QStringLiteral("settings")},
             {
                 {QStringLiteral("activation"), {Yazi, QStringLiteral("activation")}},
                 {QStringLiteral("columns"), {Yazi, QStringLiteral("columns")}},
                 {QStringLiteral("keyboard"), {Yazi, QStringLiteral("keyboard-1")}},
                 {QStringLiteral("preview"), {Yazi, QStringLiteral("preview")}},
                 {QStringLiteral("workspace-layouts"), {Yazi, QStringLiteral("workspace-layouts")}},
             }},
            {QStringLiteral("input-keyboard"),
             {Keyboard, QString()},
             {
                 {QStringLiteral("shortcuts"), {Keyboard, QStringLiteral("the-shortcuts-tab")}},
                 {QStringLiteral("navigation"), {Keyboard, QStringLiteral("navigation")}},
                 {QStringLiteral("vim-mode"), {Keyboard, QStringLiteral("vim-style-navigation")}},
                 {QStringLiteral("hints"), {Keyboard, QStringLiteral("hint-settings")}},
                 {QStringLiteral("command-palette"), {Keyboard, QStringLiteral("command-palette")}},
                 {QStringLiteral("keyboard-hints"), {Keyboard, QStringLiteral("keyboard-hint-settings")}},
             }},
            {QStringLiteral("application-menu"), interface, {}},
            {QStringLiteral("package-x-generic"), {Plasma, QStringLiteral("archives-and-application-packages")}, {}},
            {QStringLiteral("folder"), {Readme, QStringLiteral("manage-files")}, {}},
            {QStringLiteral("tag"),
             {Tagging, QStringLiteral("settings")},
             {
                 {QStringLiteral("privacy"), {Tagging, QStringLiteral("privacy-tab")}},
                 {QStringLiteral("libraries"), {Tagging, QStringLiteral("libraries-tab")}},
                 {QStringLiteral("tags"), {Tagging, QStringLiteral("tags-tab")}},
                 {QStringLiteral("search"), {Tagging, QStringLiteral("search-tab")}},
                 {QStringLiteral("fields"), {Tagging, QStringLiteral("fields-tab")}},
                 {QStringLiteral("embedded-metadata"), {Tagging, QStringLiteral("embedded-metadata-tab")}},
             }},
            {QStringLiteral("view-grid"), {Readme, QStringLiteral("find-and-organize")}, {}},
            {QStringLiteral("view-preview"), {Readme, QStringLiteral("browse-and-preview")}, {}},
            {QStringLiteral("view-pim-notes"), {Plasma, QStringLiteral("editors-documents-and-media")}, {}},
            {QStringLiteral("utilities-terminal"), {Readme, QStringLiteral("manage-files")}, {{QStringLiteral("embedded-terminal"), terminals}}},
            {QStringLiteral("plasma"),
             {Plasma, QStringLiteral("desktop-services")},
             {{QStringLiteral("baloo"), {Plasma, QStringLiteral("search-and-indexing")}}}},
            {QStringLiteral("applications-other"),
             {Plasma, QStringLiteral("editors-documents-and-media")},
             {{QStringLiteral("terminal"), terminals}, {QStringLiteral("packages"), {Plasma, QStringLiteral("archives-and-application-packages")}}}},
            {QStringLiteral("folder-cloud"),
             {Plasma, QStringLiteral("accounts-remote-access-and-synchronization")},
             {{QStringLiteral("nextcloud"), {Nextcloud, QStringLiteral("nextcloud-settings-m30")}}}},
            {QStringLiteral("security-high"), {Plasma, QStringLiteral("access-control-and-automation")}, {}},
        };
    }();
    return pages;
}
}

namespace HelpTopics
{
Topic forContext(Context context)
{
    switch (context) {
    case Context::MainWindow:
        return {Readme, QStringLiteral("features")};
    case Context::YaziMode:
        return {Yazi, QString()};
    case Context::TagPanel:
        return {Tagging, QStringLiteral("tagging-files")};
    case Context::KeyboardMap:
        return {Keyboard, QStringLiteral("keyboard-map")};
    case Context::KeymapImport:
        return {Keyboard, QStringLiteral("import-and-export")};
    case Context::NextcloudAccounts:
        return {Nextcloud, QStringLiteral("nextcloud-integration-m29")};
    }
    return {Readme, QString()};
}

Topic forSettingsPage(const QString &pageId, const QString &tabKey)
{
    for (const SettingsPage &page : settingsPages()) {
        if (page.id == pageId) {
            return page.tabs.value(tabKey, page.page);
        }
    }
    return {Readme, QStringLiteral("customize-the-interface")};
}

QStringList settingsPageIds()
{
    QStringList ids;
    for (const SettingsPage &page : settingsPages()) {
        ids.append(page.id);
    }
    return ids;
}

QStringList settingsTabKeys(const QString &pageId)
{
    QStringList keys;
    for (const SettingsPage &page : settingsPages()) {
        if (page.id == pageId) {
            for (const QString &key : page.tabs.keys()) {
                keys.append(key);
            }
        }
    }
    return keys;
}

QStringList installedDocuments()
{
    return {Readme, Keyboard, Tagging, Yazi, Plasma, Nextcloud, Caveats};
}

QString slug(const QString &heading)
{
    QString result;
    for (const QChar c : heading.trimmed().toLower()) {
        if (c.isLetterOrNumber() || c == QLatin1Char('-') || c == QLatin1Char('_')) {
            result.append(c);
        } else if (c == QLatin1Char(' ')) {
            result.append(QLatin1Char('-'));
        }
    }
    return result;
}

QStringList slugs(const QStringList &headings)
{
    QStringList result;
    QHash<QString, int> seen;
    for (const QString &heading : headings) {
        const QString base = slug(heading);
        const int count = seen.value(base);
        seen.insert(base, count + 1);
        result.append(count == 0 ? base : base + QLatin1Char('-') + QString::number(count));
    }
    return result;
}

QString localPath(const QString &document)
{
    if (document.isEmpty()) {
        return {};
    }
    return QStandardPaths::locate(QStandardPaths::GenericDataLocation, HelpFolder + document);
}

QUrl onlineUrl(const Topic &topic)
{
    QUrl url(OnlineRoot + topic.document);
    if (!topic.section.isEmpty()) {
        url.setFragment(topic.section);
    }
    return url;
}

Topic resolveLink(const QString &fromDocument, const QString &link)
{
    const QUrl url(link);
    if (!url.scheme().isEmpty() || link.startsWith(QLatin1String("//"))) {
        return {};
    }
    const QString path = url.path();
    const QString section = url.fragment();
    if (path.isEmpty()) {
        return {fromDocument, section};
    }
    QString combined = path;
    if (!path.startsWith(QLatin1Char('/'))) {
        const int slash = fromDocument.lastIndexOf(QLatin1Char('/'));
        combined = (slash < 0 ? QString() : fromDocument.left(slash + 1)) + path;
    }
    // A leading slash is relative to the source tree, as on GitHub.
    while (combined.startsWith(QLatin1Char('/'))) {
        combined.remove(0, 1);
    }
    const QString clean = QDir::cleanPath(combined);
    if (clean.isEmpty() || clean == QLatin1String(".") || clean.startsWith(QLatin1String(".."))) {
        return {};
    }
    return {clean, section};
}

QString prepareMarkdown(const QString &markdown)
{
    struct Rule {
        QRegularExpression pattern;
        QString replacement;
    };
    static const QList<Rule> rules = {
        // An image inside a link keeps the link, with the image's text.
        {QRegularExpression(QStringLiteral(R"re(!\[([^\]]*)\](\([^)]*\)|\[[^\]]*\]))re")), QStringLiteral("\\1")},
        {QRegularExpression(QStringLiteral(R"re(<img\b[^>]*\balt="([^"]*)"[^>]*>)re"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("\\1")},
        {QRegularExpression(QStringLiteral(R"re(<img\b[^>]*>)re"), QRegularExpression::CaseInsensitiveOption), QString()},
        {QRegularExpression(QStringLiteral(R"re(</?picture\b[^>]*>|<source\b[^>]*>)re"), QRegularExpression::CaseInsensitiveOption), QString()},
        // Qt loses the formats of the headings after an HTML block, so the
        // blocks the documents use become Markdown.
        {QRegularExpression(QStringLiteral(R"re(<a\s+href="([^"]*)"[^>]*>(.*?)</a>)re"), QRegularExpression::CaseInsensitiveOption),
         QStringLiteral("[\\2](\\1)")},
        {QRegularExpression(QStringLiteral(R"re(<(strong|summary)>(.*?)</\1>)re"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("**\\2**")},
        {QRegularExpression(QStringLiteral(R"re(<br\s*/?>)re"), QRegularExpression::CaseInsensitiveOption), QString()},
        {QRegularExpression(QStringLiteral(R"re(^[ \t]*</?(p|details)\b[^>]*>[ \t]*$)re"),
                            QRegularExpression::CaseInsensitiveOption | QRegularExpression::MultilineOption),
         QString()},
    };
    QString result = markdown;
    for (const Rule &rule : rules) {
        result.replace(rule.pattern, rule.replacement);
    }
    for (const QLatin1String label :
         {QLatin1String("Note"), QLatin1String("Tip"), QLatin1String("Important"), QLatin1String("Warning"), QLatin1String("Caution")}) {
        const QRegularExpression alert(QStringLiteral(R"re(^(\s*>\s*)\[!%1\]\s*$)re").arg(QString(label).toUpper()), QRegularExpression::MultilineOption);
        result.replace(alert, QStringLiteral("\\1**%1**").arg(label));
    }
    return result;
}
}
