// SPDX-License-Identifier: GPL-3.0-or-later

// MainWindow: Nextcloud accounts, permissions, metadata, previews, Photos, shares and tags.

#include "mainwindow.h"

#include "folderview.h"
#include "informationpanel.h"
#include "layoutregions.h"
#include "mainwindowinternal.h"
#include "nextcloudaccountsdialog.h"
#include "nextcloudassetsdialog.h"
#include "nextclouddesktop.h"
#include "nextcloudmenu.h"
#include "nextcloudphotosdialog.h"
#include "nextcloudsharesdialog.h"
#include "nextcloudtagsdialog.h"
#include "pane.h"
#include "settings.h"
#include "symbolicicon.h"

#include <KActionCollection>
#include <KIO/ApplicationLauncherJob>
#include <KIO/JobUiDelegateFactory>
#include <KJobUiDelegate>
#include <KLocalizedString>
#include <KService>
#include <KSharedConfig>
#include <KStandardAction>

#include <QDockWidget>
#include <QHash>
#include <QMenu>
#include <QSet>

using MainWindowInternal::stdName;

QList<NextcloudAccounts::Account> MainWindow::nextcloudAccounts(QString *error) const
{
    QString loadError;
    const QList<NextcloudAccounts::Account> saved = NextcloudAccounts::load(KSharedConfig::openConfig()->group(NextcloudAccounts::groupName()), &loadError);
    QString onlineError;
    // Online Accounts are read only after opting in.
    const QList<NextcloudAccounts::Account> online = Settings::onlineAccountsEnabled()
        ? NextcloudAccounts::fromOnlineAccounts(OnlineAccounts::shownAccounts(OnlineAccounts::readAccounts(&onlineError), Settings::onlineAccountsHidden()))
        : QList<NextcloudAccounts::Account>();
    if (error) {
        *error = !loadError.isEmpty() ? loadError : onlineError;
    }
    return NextcloudAccounts::merged(saved, online);
}

void MainWindow::populateNextcloud()
{
    QString error;
    m_nextcloudAccounts = nextcloudAccounts(&error);
    m_nextcloudAccountsLoaded = true;
    NextcloudMenu::AccountHandlers more;
    if (Settings::nextcloudPhotosShowAlbums() || Settings::nextcloudPhotosShowSharedAlbums() || Settings::nextcloudPhotosShowPlaces()) {
        more.photos = [this](const NextcloudAccounts::Account &account) {
            showNextcloudPhotos(account);
        };
    }
    if (Settings::nextcloudShares()) {
        more.shares = [this](const NextcloudAccounts::Account &account) {
            showNextcloudShares(account);
        };
    }
    NextcloudMenu::populate(
        m_nextcloudMenu,
        m_nextcloudAccounts,
        error,
        RemoteProfiles::unavailableReason(RemoteProfiles::Protocol::WebDavs),
        isDualLayout() && !inactivePane()->isHidden(),
        actionCollection()->action(QStringLiteral("manage_nextcloud_accounts")),
        this,
        [this](const NextcloudAccounts::Account &account, bool otherPane) {
            openNextcloudAccount(account, otherPane);
        },
        [this](const NextcloudAccounts::Account &account) {
            showNextcloudAssets(account);
        },
        more);
    populateNextcloudDesktop(true);
}

void MainWindow::setNextcloudDesktopLocations(const QString &configuration, const QString &socket)
{
    m_nextcloudDesktopConfiguration = configuration;
    m_nextcloudDesktopSocket = socket;
    delete m_nextcloudDesktopQuery;
    m_nextcloudDesktopQuery = nullptr;
    m_nextcloudDesktopStatuses.clear();
    m_nextcloudDesktopChecked = false;
    m_nextcloudDesktopRunning = false;
}

void MainWindow::populateNextcloudDesktop(bool refresh)
{
    NextcloudMenu::DesktopClient client;
    client.configuration = NextcloudDesktop::readConfiguration(m_nextcloudDesktopConfiguration.isEmpty() ? NextcloudDesktop::defaultConfigurationPath()
                                                                                                         : m_nextcloudDesktopConfiguration);
    client.installed = NextcloudMenu::desktopClientService();
    // Without the client, or when it is turned off in Preferences, the submenu stays out of the way.
    if ((!client.configuration.exists && !client.installed) || !Settings::nextcloudDesktopClientMenu()) {
        if (m_nextcloudDesktopMenu) {
            m_nextcloudMenu->removeAction(m_nextcloudDesktopMenu->menuAction());
        }
        return;
    }
    if (!m_nextcloudDesktopMenu) {
        m_nextcloudDesktopMenu = new QMenu(i18nc("@title:menu", "Desktop Client"), m_nextcloudMenu);
        m_nextcloudDesktopMenu->setObjectName(QStringLiteral("nextcloudDesktopClient"));
        m_nextcloudDesktopMenu->setIcon(SymbolicIcon::fromTheme(QStringLiteral("folder-sync")));
        m_nextcloudDesktopMenu->menuAction()->setToolTip(
            i18nc("@info:tooltip", "Open the folders the Nextcloud desktop client synchronizes and see their status"));
    }
    client.statusEnabled = Settings::nextcloudDesktopStatus();
    if (refresh && client.statusEnabled) {
        if (!m_nextcloudDesktopQuery) {
            m_nextcloudDesktopQuery =
                new NextcloudDesktop::StatusQuery(m_nextcloudDesktopSocket.isEmpty() ? NextcloudDesktop::defaultSocketPath() : m_nextcloudDesktopSocket, this);
            connect(m_nextcloudDesktopQuery, &NextcloudDesktop::StatusQuery::finished, this, [this](bool running, const QHash<QString, QString> &statuses) {
                m_nextcloudDesktopChecked = true;
                m_nextcloudDesktopRunning = running;
                m_nextcloudDesktopStatuses = statuses;
                populateNextcloudDesktop(false);
            });
        }
        if (!m_nextcloudDesktopQuery->isRunning()) {
            QStringList paths;
            for (const NextcloudDesktop::Folder &folder : std::as_const(client.configuration.folders)) {
                paths.append(folder.localPath);
            }
            m_nextcloudDesktopQuery->start(paths);
        }
    }
    client.statusChecked = m_nextcloudDesktopChecked;
    client.running = m_nextcloudDesktopRunning;
    client.statuses = m_nextcloudDesktopStatuses;
    if (!m_nextcloudAccountsLoaded) {
        m_nextcloudAccounts = nextcloudAccounts();
        m_nextcloudAccountsLoaded = true;
    }
    NextcloudMenu::populateDesktopClient(m_nextcloudDesktopMenu,
                                         client,
                                         m_nextcloudAccounts,
                                         isDualLayout() && !inactivePane()->isHidden(),
                                         this,
                                         NextcloudMenu::DesktopHandlers{[this](const QString &path, bool otherPane) {
                                                                            const QUrl url = QUrl::fromLocalFile(path);
                                                                            if (otherPane && isDualLayout() && !inactivePane()->isHidden()) {
                                                                                inactivePane()->setUrl(url);
                                                                                return;
                                                                            }
                                                                            activePane()->setUrl(url);
                                                                        },
                                                                        [this](const QUrl &url) {
                                                                            const QString unavailable =
                                                                                RemoteProfiles::unavailableReason(RemoteProfiles::Protocol::WebDavs);
                                                                            if (!unavailable.isEmpty()) {
                                                                                showStatusMessage(unavailable);
                                                                                return;
                                                                            }
                                                                            activePane()->setUrl(url);
                                                                        },
                                                                        [this] {
                                                                            openNextcloudDesktopClient();
                                                                        }});
    QAction *submenu = m_nextcloudDesktopMenu->menuAction();
    if (!m_nextcloudMenu->actions().contains(submenu)) {
        QAction *manage = actionCollection()->action(QStringLiteral("manage_nextcloud_accounts"));
        m_nextcloudMenu->insertAction(m_nextcloudMenu->actions().contains(manage) ? manage : nullptr, submenu);
    }
}

void MainWindow::openNextcloudDesktopClient()
{
    const KService::Ptr service = NextcloudMenu::desktopClientService();
    if (!service) {
        showStatusMessage(i18nc("@info:status", "The Nextcloud desktop client isn't installed."));
        return;
    }
    // The client runs once per user: starting it again shows the running client.
    auto *job = new KIO::ApplicationLauncherJob(service, this);
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, this));
    job->start();
}

void MainWindow::showNextcloudAccounts()
{
    if (!m_nextcloudStore) {
        m_nextcloudStore = std::make_unique<Nextcloud::PasswordServerStore>(winId());
    }
    auto *dialog = new NextcloudAccountsDialog(KSharedConfig::openConfig()->group(NextcloudAccounts::groupName()), m_nextcloudStore.get(), this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    if (Settings::onlineAccountsEnabled()) {
        QString error;
        const QList<OnlineAccounts::Account> accounts = OnlineAccounts::readAccounts(&error);
        dialog->setOnlineAccounts(NextcloudAccounts::fromOnlineAccounts(OnlineAccounts::shownAccounts(accounts, Settings::onlineAccountsHidden())), error);
    }
    dialog->setOtherPaneAvailable(isDualLayout() && !inactivePane()->isHidden());
    connect(dialog, &NextcloudAccountsDialog::openRequested, this, &MainWindow::openNextcloudAccount);
    connect(dialog, &NextcloudAccountsDialog::accountsChanged, this, [this] {
        m_nextcloudAccounts = nextcloudAccounts();
        m_nextcloudAccountsLoaded = true;
    });
    dialog->show();
}

void MainWindow::openNextcloudAccount(const NextcloudAccounts::Account &account, bool otherPane)
{
    const QString unavailable = RemoteProfiles::unavailableReason(RemoteProfiles::Protocol::WebDavs);
    if (!unavailable.isEmpty()) {
        showStatusMessage(unavailable);
        return;
    }
    const QUrl url = NextcloudAccounts::filesUrl(account);
    if (!m_nextcloudAccounts.contains(account)) {
        m_nextcloudAccounts = nextcloudAccounts();
        m_nextcloudAccountsLoaded = true;
    }
    if (otherPane && isDualLayout() && !inactivePane()->isHidden()) {
        inactivePane()->setUrl(url);
        return;
    }
    activePane()->setUrl(url);
}

namespace
{
/// Identifies a folder in MainWindow::m_nextcloudPermissions.
QString nextcloudFolderKey(const QUrl &url)
{
    return url.adjusted(QUrl::RemoveUserInfo | QUrl::StripTrailingSlash).toString();
}

/// Whether @p url may be a folder of a Nextcloud account, checked before looking for its account.
bool mayBeNextcloudFolder(const QUrl &url)
{
    return (url.scheme() == QLatin1String("webdavs") || url.scheme() == QLatin1String("webdav"))
        && url.path().contains(QLatin1String("/remote.php/dav/files/"));
}
}

std::optional<Nextcloud::FolderPermissions> MainWindow::nextcloudPermissions(const QUrl &url) const
{
    const auto permissions = m_nextcloudPermissions.constFind(nextcloudFolderKey(url));
    if (permissions == m_nextcloudPermissions.cend()) {
        return std::nullopt;
    }
    return *permissions;
}

void MainWindow::fetchNextcloudPermissions(Pane *pane)
{
    const QUrl folder = pane->url();
    if (!Settings::nextcloudCheckPermissions() || !mayBeNextcloudFolder(folder) || pane->view()->isFlat()) {
        return;
    }
    const std::optional<NextcloudAccounts::Account> account = nextcloudAccountFor(folder);
    const QString key = nextcloudFolderKey(folder);
    if (!account || m_nextcloudPermissionsPending.contains(key)) {
        return;
    }
    m_nextcloudPermissionsPending.insert(key);
    nextcloudClient()->fetchPermissions(*account, folder);
}

std::optional<NextcloudAccounts::Account> MainWindow::nextcloudAccountFor(const QUrl &url)
{
    if (!mayBeNextcloudFolder(url)) {
        return std::nullopt;
    }
    std::optional<NextcloudAccounts::Account> account = NextcloudAccounts::accountForUrl(m_nextcloudAccounts, url);
    if (!account && !m_nextcloudAccountsLoaded) {
        m_nextcloudAccounts = nextcloudAccounts();
        m_nextcloudAccountsLoaded = true;
        account = NextcloudAccounts::accountForUrl(m_nextcloudAccounts, url);
    }
    return account;
}

NextcloudClient *MainWindow::nextcloudClient()
{
    if (!m_nextcloudClient) {
        if (!m_nextcloudStore) {
            m_nextcloudStore = std::make_unique<Nextcloud::PasswordServerStore>(winId());
        }
        m_nextcloudClient = new NextcloudClient(this);
        m_nextcloudClient->setCredentialStore(m_nextcloudStore.get());
        connect(m_nextcloudClient, &NextcloudClient::permissionsFetched, this, &MainWindow::nextcloudPermissionsFetched);
        connect(m_nextcloudClient, &NextcloudClient::metadataFetched, this, &MainWindow::nextcloudMetadataFetched);
        connect(m_nextcloudClient, &NextcloudClient::previewFetched, this, [this](const QUrl &url, const QImage &image) {
            // Without a server preview, the panel downloads the file within its usual limits.
            if (m_previewPanel) {
                m_previewPanel->showServerPreview(url, image);
            }
        });
        connect(m_nextcloudClient, &NextcloudClient::favoriteSet, this, [this](const QUrl &url, bool favorite, const QString &error) {
            if (!m_nextcloudFavoritesPending.remove(nextcloudFolderKey(url))) {
                return;
            }
            if (error.isEmpty()) {
                ++m_nextcloudFavoritesChanged;
                forgetNextcloudMetadata({url});
            } else {
                m_nextcloudFavoriteErrors.append(
                    i18nc("@info %1 is a file name, %2 why it failed", "%1: %2", url.adjusted(QUrl::StripTrailingSlash).fileName(), error));
            }
            if (!m_nextcloudFavoritesPending.isEmpty()) {
                return;
            }
            if (m_nextcloudFavoriteErrors.isEmpty()) {
                showStatusMessage(favorite ? i18ncp("@info:status",
                                                    "Added %1 item to your Nextcloud favourites",
                                                    "Added %1 items to your Nextcloud favourites",
                                                    m_nextcloudFavoritesChanged)
                                           : i18ncp("@info:status",
                                                    "Removed %1 item from your Nextcloud favourites",
                                                    "Removed %1 items from your Nextcloud favourites",
                                                    m_nextcloudFavoritesChanged));
            } else {
                showStatusMessage(i18nc("@info:status %1 is a list of problems",
                                        "Couldn't change Nextcloud favourites: %1",
                                        m_nextcloudFavoriteErrors.join(QStringLiteral("; "))));
            }
            m_nextcloudFavoriteErrors.clear();
            m_nextcloudFavoritesChanged = 0;
        });
    }
    return m_nextcloudClient;
}

std::optional<Nextcloud::FileMetadata> MainWindow::cachedNextcloudMetadata(const KFileItem &item) const
{
    // Favourites and tags change without changing the file, so metadata is read again after a while.
    const qint64 maximumAge = Settings::nextcloudMetadataMaxAge();
    const auto cached = m_nextcloudMetadata.constFind(nextcloudFolderKey(item.url()));
    if (cached == m_nextcloudMetadata.cend() || cached->itemModified != item.time(KFileItem::ModificationTime)
        || cached->read.secsTo(QDateTime::currentDateTimeUtc()) > maximumAge) {
        return std::nullopt;
    }
    return cached->metadata;
}

void MainWindow::fetchNextcloudMetadata(const KFileItem &item)
{
    const std::optional<NextcloudAccounts::Account> account = nextcloudAccountFor(item.url());
    const QString key = nextcloudFolderKey(item.url());
    if (!account || m_nextcloudMetadataPending.contains(key)) {
        return;
    }
    m_nextcloudMetadataPending.insert(key, item.time(KFileItem::ModificationTime));
    nextcloudClient()->fetchMetadata(*account, item.url());
}

void MainWindow::nextcloudMetadataFetched(const QUrl &url, const Nextcloud::FileMetadata &metadata, const QString &error)
{
    const QString key = nextcloudFolderKey(url);
    const QDateTime modified = m_nextcloudMetadataPending.take(key);
    if (error.isEmpty()) {
        // Metadata is cheap to read again, so a bounded cache is enough.
        constexpr qsizetype cacheLimit = 256;
        if (m_nextcloudMetadata.size() >= cacheLimit) {
            m_nextcloudMetadata.clear();
        }
        m_nextcloudMetadata.insert(key, {modified, QDateTime::currentDateTimeUtc(), metadata});
    }
    if (const auto wanted = m_nextcloudPreviewsWanted.constFind(key); wanted != m_nextcloudPreviewsWanted.cend()) {
        if (error.isEmpty()) {
            fetchNextcloudPreview(wanted->first, metadata);
        } else {
            const QUrl previewUrl = wanted->first;
            m_nextcloudPreviewsWanted.remove(key);
            m_previewPanel->showServerPreview(previewUrl, {});
        }
    }
    if (m_informationPanel && m_informationDock->isVisible() && Settings::nextcloudServerMetadata()) {
        m_informationPanel->setServerMetadata(url, error.isEmpty() ? std::optional(metadata) : std::nullopt, error);
    }
}

bool MainWindow::requestNextcloudPreview(const KFileItem &item, const QSize &size)
{
    if (!Settings::nextcloudServerPreviews() || item.isDir() || !nextcloudAccountFor(item.url())) {
        return false;
    }
    const QString key = nextcloudFolderKey(item.url());
    // Only the latest item matters to the panel.
    m_nextcloudPreviewsWanted.clear();
    m_nextcloudPreviewsWanted.insert(key, {item.url(), Nextcloud::previewRequestSize(size)});
    if (const std::optional<Nextcloud::FileMetadata> cached = cachedNextcloudMetadata(item)) {
        fetchNextcloudPreview(item.url(), *cached);
    } else {
        fetchNextcloudMetadata(item);
    }
    return true;
}

void MainWindow::fetchNextcloudPreview(const QUrl &url, const Nextcloud::FileMetadata &metadata)
{
    const QString key = nextcloudFolderKey(url);
    const auto wanted = m_nextcloudPreviewsWanted.constFind(key);
    if (wanted == m_nextcloudPreviewsWanted.cend()) {
        return;
    }
    const auto [previewUrl, size] = *wanted;
    m_nextcloudPreviewsWanted.remove(key);
    const std::optional<NextcloudAccounts::Account> account = nextcloudAccountFor(previewUrl);
    // Asking for a preview the server says it can't render would only fail.
    if (!account || metadata.fileId.isEmpty() || metadata.hasPreview == false) {
        m_previewPanel->showServerPreview(previewUrl, {});
        return;
    }
    nextcloudClient()->fetchPreview(*account, metadata.fileId, size, previewUrl);
}

void MainWindow::updateNextcloudInformation(const KFileItem &item)
{
    if (item.isNull() || !m_informationDock->isVisible() || !nextcloudAccountFor(item.url())) {
        return;
    }
    if (!Settings::nextcloudServerMetadata()) {
        // Hides metadata shown before the setting changed.
        m_informationPanel->setServerMetadata(item.url(), std::nullopt);
        return;
    }
    if (const std::optional<Nextcloud::FileMetadata> cached = cachedNextcloudMetadata(item)) {
        m_informationPanel->setServerMetadata(item.url(), cached);
        return;
    }
    m_informationPanel->setServerMetadata(item.url(), std::nullopt, i18nc("@info:status", "Loading server metadata…"));
    fetchNextcloudMetadata(item);
}

void MainWindow::forgetNextcloudMetadata(const QList<QUrl> &urls)
{
    for (const QUrl &url : urls) {
        m_nextcloudMetadata.remove(nextcloudFolderKey(url));
    }
    updateInformationPanel();
}

void MainWindow::showNextcloudAssets(const NextcloudAccounts::Account &account)
{
    const QString unavailable = RemoteProfiles::unavailableReason(RemoteProfiles::Protocol::WebDavs);
    if (!unavailable.isEmpty()) {
        showStatusMessage(unavailable);
        return;
    }
    if (!m_nextcloudStore) {
        m_nextcloudStore = std::make_unique<Nextcloud::PasswordServerStore>(winId());
    }
    if (!m_nextcloudAccounts.contains(account)) {
        m_nextcloudAccounts = nextcloudAccounts();
        m_nextcloudAccountsLoaded = true;
    }
    auto *dialog = new NextcloudAssetsDialog(account, m_nextcloudStore.get(), this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setResultLimit(Settings::nextcloudResultLimit());
    connect(dialog, &NextcloudAssetsDialog::showRequested, this, [this](const QUrl &url, bool folder) {
        if (folder) {
            activePane()->setUrl(url);
        } else {
            activePane()->revealUrls(url.adjusted(QUrl::RemoveFilename), {url});
        }
    });
    connect(dialog, &NextcloudAssetsDialog::itemsChanged, this, &MainWindow::forgetNextcloudMetadata);
    dialog->show();
}

namespace
{
/// The Photos choices of Preferences › Remote and Cloud › Nextcloud.
NextcloudPhotos::Options nextcloudPhotosOptions()
{
    NextcloudPhotos::Options options;
    options.albums = Settings::nextcloudPhotosShowAlbums();
    options.sharedAlbums = Settings::nextcloudPhotosShowSharedAlbums();
    options.places = Settings::nextcloudPhotosShowPlaces();
    switch (Settings::nextcloudPhotosGrouping()) {
    case Settings::EnumNextcloudPhotosGrouping::NoGrouping:
        options.grouping = Nextcloud::PhotoGrouping::None;
        break;
    case Settings::EnumNextcloudPhotosGrouping::ByMonth:
        options.grouping = Nextcloud::PhotoGrouping::Month;
        break;
    case Settings::EnumNextcloudPhotosGrouping::ByPlace:
        options.grouping = Nextcloud::PhotoGrouping::Place;
        break;
    default:
        // The grouping last chosen in the window.
        break;
    }
    options.confirmChanges = Settings::nextcloudPhotosConfirmChanges();
    return options;
}
}

void MainWindow::showNextcloudPhotos(const NextcloudAccounts::Account &account)
{
    const QString unavailable = RemoteProfiles::unavailableReason(RemoteProfiles::Protocol::WebDavs);
    if (!unavailable.isEmpty()) {
        showStatusMessage(unavailable);
        return;
    }
    if (!m_nextcloudStore) {
        m_nextcloudStore = std::make_unique<Nextcloud::PasswordServerStore>(winId());
    }
    if (!m_nextcloudAccounts.contains(account)) {
        m_nextcloudAccounts = nextcloudAccounts();
        m_nextcloudAccountsLoaded = true;
    }
    auto *dialog = new NextcloudPhotosDialog(account, m_nextcloudStore.get(), nextcloudPhotosOptions(), this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &NextcloudPhotosDialog::showRequested, this, [this](const QUrl &url) {
        activePane()->revealUrls(url.adjusted(QUrl::RemoveFilename), {url});
    });
    dialog->show();
}

void MainWindow::showNextcloudShares(const NextcloudAccounts::Account &account, const std::optional<QUrl> &item, bool itemIsFolder)
{
    const QString unavailable = RemoteProfiles::unavailableReason(RemoteProfiles::Protocol::WebDavs);
    if (!unavailable.isEmpty()) {
        showStatusMessage(unavailable);
        return;
    }
    if (!m_nextcloudStore) {
        m_nextcloudStore = std::make_unique<Nextcloud::PasswordServerStore>(winId());
    }
    auto *dialog = new NextcloudSharesDialog(account, m_nextcloudStore.get(), item, itemIsFolder, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    // Links are offered for Send by Email only when the user hasn't turned it off.
    dialog->setSendByEmailEnabled(Settings::sendByEmail());
    dialog->setDefaultLinkExpiryDays(Settings::nextcloudLinkExpiryDays());
    connect(dialog, &NextcloudSharesDialog::showRequested, this, [this](const QUrl &url, bool folder) {
        if (folder) {
            activePane()->setUrl(url);
        } else {
            activePane()->revealUrls(url.adjusted(QUrl::RemoveFilename), {url});
        }
    });
    dialog->show();
}

void MainWindow::addToNextcloudAlbum(const QList<QUrl> &urls)
{
    const std::optional<NextcloudAccounts::Account> account = urls.isEmpty() ? std::nullopt : nextcloudAccountFor(urls.first());
    if (!account) {
        return;
    }
    if (!m_nextcloudStore) {
        m_nextcloudStore = std::make_unique<Nextcloud::PasswordServerStore>(winId());
    }
    auto *dialog = new NextcloudAddToAlbumDialog(*account, urls, m_nextcloudStore.get(), nextcloudPhotosOptions(), this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &NextcloudAddToAlbumDialog::finished, this, &MainWindow::reportAddedToAlbum);
    dialog->show();
}

void MainWindow::reportAddedToAlbum(const QString &album, int added, const QStringList &errors)
{
    if (errors.isEmpty()) {
        showStatusMessage(i18ncp("@info:status %2 is an album name", "Added %1 file to the album “%2”.", "Added %1 files to the album “%2”.", added, album));
        return;
    }
    showStatusMessage(i18nc("@info:status %1 is an album name, %2 a list of problems",
                            "Some files couldn't be added to the album “%1”: %2",
                            album,
                            errors.join(QLatin1Char(' '))));
}

void MainWindow::showNextcloudTags(const QList<QUrl> &urls)
{
    const std::optional<NextcloudAccounts::Account> account = urls.isEmpty() ? std::nullopt : nextcloudAccountFor(urls.first());
    if (!account) {
        return;
    }
    if (!m_nextcloudStore) {
        m_nextcloudStore = std::make_unique<Nextcloud::PasswordServerStore>(winId());
    }
    QList<NextcloudTagsDialog::Item> items;
    for (const QUrl &url : urls) {
        // File IDs never change, so even outdated metadata saves reading them again.
        const auto cached = m_nextcloudMetadata.constFind(nextcloudFolderKey(url));
        items.append({url, cached != m_nextcloudMetadata.cend() ? cached->metadata.fileId : QString()});
    }
    auto *dialog = new NextcloudTagsDialog(*account, items, m_nextcloudStore.get(), this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &NextcloudTagsDialog::tagsChanged, this, &MainWindow::forgetNextcloudMetadata);
    dialog->show();
}

void MainWindow::setNextcloudFavorite(const QList<QUrl> &urls, bool favorite)
{
    const std::optional<NextcloudAccounts::Account> account = urls.isEmpty() ? std::nullopt : nextcloudAccountFor(urls.first());
    if (!account) {
        return;
    }
    if (m_nextcloudFavoritesPending.isEmpty()) {
        m_nextcloudFavoriteErrors.clear();
        m_nextcloudFavoritesChanged = 0;
    }
    for (const QUrl &url : urls) {
        const QString key = nextcloudFolderKey(url);
        if (m_nextcloudFavoritesPending.contains(key)) {
            continue;
        }
        m_nextcloudFavoritesPending.insert(key);
        nextcloudClient()->setFavorite(*account, url, favorite);
    }
}

void MainWindow::addNextcloudItemMenu(QMenu *menu, const KFileItemList &items)
{
    if (items.isEmpty() || !mayBeNextcloudFolder(items.first().url())) {
        return;
    }
    const std::optional<NextcloudAccounts::Account> account = nextcloudAccountFor(items.first().url());
    if (!account) {
        return;
    }
    QList<QUrl> urls;
    std::optional<bool> favorite;
    bool known = true;
    for (const KFileItem &item : items) {
        if (NextcloudAccounts::accountForUrl({*account}, item.url()) != account) {
            return;
        }
        urls.append(item.url());
        const std::optional<Nextcloud::FileMetadata> cached = cachedNextcloudMetadata(item);
        if (!cached || !cached->favorite || (favorite && *favorite != *cached->favorite)) {
            known = false;
        } else {
            favorite = cached->favorite;
        }
    }
    NextcloudMenu::ItemHandlers handlers;
    if (Settings::nextcloudFavoritesAndTags()) {
        handlers.setFavorite = [this, urls](bool add) {
            setNextcloudFavorite(urls, add);
        };
        handlers.editTags = [this, urls] {
            showNextcloudTags(urls);
        };
    }
    handlers.organize = [this, account = *account] {
        showNextcloudAssets(account);
    };
    if ((Settings::nextcloudPhotosShowAlbums() || Settings::nextcloudPhotosShowSharedAlbums())
        && std::none_of(items.cbegin(), items.cend(), [](const KFileItem &item) {
               return item.isDir();
           })) {
        handlers.addToAlbum = [this, urls] {
            addToNextcloudAlbum(urls);
        };
    }
    if (Settings::nextcloudShares() && items.size() == 1 && !Nextcloud::sharePath(*account, items.first().url()).isEmpty()) {
        handlers.shares = [this, account = *account, url = items.first().url(), folder = items.first().isDir()] {
            showNextcloudShares(account, url, folder);
        };
    }
    NextcloudMenu::addItemMenu(menu, known ? favorite : std::nullopt, this, handlers);
}

void MainWindow::nextcloudPermissionsFetched(const QUrl &folder, const Nextcloud::FolderPermissions &permissions, const QString &error)
{
    const QString key = nextcloudFolderKey(folder);
    m_nextcloudPermissionsPending.remove(key);
    // Keep only the folders still shown, so that permissions never outlive their listing.
    QSet<QString> shown{nextcloudFolderKey(activePane()->url())};
    if (isDualLayout() && !inactivePane()->isHidden()) {
        shown.insert(nextcloudFolderKey(inactivePane()->url()));
    }
    m_nextcloudPermissions.removeIf([&shown](const auto &entry) {
        return !shown.contains(entry.key());
    });
    // Without permissions, nothing is disabled and the server reports what it refuses.
    if (!error.isEmpty() || !shown.contains(key) || !Settings::nextcloudCheckPermissions()) {
        m_nextcloudPermissions.remove(key);
        updateActions();
        return;
    }
    m_nextcloudPermissions.insert(key, permissions);
    updateActions();
    if (key == nextcloudFolderKey(activePane()->url()) && !Nextcloud::deniedReason(Nextcloud::Operation::Create, permissions, {}).isEmpty()) {
        showStatusMessage(i18nc("@info:status", "The Nextcloud server doesn't allow adding items to this folder."));
    }
}

void MainWindow::applyNextcloudPermissions(const KFileItemList &selected)
{
    const std::optional<Nextcloud::FolderPermissions> active = nextcloudPermissions(activePane()->url());
    std::optional<Nextcloud::FolderPermissions> other;
    if (isDualLayout() && !inactivePane()->isHidden()) {
        other = nextcloudPermissions(inactivePane()->url());
    }
    // Only the folder's own items have permissions; a flat list also shows deeper ones.
    QStringList names;
    const QUrl folder = activePane()->url().adjusted(QUrl::StripTrailingSlash);
    for (const KFileItem &item : selected) {
        if (item.url().adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash).matches(folder, QUrl::RemoveUserInfo)) {
            names.append(item.name());
        }
    }
    auto denied = [&names](const std::optional<Nextcloud::FolderPermissions> &permissions, Nextcloud::Operation operation) {
        return permissions ? Nextcloud::deniedReason(operation, *permissions, names) : QString();
    };
    const char *defaultToolTip = "opusDefaultToolTip";
    const char *deniedToolTip = "opusNextcloudToolTip";
    auto restrict = [&](QAction *action, const QString &reason) {
        if (!action->property(defaultToolTip).isValid()) {
            action->setProperty(defaultToolTip, action->toolTip());
        }
        if (reason.isEmpty()) {
            // Restore the tooltip only if nothing else changed it since.
            const QString shown = action->property(deniedToolTip).toString();
            if (!shown.isEmpty() && action->toolTip() == shown) {
                action->setToolTip(action->property(defaultToolTip).toString());
            }
            action->setProperty(deniedToolTip, QString());
            return;
        }
        action->setEnabled(false);
        action->setToolTip(reason);
        action->setProperty(deniedToolTip, reason);
    };
    KActionCollection *actions = actionCollection();
    const QString move = denied(active, Nextcloud::Operation::Move);
    const QString intoOther = denied(other, Nextcloud::Operation::Create);
    restrict(actions->action(QStringLiteral("rename")), denied(active, Nextcloud::Operation::Rename));
    restrict(actions->action(QStringLiteral("delete")), denied(active, Nextcloud::Operation::Delete));
    restrict(actions->action(stdName(KStandardAction::Cut)), move);
    restrict(actions->action(QStringLiteral("move_to_other_pane")), !move.isEmpty() ? move : intoOther);
    restrict(actions->action(QStringLiteral("copy_to_other_pane")), intoOther);
    restrict(m_pasteAction, denied(active, Nextcloud::Operation::Create));
    restrict(actions->action(QStringLiteral("new_menu")), denied(active, Nextcloud::Operation::Create));
    restrict(actions->action(QStringLiteral("new_folder")), denied(active, Nextcloud::Operation::CreateFolder));
}

void MainWindow::applyNextcloudSettings()
{
    if (!Settings::nextcloudCheckPermissions()) {
        // Nothing stays disabled once the permissions are no longer checked.
        m_nextcloudPermissions.clear();
        m_nextcloudPermissionsPending.clear();
        updateActions();
        return;
    }
    for (Pane *pane : {m_left, m_right}) {
        if (!pane->isHidden() && !m_nextcloudPermissions.contains(nextcloudFolderKey(pane->url()))) {
            fetchNextcloudPermissions(pane);
        }
    }
}
