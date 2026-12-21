// SPDX-License-Identifier: GPL-3.0-or-later

#include "session.h"
#include "urlprivacy.h"
#include "yazimode.h"

#include <KConfigGroup>

namespace
{
constexpr auto LeftGroup = "LeftPane";
constexpr auto RightGroup = "RightPane";
constexpr auto TabsKey = "Tabs";
constexpr auto CurrentTabKey = "CurrentTab";
constexpr auto ActivePaneKey = "ActivePane";
constexpr auto DualKey = "Dual";
constexpr auto StackedKey = "Stacked";
constexpr auto PinnedCountKey = "PinnedCount";
constexpr auto LockedTabsKey = "LockedTabs";
constexpr auto NamesKey = "Names";
constexpr auto FilterTextKey = "FilterText";
constexpr auto FilterScopeKey = "FilterScope";
constexpr auto LocationPresentationKey = "LocationPresentation";
constexpr auto ViewModeKey = "ViewMode";

QStringList toStrings(const QList<QUrl> &urls)
{
    QStringList result;
    result.reserve(urls.size());
    for (const QUrl &url : urls) {
        result.append(UrlPrivacy::withoutCredentials(url).toString(QUrl::FullyEncoded));
    }
    return result;
}

QList<QUrl> loadTabUrls(KConfigGroup group)
{
    const QStringList strings = group.readEntry(TabsKey, QStringList());
    QStringList cleaned = strings;
    QList<QUrl> result;
    result.reserve(strings.size());
    bool changed = false;
    for (qsizetype i = 0; i < strings.size(); ++i) {
        const QUrl original(strings.at(i), QUrl::StrictMode);
        const QUrl sanitized = UrlPrivacy::withoutCredentials(original);
        result.append(sanitized);
        if (sanitized != original) {
            cleaned[i] = sanitized.toString(QUrl::FullyEncoded);
            changed = true;
        }
    }
    if (changed) {
        if (!group.isEntryImmutable(TabsKey)) {
            group.writeEntry(TabsKey, cleaned);
            if (group.syncNow()) {
                return result;
            }
        }
        qWarning("Could not remove credentials from saved session URLs.");
    }
    return result;
}

void savePane(const PaneSession &pane, KConfigGroup group)
{
    group.writeEntry(TabsKey, toStrings(pane.tabs));
    group.writeEntry(CurrentTabKey, pane.currentTab);
    group.writeEntry(PinnedCountKey, pane.pinnedCount);
    group.writeEntry(LockedTabsKey, pane.lockedTabs);
    group.writeEntry(NamesKey, pane.names);
    group.writeEntry(FilterTextKey, pane.filterText);
    group.writeEntry(FilterScopeKey, pane.filterScope);
    group.writeEntry(LocationPresentationKey, pane.locationPresentation);
    group.writeEntry(ViewModeKey, pane.viewMode);
    YaziMode::writeSession(group, pane.yaziMode);
    YaziMode::writeSessionPreview(group, pane.yaziPreview);
    YaziMode::writeSessionPreviewContent(group, pane.yaziPreviewContent);
    YaziMode::writeSessionParentColumn(group, pane.yaziParentColumn);
    YaziMode::writeSessionRatios(group, pane.yaziColumnRatios);
}

PaneSession loadPane(KConfigGroup group, int defaultViewMode)
{
    PaneSession pane;
    pane.tabs = loadTabUrls(group);
    pane.currentTab = group.readEntry(CurrentTabKey, 0);
    pane.pinnedCount = group.readEntry(PinnedCountKey, 0);
    pane.lockedTabs = group.readEntry(LockedTabsKey, QList<int>());
    pane.names = group.readEntry(NamesKey, QStringList());
    pane.filterText = group.readEntry(FilterTextKey, QString());
    pane.filterScope = group.readEntry(FilterScopeKey, -1);
    pane.locationPresentation = group.readEntry(LocationPresentationKey, -1);
    pane.viewMode = group.readEntry(ViewModeKey, defaultViewMode);
    pane.yaziMode = YaziMode::readSession(group);
    pane.yaziPreview = YaziMode::readSessionPreview(group);
    pane.yaziPreviewContent = YaziMode::readSessionPreviewContent(group);
    pane.yaziParentColumn = YaziMode::readSessionParentColumn(group);
    pane.yaziColumnRatios = YaziMode::readSessionRatios(group);
    return pane;
}

PaneSession sanitizePane(const PaneSession &pane, const QUrl &fallback)
{
    PaneSession result;
    // Dropping invalid tabs shifts the ones after them, so remap the current
    // tab. If it was dropped itself, the next kept tab becomes current.
    int currentTab = -1;
    for (int i = 0; i < pane.tabs.size(); ++i) {
        const QUrl &url = pane.tabs.at(i);
        if (i >= pane.currentTab && currentTab < 0) {
            currentTab = result.tabs.size();
        }
        if (!url.isValid() || url.isEmpty()) {
            continue;
        }
        if (i < pane.pinnedCount) {
            ++result.pinnedCount;
        }
        if (pane.lockedTabs.contains(i)) {
            result.lockedTabs.append(result.tabs.size());
        }
        result.names.append(pane.names.value(i));
        result.tabs.append(url);
    }
    if (result.tabs.isEmpty()) {
        result.tabs.append(fallback);
        result.names.append(QString());
    }
    result.currentTab = qBound(0, currentTab < 0 ? pane.currentTab : currentTab, result.tabs.size() - 1);
    result.filterText = pane.filterText;
    result.filterScope = qBound(-1, pane.filterScope, 2);
    result.locationPresentation = qBound(-1, pane.locationPresentation, 2);
    result.viewMode = qBound(0, pane.viewMode, PaneSession::MaximumViewMode);
    result.yaziMode = pane.yaziMode;
    result.yaziPreview = qBound(-1, pane.yaziPreview, 1);
    result.yaziPreviewContent = qBound(-1, pane.yaziPreviewContent, int(YaziMode::PreviewContent::Information));
    result.yaziParentColumn = qBound(-1, pane.yaziParentColumn, 1);
    if (const std::optional<YaziMode::Ratios> ratios = YaziMode::ratiosFromList(pane.yaziColumnRatios)) {
        result.yaziColumnRatios = YaziMode::ratiosToList(*ratios);
    }
    return result;
}
}

bool WindowSession::isEmpty() const
{
    return left.tabs.isEmpty() && right.tabs.isEmpty();
}

WindowSession WindowSession::sanitized(const QUrl &fallback) const
{
    WindowSession result;
    result.left = sanitizePane(left, fallback);
    result.right = sanitizePane(right, fallback);
    result.activePane = activePane == 1 ? 1 : 0;
    result.dual = dual;
    result.stacked = stacked;
    return result;
}

void Session::save(const WindowSession &session, KConfigGroup &group)
{
    savePane(session.left, group.group(QLatin1String(LeftGroup)));
    savePane(session.right, group.group(QLatin1String(RightGroup)));
    group.writeEntry(ActivePaneKey, session.activePane);
    group.writeEntry(DualKey, session.dual);
    group.writeEntry(StackedKey, session.stacked);
}

WindowSession Session::load(KConfigGroup group, int defaultViewMode)
{
    WindowSession session;
    session.left = loadPane(group.group(QLatin1String(LeftGroup)), defaultViewMode);
    session.right = loadPane(group.group(QLatin1String(RightGroup)), defaultViewMode);
    session.activePane = group.readEntry(ActivePaneKey, 0);
    session.dual = group.readEntry(DualKey, true);
    session.stacked = group.readEntry(StackedKey, true);
    return session;
}
