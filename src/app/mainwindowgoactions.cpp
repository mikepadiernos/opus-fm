// SPDX-License-Identifier: GPL-3.0-or-later

// MainWindow: Go menu actions.

#include "mainwindow.h"

#include "pane.h"
#include "plasmavaults.h"
#include "settings.h"
#include "symbolicicon.h"

#include <KActionCollection>
#include <KActionMenu>
#include <KIO/CommandLauncherJob>
#include <KLocalizedString>
#include <KStandardAction>

#include <QMenu>
#include <QToolButton>

void MainWindow::setupGoActions(KActionCollection *actions)
{
    QAction *back = KStandardAction::back(
        this,
        [this] {
            activePane()->goBack();
        },
        actions);
    back->setToolTip(i18nc("@info:tooltip", "Go back in the active pane"));
    actions->setDefaultShortcut(back, Qt::ALT | Qt::Key_Left);
    QAction *forward = KStandardAction::forward(
        this,
        [this] {
            activePane()->goForward();
        },
        actions);
    forward->setToolTip(i18nc("@info:tooltip", "Go forward in the active pane"));
    actions->setDefaultShortcut(forward, Qt::ALT | Qt::Key_Right);
    QAction *up = KStandardAction::up(
        this,
        [this] {
            activePane()->goUp();
        },
        actions);
    up->setToolTip(i18nc("@info:tooltip", "Go to the parent folder in the active pane"));
    actions->setDefaultShortcuts(up, {Qt::Key_Backspace, Qt::ALT | Qt::Key_Up});
    KStandardAction::home(
        this,
        [this] {
            activePane()->setUrl(Settings::homeUrl());
        },
        actions);

    m_jumpBackAction = actions->addAction(QStringLiteral("jump_back"), this, &MainWindow::jumpBack);
    m_jumpBackAction->setText(i18nc("@action", "Jump Back"));
    m_jumpBackAction->setIcon(QIcon::fromTheme(QStringLiteral("go-jump")));
    m_jumpBackAction->setEnabled(false);

    m_popularFoldersMenu = new QMenu(i18nc("@menu", "Popular Folders"), this);
    actions->addAction(QStringLiteral("popular_folders"), m_popularFoldersMenu->menuAction());
    connect(m_popularFoldersMenu, &QMenu::aboutToShow, this, &MainWindow::populatePopularFolders);

    auto *mountPoints = new KActionMenu(SymbolicIcon::fromTheme(QStringLiteral("drive-harddisk")), i18nc("@action", "Mount Points"), this);
    mountPoints->setToolTip(i18nc("@info:tooltip", "Open, mount or manage file systems"));
    mountPoints->setPopupMode(QToolButton::InstantPopup);
    m_mountPointsMenu = mountPoints->menu();
    actions->addAction(QStringLiteral("mount_points"), mountPoints);
    connect(m_mountPointsMenu, &QMenu::aboutToShow, this, &MainWindow::populateMountPoints);

    auto *remoteConnections = new KActionMenu(SymbolicIcon::fromTheme(QStringLiteral("folder-network")), i18nc("@action", "Remote Connections"), this);
    remoteConnections->setToolTip(i18nc("@info:tooltip", "Open a saved remote connection or the local network"));
    remoteConnections->setPopupMode(QToolButton::InstantPopup);
    m_remoteConnectionsMenu = remoteConnections->menu();
    actions->addAction(QStringLiteral("remote_connections"), remoteConnections);
    connect(m_remoteConnectionsMenu, &QMenu::aboutToShow, this, &MainWindow::populateRemoteConnections);
    QAction *manageRemote = actions->addAction(QStringLiteral("manage_remote_connections"), this, &MainWindow::showRemoteConnections);
    manageRemote->setText(i18nc("@action", "Manage Remote Connections…"));
    manageRemote->setToolTip(i18nc("@info:tooltip", "Add, edit or remove saved SSH, WebDAV, SMB and FTP connections"));
    manageRemote->setIcon(SymbolicIcon::fromTheme(QStringLiteral("network-server")));
    auto *cloudStorage = new KActionMenu(SymbolicIcon::fromTheme(QStringLiteral("folder-cloud")), i18nc("@action", "Cloud Storage"), this);
    cloudStorage->setToolTip(i18nc("@info:tooltip", "Open a cloud remote configured in rclone"));
    cloudStorage->setPopupMode(QToolButton::InstantPopup);
    m_cloudStorageMenu = cloudStorage->menu();
    actions->addAction(QStringLiteral("cloud_storage"), cloudStorage);
    connect(m_cloudStorageMenu, &QMenu::aboutToShow, this, [this] {
        populateCloudStorage();
        rcloneMounts()->listRemotes();
    });

    auto *onlineAccounts = new KActionMenu(SymbolicIcon::fromTheme(QStringLiteral("internet-services")), i18nc("@action", "Online Accounts"), this);
    onlineAccounts->setToolTip(i18nc("@info:tooltip", "Open the files of an account configured in KDE Online Accounts"));
    onlineAccounts->setPopupMode(QToolButton::InstantPopup);
    m_onlineAccountsMenu = onlineAccounts->menu();
    actions->addAction(QStringLiteral("online_accounts"), onlineAccounts);
    connect(m_onlineAccountsMenu, &QMenu::aboutToShow, this, &MainWindow::populateOnlineAccounts);
    QAction *manageAccounts = actions->addAction(QStringLiteral("manage_online_accounts"), this, [this] {
        const QStringList command = OnlineAccounts::managerCommand();
        if (command.isEmpty()) {
            showStatusMessage(i18nc("@info:status", "System Settings was not found. Install it to manage online accounts."));
            return;
        }
        auto *job = new KIO::CommandLauncherJob(command.first(), command.mid(1), this);
        job->start();
    });
    manageAccounts->setText(i18nc("@action", "Manage Online Accounts…"));
    manageAccounts->setToolTip(i18nc("@info:tooltip", "Add, remove or sign in to online accounts in System Settings"));
    manageAccounts->setIcon(SymbolicIcon::fromTheme(QStringLiteral("configure")));

    auto *nextcloud = new KActionMenu(SymbolicIcon::fromTheme(QStringLiteral("folder-cloud")), i18nc("@action", "Nextcloud"), this);
    nextcloud->setToolTip(i18nc("@info:tooltip", "Open the files of a Nextcloud account or add one"));
    nextcloud->setPopupMode(QToolButton::InstantPopup);
    m_nextcloudMenu = nextcloud->menu();
    actions->addAction(QStringLiteral("nextcloud"), nextcloud);
    connect(m_nextcloudMenu, &QMenu::aboutToShow, this, &MainWindow::populateNextcloud);
    QAction *manageNextcloud = actions->addAction(QStringLiteral("manage_nextcloud_accounts"), this, &MainWindow::showNextcloudAccounts);
    manageNextcloud->setText(i18nc("@action", "Manage Nextcloud Accounts…"));
    manageNextcloud->setToolTip(i18nc("@info:tooltip", "Sign in to, check or remove Nextcloud accounts"));
    manageNextcloud->setIcon(SymbolicIcon::fromTheme(QStringLiteral("configure")));

    auto *plasmaVaults = new KActionMenu(SymbolicIcon::fromTheme(QStringLiteral("folder-encrypted")), i18nc("@action", "Plasma Vaults"), this);
    plasmaVaults->setToolTip(i18nc("@info:tooltip", "Open, close or create an encrypted vault with Plasma Vault"));
    plasmaVaults->setPopupMode(QToolButton::InstantPopup);
    actions->addAction(QStringLiteral("plasma_vaults"), plasmaVaults);
    setVaultClient(new DBusVaultClient(this));

    QAction *network = actions->addAction(QStringLiteral("network_locations"), this, [this] {
        const QUrl url = RemoteProfiles::networkUrl();
        if (url.isEmpty()) {
            showStatusMessage(i18nc("@info:status", "No KIO worker lists the local network. Install kio-extras."));
            return;
        }
        activePane()->setUrl(url);
    });
    network->setText(i18nc("@action", "Network"));
    network->setToolTip(i18nc("@info:tooltip", "Browse shares and services discovered on the local network"));
    network->setIcon(SymbolicIcon::fromTheme(QStringLiteral("network-workgroup")));

    QAction *editUrl = actions->addAction(QStringLiteral("edit_location"), this, [this] {
        activePane()->editUrl();
    });
    editUrl->setText(i18nc("@action", "Edit Location"));
    editUrl->setIcon(QIcon::fromTheme(QStringLiteral("edit-rename")));
    actions->setDefaultShortcut(editUrl, Qt::CTRL | Qt::Key_L);

    QAction *switchPane = actions->addAction(QStringLiteral("switch_pane"), this, [this] {
        setActivePane(inactivePane());
    });
    switchPane->setText(i18nc("@action", "Switch Pane"));
    actions->setDefaultShortcut(switchPane, Qt::Key_Tab);
    QAction *focusFirstPane = actions->addAction(QStringLiteral("focus_first_pane"), this, [this] {
        focusPane(m_left);
    });
    focusFirstPane->setText(i18nc("@action", "Focus First Pane"));
    focusFirstPane->setToolTip(i18nc("@info:tooltip", "Make the first pane, on the left or at the top, active and move the keyboard focus to it"));
    QAction *focusSecondPane = actions->addAction(QStringLiteral("focus_second_pane"), this, [this] {
        focusPane(m_right);
    });
    focusSecondPane->setText(i18nc("@action", "Focus Second Pane"));
    focusSecondPane->setToolTip(i18nc("@info:tooltip", "Make the second pane, on the right or at the bottom, active and move the keyboard focus to it"));
    QAction *keyboardHints = actions->addAction(QStringLiteral("keyboard_hints"), this, &MainWindow::showKeyboardHints);
    keyboardHints->setText(i18nc("@action", "Keyboard Hints"));
    keyboardHints->setIcon(SymbolicIcon::fromTheme(QStringLiteral("input-keyboard")));
    keyboardHints->setToolTip(
        i18nc("@info:tooltip", "Label the visible files and folders, location segments, tabs and places with keys; type a label to go there"));
    // No other action, text field or Yazi mode preset uses it.
    actions->setDefaultShortcut(keyboardHints, Qt::CTRL | Qt::SHIFT | Qt::Key_J);
}
