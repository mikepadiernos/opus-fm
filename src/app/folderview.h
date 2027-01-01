// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "foldermetadata.h"
#include "listingexport.h"
#include "namefilter.h"
#include "pathfilter.h"

#include <KFileItem>

#include <QElapsedTimer>
#include <QHash>
#include <QSet>
#include <QUrl>
#include <QWidget>

#include <optional>

class CardDelegate;
class KDirLister;
class KJob;
class MediaDirModel;
class KDirSortFilterProxyModel;
class KFilePreviewGenerator;
class KFileItemDelegate;
class DetailsView;
class FileListMinimap;
class NameFilterProxyModel;
class QHeaderView;
class QLabel;
class QAbstractItemView;
class QListView;
class QMenu;
class QStackedWidget;
class QTimer;
namespace SearchQuery
{
class Query;
}
namespace TagSearch
{
struct Options;
}
namespace KIO
{
class DirectorySizeJob;
}

/**
 * One folder listing: details, icon, compact and card views sharing a
 * KDirModel. Drops are delegated to KIO::DropJob; drags come from the
 * model. The view never navigates on its own; it asks via signals.
 */
class FolderView : public QWidget
{
    Q_OBJECT

public:
    enum class ViewMode {
        Details,
        Icons,
        Compact,
        Cards,
    };
    Q_ENUM(ViewMode)

    explicit FolderView(QWidget *parent = nullptr);
    ~FolderView() override;

    QUrl url() const;
    bool isLoading() const;
    void setUrl(const QUrl &url);
    void reload();
    /// Whether the shown folder is a locked password-gated folder or inside one, so it is not listed.
    bool isGateLocked() const;
    /// Lists or hides the folder and its items again after password-gated folders change.
    void updateGates();

    ViewMode viewMode() const;
    void setViewMode(ViewMode mode);
    void adjustIconSize(int steps);
    bool selectionMarkersVisible() const;
    void setSelectionMarkersVisible(bool visible);
    bool selectionMode() const;
    void setSelectionMode(bool enabled);
    void setInformationHoverEnabled(bool enabled);
    /**
     * Starts renaming the only selected item in place, in views that
     * support it.
     * @returns false when the caller should use the Rename dialog instead
     */
    bool renameInline();

    bool showHiddenFiles() const;
    void setShowHiddenFiles(bool show);

    bool previewsEnabled() const;
    void setPreviewsEnabled(bool enabled);
    void setRemotePreviewsEnabled(bool enabled);
    bool previewsShown() const;
    /// Whether the folder is remote for previews and automatic folder sizes: a
    /// non-local URL, or a local folder on a mount that MountTable::isRemote().
    bool isRemoteFolder() const;
    void setPreviewPlugins(const QStringList &plugins);
    QStringList previewPlugins() const;
    void setIconSizes(int details, int icons);
    void setItemSpacing(int detailsSpace, int iconsSpace);
    /// Sets the font of every view mode and its headers; a default QFont follows the window's font.
    void setListFont(const QFont &font);
    void setDragFromAnywhere(bool enabled);
    /// Enables opening an item from any part of its Details row when @p enabled.
    void setOpenFromAnywhere(bool enabled);
    void setColumnVisible(int column, bool visible);
    bool isColumnVisible(int column) const;
    void setRatingColumn(bool enabled);
    void setSorting(int column, Qt::SortOrder order);
    int sortColumn() const;
    Qt::SortOrder sortOrder() const;
    void setSortFoldersFirst(bool foldersFirst);
    bool sortFoldersFirst() const;
    /**
     * Lists shown hidden items, dot files and folders flagged hidden, after
     * visible ones, with folders first within each part, and remembers it in
     * the folder format like the sort key (#739).
     */
    void setSortHiddenLast(bool hiddenLast);
    bool sortHiddenLast() const;
    /// Applies the HiddenLast setting unless the folder format sets it.
    void reloadSortHiddenLast();
    void setShowToolTips(bool show);
    bool showToolTips() const;

    /// The folder being listed, or a null item while loading.
    KFileItem rootItem() const;
    KFileItemList items() const;
    KFileItemList itemsInViewOrder() const;
    /// Captures the filtered listing using the given columns, or visible columns when empty.
    ListingExport::Table listingForExport(const QList<int> &columns = {}) const;
    KFileItemList selectedItems() const;
    /// Selected items, or the listed folder itself when nothing is selected.
    KFileItemList selectedItemsOrRoot() const;
    KFileItem currentItem() const;
    int itemCount() const;
    /// The items the view would show without its name filter; itemCount() while it has none.
    int unfilteredItemCount() const;
    /// The items KIO listed for the shown folder, before the view's own filters.
    int listedItemCount() const;

    void selectAll();
    int applySelectionPattern(const QString &pattern, bool select);
    int applySelectionPathFilter(const PathFilter &filter, bool select, QString *error);
    /**
     * Selects or deselects the listed local items that match @p query, using
     * @p tagLibraries and @p tagOptions for tag criteria, and the embedded metadata
     * properties @p metadataKeys for metadata criteria. Content criteria aren't supported.
     * @returns the number of matching items, or -1 with @p error set
     */
    int applySelectionQuery(const SearchQuery::Query &query,
                            const QStringList &tagLibraries,
                            const TagSearch::Options &tagOptions,
                            const QStringList &metadataKeys,
                            bool select,
                            QString *error);
    void clearSelection();
    /// Selects the items, including those in expanded folders, that aren't selected and deselects the others.
    void invertSelection();
    void selectUrls(const QList<QUrl> &urls);
    /**
     * Selects the next remaining item once @p urls leave the listing because of
     * @p job, or the previous one when none follows, so keyboard work can
     * continue (#738). Items removed by anything else leave the selection alone,
     * and so does a job that fails before any of them leave, a selection changed
     * meanwhile or listing another folder.
     */
    void followRemoval(const QList<QUrl> &urls, KJob *job);
    bool expandForHistorySelection(const QList<QUrl> &urls);
    void cancelHistoryExpansion();

    QAbstractItemView *currentView() const;
    /// Names the item views for assistive technology, for example with the pane they belong to.
    void setAccessibleContext(const QString &name, const QString &description);
    /// Why the view shows no items, such as loading, an error or a filter; empty while items are shown.
    QString listingStateText() const;

    NameFilter nameFilter() const;
    /**
     * Hides items the filter does not match. The filter stays set when the
     * view lists another folder.
     * @param filter the filter to apply; an empty filter shows everything
     */
    void setNameFilter(const NameFilter &filter);

    /**
     * Activates, as a double-click would, the first item the name filter
     * matched, or the first visible item when no item in the filter's
     * scope is shown.
     */
    void activateFirstItem();
    /// Activates the current item, as Return or a double-click would.
    void activateCurrentItem();

    bool isFlat() const;
    /**
     * Lists every file below the folder in one list, without folders, or
     * goes back to the folder's own items. url() stays the folder either way.
     * In a flat list the Type column shows each item's relative path, and
     * nothing can be dropped.
     * @param flat true for the flat list
     */
    void setFlat(bool flat);
    void setFileListMinimapVisible(bool visible);
    /// Reloads the current folder's labels, colours, ratings, notes and pins.
    void reloadMetadata();
    bool hasFolderFormat() const;
    QString formatRuleDescription() const;
    QString formatRuleSource() const;
    bool hasLocalFolderFormat() const;
    void clearLocalFolderFormat();
    bool formatLocked() const;
    void setFormatLocked(bool locked);
    bool formatIncludesDescendants() const;
    void setFormatIncludesDescendants(bool include);
    bool automaticFolderSizes() const;
    void setAutomaticFolderSizes(bool enabled);
    void clearFolderSizePolicy();
    void calculateFolderSizes();
    void refreshFolderSizePolicy();
    void reloadListingSettings();
    QString groupBy() const;
    void setGroupBy(const QString &group);
    void reloadSettings();

Q_SIGNALS:
    void urlChanged(const QUrl &url);
    void redirected(const QUrl &url);
    void loadingChanged(bool loading);
    void listingReady();
    void historyExpansionFinished();
    /// Emitted only when the folder itself cannot be listed.
    void listingFailed(const QString &message);
    /// Emitted when a secondary task fails without affecting the listing, such as
    /// reading folder metadata, saving a folder format or calculating a folder size.
    void operationFailed(const QString &message);
    /// Emitted when a drop is refused, with an explanation for the status bar.
    void dropRefused(const QString &message);
    void previewsEnabledChanged(bool enabled);
    void hiddenFilesChanged(bool enabled);
    void sortingChanged();
    void itemActivated(const KFileItem &item);
    /// The open gesture was used on @p item with Alt held.
    void propertiesRequested(const KFileItem &item);
    /// The selection or the focused item changed.
    void selectionChanged();
    /// The selected items changed, or the focused item moved while nothing is selected.
    void selectedItemsChanged();
    void itemHovered(const KFileItem &item);
    void itemHoverCleared();
    void itemCountChanged();
    void itemsOrderChanged();
    void contextMenuRequested(const QPoint &globalPos, const KFileItemList &items);
    void goUpRequested();
    /// A view received focus or a click; the pane should become active.
    void activated();
    /// Text was typed in a view with no shortcut modifier; it should filter.
    void typeAheadRequested(const QString &text);
    void selectionModeChanged(bool enabled);
    void viewModeChanged();
    void copySelectionRequested();
    void cutSelectionRequested();
    void trashSelectionRequested();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setupView(QAbstractItemView *view);
    void invalidateSelectedItems();
    /// Lists m_folder, or everything below it in flat mode.
    void openListing();
    /// Lists the folder again if KIO reported it deleted but it still exists.
    void relistIfFolderStillExists(const KFileItemList &deletedItems);
    /// Whether the model shows an item of the listed folder more than once.
    bool hasDuplicateItems() const;
    /**
     * Lists the folder again, keeping the selection, if it shows an item more
     * than once. KIO sends a view that joins another view's listing some items
     * twice (#1236); listing again once that listing has finished takes them
     * from KIO's cache once. Relists at most once per listing.
     * @return whether the folder will be listed again
     */
    bool relistIfItemsDuplicated();
    /// The current and selected items of a folder, kept while it is listed again.
    struct KeptSelection {
        QUrl folder;
        QUrl current;
        QList<QUrl> selected;
    };
    /**
     * Lists the folder again, then restores its current and selected items,
     * kept before KIO removed them or now, once it is listed, unless something
     * else was chosen meanwhile.
     */
    void relistKeepingSelection();
    /// The current and selected items, to keep while the folder is listed again.
    KeptSelection currentSelection() const;
    /// Whether @p items include the shown folder itself.
    bool isShownFolder(const KFileItemList &items) const;
    /// Restores the items relistKeepingSelection() kept, if still in the same folder.
    void restoreKeptSelection();
    void onActivated(const QModelIndex &index);
    /// A view's own activation: Alt asks for Properties instead of opening.
    void onViewActivated(const QModelIndex &index);
    void onContextMenu(const QPoint &pos);
    void showColumnMenu(const QPoint &pos);
    /// Persists the current column layout for the displayed folder.
    void saveColumnLayout();
    /// Restores the saved column layout for the displayed folder, if present.
    void restoreColumnLayout();
    /// Applies media-type defaults after the current root listing completes.
    void applyMediaFolderDefaults();
    /// Reapplies changed media defaults to the current folder when available.
    void refreshMediaFolderDefaults();
    /// Schedules persistence after an interactive column change.
    void scheduleColumnLayoutSave();
    /// Applies a validated header state without changing the current sort.
    bool applyColumnLayout(const QByteArray &state, bool rating);
    /// Adds saved-layout actions to @p menu.
    void addColumnPresetMenu(QMenu *menu);
    bool ratingColumn() const;
    /// Groups the list and keeps the details view's row-height mode in step.
    void applyGroupBy(const QString &group);
    void loadFolderFormat();
    void saveFolderFormat();
    FolderMetadata::Format currentFormat() const;
    void updatePreviews();
    void updateRemoteFolder();
    void applyPreviewPlugins();
    bool handleDrop(QAbstractItemView *view, QEvent *event);
    void finishHistoryExpansionWhenIdle();
    void queueFolderSizes(const KFileItemList &items);
    void startFolderSizeJobs();
    void cancelFolderSizeJobs();
    void scheduleFolderSizeRefresh();
    void updateFolderSizeRefreshTimer();
    void applyDetailsPreferences();
    void applyCompactPreferences();
    void applyCardPreferences();
    void updateCardLayout();
    KFileItem itemAt(QAbstractItemView *view, const QPoint &viewportPos) const;
    /// Updates the selection for items removed by a job passed to followRemoval().
    void applyRemovalSelection();
    /// Returns whether selection markers are enabled for the given listing view.
    bool selectionMarkersVisibleFor(const QAbstractItemView *view) const;
    /// Shows why the view is empty over each view's items, and in its accessible description.
    void updateListingState();

    KDirLister *m_lister = nullptr;
    MediaDirModel *m_model = nullptr;
    NameFilterProxyModel *m_proxy = nullptr;
    /// The folder shown, which in flat mode is not what the lister lists.
    QUrl m_folder;
    bool m_flat = false;
    bool m_loading = false;
    /// The folder is reported complete, but its items haven't reached the model yet.
    bool m_readyAwaitsItems = false;
    /// The folder was already listed again because it showed an item twice.
    bool m_duplicatesRelisted = false;
    /// That listing starts on the next turn of the event loop, so the view keeps loading until then.
    bool m_relistPending = false;
    /// A check for duplicated items is queued.
    bool m_duplicateCheckQueued = false;
    /// Since the listing was ready, while items KIO queued earlier can still arrive twice.
    QElapsedTimer m_readySince;
    /// Why the shown folder could not be listed; cleared when it is listed again.
    QString m_listingError;
    /// Delays the loading message so quick listings don't flash it.
    QTimer *m_loadingMessageDelay = nullptr;
    QString m_listingStateText;
    QString m_accessibleDescription;
    QHash<QWidget *, QLabel *> m_stateLabels;
    /// The listing has started but has not yet delivered the folder's items.
    bool m_rootItemsPending = false;
    bool m_informationHoverEnabled = false;
    bool m_historyExpanding = false;
    quint64 m_historyExpansionGeneration = 0;
    QSet<QUrl> m_historyListingJobs;
    bool m_applyingFolderFormat = false;
    bool m_mediaDefaultsPending = false;
    bool m_mediaDefaultsApplied = false;
    QStringList m_appliedMediaColumns;
    QTimer *m_columnLayoutSaveTimer = nullptr;
    bool m_formatLocked = false;
    bool m_lockedAutomaticFolderSizes = false;
    QString m_formatRuleSource;
    bool m_ruleCalculatesFolderSizes = false;
    bool m_ruleHasFolderSizePolicy = false;
    KFileItemList m_sizeQueue;
    QSet<QUrl> m_sizePending;
    QSet<KIO::DirectorySizeJob *> m_sizeJobs;
    quint64 m_sizeJobGeneration = 0;
    bool m_sizeRefreshScheduled = false;
    QTimer *m_sizeRefreshTimer = nullptr;
    QStackedWidget *m_stack = nullptr;
    FileListMinimap *m_minimap = nullptr;
    DetailsView *m_details = nullptr;
    QListView *m_icons = nullptr;
    QListView *m_compact = nullptr;
    QListView *m_cards = nullptr;
    CardDelegate *m_cardDelegate = nullptr;
    QWidget *m_selectionBar = nullptr;
    mutable KFileItemList m_selectedItemsCache;
    mutable bool m_selectedItemsCached = false;
    bool m_selectionMarkers = false;
    bool m_selectionMode = false;
    bool m_defaultSelectionMarkers = false;
    bool m_defaultSelectionMode = false;
    bool m_markerPress = false;
    /// Generates previews for the shown view only; see updatePreviews().
    KFilePreviewGenerator *m_previews = nullptr;
    /// The preview plugins set by the settings, before folder thumbnails are removed near locked folders.
    std::optional<QStringList> m_previewPlugins;
    bool m_gateBlocked = false;
    /// The folder whose check, started by relistIfFolderStillExists(), is running.
    QUrl m_checkingDeletedFolder;
    /// The current and selected items to restore after relistKeepingSelection().
    std::optional<KeptSelection> m_keptSelection;
    /// Whether hidden items sort last by the folder format or a choice for this listing; unset follows the setting.
    std::optional<bool> m_formatHiddenLast;
    /// Items a job passed to followRemoval() is removing, and what to select instead.
    struct PendingRemoval {
        QSet<QUrl> urls;
        QSet<QUrl> remaining;
        QList<QUrl> successors;
        QUrl selected;
        bool removedAny = false;
    };
    std::optional<PendingRemoval> m_pendingRemoval;
    quint64 m_pendingRemovalGeneration = 0;
    QTimer *m_pendingRemovalExpiry = nullptr;
    KFileItemDelegate *m_iconDelegate = nullptr;
    ViewMode m_viewMode = ViewMode::Details;
    int m_detailsIconSize = 0;
    int m_iconsIconSize = 0;
    bool m_previewsEnabled = true;
    bool m_remotePreviewsEnabled = false;
    /// The folder's isRemoteFolder(), found when the folder changes.
    bool m_remoteFolder = false;
};
