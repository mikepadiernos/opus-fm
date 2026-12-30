// SPDX-License-Identifier: GPL-3.0-or-later

// SettingsDialog: the Remote and cloud integration pages: connections, rclone, remote drives, sync, Nextcloud, transfers and LAN sharing.

#include "settingsdialog.h"

#include "cloudactivity.h"
#include "cloudsync.h"
#include "cloudsyncdialog.h"
#include "cloudsyncrunner.h"
#include "integrationsettingshelpers.h"
#include "lanshare.h"
#include "nextcloudaccount.h"
#include "nextcloudaccountsdialog.h"
#include "nextclouddesktop.h"
#include "nextcloudmenu.h"
#include "rclone.h"
#include "remotemounts.h"
#include "remoteprofiles.h"
#include "remoteprofileseditor.h"
#include "rsyncsync.h"
#include "settings.h"
#include "settingswidgets.h"
#include "statusreader.h"
#include "symbolicicon.h"

#include <KActionCollection>
#include <KConfigGroup>
#include <KIO/ApplicationLauncherJob>
#include <KIO/JobUiDelegateFactory>
#include <KJobUiDelegate>
#include <KLocalizedString>
#include <KMessageWidget>
#include <KProtocolInfo>
#include <KService>
#include <KSharedConfig>
#include <KUrlRequester>
#include <KXmlGuiWindow>

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

namespace
{
using IntegrationSettings::actionButton;
using IntegrationSettings::buttonRow;
using IntegrationSettings::messageWidget;
using IntegrationSettings::openSettingsModule;
using IntegrationSettings::PathCheckDelay;
using IntegrationSettings::report;
using IntegrationSettings::serviceOwner;
using IntegrationSettings::StatusGroup;
using IntegrationSettings::statusLabel;
using SettingsWidgets::bound;
using SettingsWidgets::checkBox;
using SettingsWidgets::comboBox;
using SettingsWidgets::explainUnavailable;
}

QWidget *SettingsDialog::createRemoteConnectionsIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("remoteConnectionsIntegrationPage"));
    auto *layout = new QVBoxLayout(page);
    auto *editor = new RemoteProfilesEditor(KSharedConfig::openConfig()->group(QStringLiteral("RemoteProfiles")));
    layout->addWidget(createRemoteProfilesGroup(editor), 1);
    layout->addWidget(createRemoteDefaultsGroup(editor));
    layout->addWidget(createRemoteDiscoveryGroup());
    return page;
}

QGroupBox *SettingsDialog::createRemoteProfilesGroup(RemoteProfilesEditor *editor)
{
    auto *group = new StatusGroup(i18nc("@title:group", "Saved Connections"));
    group->setObjectName(QStringLiteral("remoteConnectionsProfilesGroup"));
    auto *layout = new QVBoxLayout(group);
    layout->addWidget(editor, 1);
    auto *note = new QLabel(i18nc("@info",
                                  "Save and Remove take effect immediately, in Go › Remote Connections and its Manage Remote Connections window. "
                                  "Passwords are never saved with a connection: KIO asks for them when needed and keeps them in KDE Wallet "
                                  "when you choose to."));
    note->setWordWrap(true);
    layout->addWidget(note);
    auto *wallet = actionButton(QStringLiteral("openWalletManager"), i18nc("@action:button", "Open KDE Wallet Manager…"));
    wallet->setIcon(QIcon::fromTheme(QStringLiteral("kwalletmanager")));
    wallet->setToolTip(i18nc("@info:tooltip", "Review or remove the passwords KIO keeps in KDE Wallet"));
    layout->addLayout(buttonRow({wallet}));
    auto *message = messageWidget(QStringLiteral("remoteConnectionsMessage"));
    layout->addWidget(message);

    // Another window may have changed the saved connections while the page was hidden.
    group->refresh = [editor] {
        editor->refresh();
    };
    connect(editor, &RemoteProfilesEditor::profilesSaved, group, [] {
        // Forget the mount options of removed connections, as the Manage Remote Connections window does.
        QStringList ids;
        const QList<RemoteProfiles::Profile> profiles = RemoteProfiles::load(KSharedConfig::openConfig()->group(QStringLiteral("RemoteProfiles")));
        for (const RemoteProfiles::Profile &profile : profiles) {
            ids.append(profile.id);
        }
        RemoteMounts::pruneOptions(KSharedConfig::openConfig()->group(QStringLiteral("RemoteMounts")), ids);
    });
    connect(wallet, &QPushButton::clicked, group, [this, message] {
        KService::Ptr service;
        for (const QString &name : {QStringLiteral("org.kde.kwalletmanager"), QStringLiteral("org.kde.kwalletmanager5")}) {
            if (!service) {
                service = KService::serviceByDesktopName(name);
            }
        }
        if (!service) {
            report(message, KMessageWidget::Error, i18nc("@info", "KDE Wallet Manager is not installed. Install the kwalletmanager package."));
            return;
        }
        auto *job = new KIO::ApplicationLauncherJob(service);
        job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, this));
        job->start();
    });
    return group;
}

QGroupBox *SettingsDialog::createRemoteDefaultsGroup(RemoteProfilesEditor *editor)
{
    auto *group = new QGroupBox(i18nc("@title:group", "Defaults for New Connections"));
    group->setObjectName(QStringLiteral("remoteConnectionsDefaultsGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *form = new QFormLayout;
    QStringList names;
    const QList<RemoteProfiles::Protocol> protocols = RemoteProfiles::protocols();
    for (RemoteProfiles::Protocol protocol : protocols) {
        names.append(RemoteProfiles::name(protocol));
    }
    // The choices of RemoteDefaultProtocol follow RemoteProfiles::protocols().
    auto *protocol = comboBox(QStringLiteral("RemoteDefaultProtocol"), names);
    form->addRow(i18nc("@label:listbox", "Protocol:"), protocol);
    auto *user = new QLineEdit;
    user->setObjectName(QStringLiteral("kcfg_RemoteDefaultUser"));
    user->setPlaceholderText(i18nc("@info:placeholder", "None"));
    user->setToolTip(i18nc("@info:tooltip", "The user name that new connections start with, such as your account on your servers"));
    form->addRow(i18nc("@label:textbox", "User:"), user);
    auto *authentication =
        comboBox(QStringLiteral("RemoteDefaultAuthentication"),
                 {i18nc("@item:inlistbox sign-in method", "Password, asked when needed"), i18nc("@item:inlistbox sign-in method", "SSH key or agent")});
    authentication->setToolTip(i18nc("@info:tooltip", "How new SSH connections sign in. Other protocols always ask for a password when needed."));
    form->addRow(i18nc("@label:listbox", "SSH sign-in:"), authentication);
    layout->addLayout(form);
    auto *status = statusLabel(QStringLiteral("remoteConnectionsDefaultsStatus"));
    status->hide();
    layout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "New connections start with these, here and in Go › Remote Connections › Manage Remote Connections…. "
                                  "Saved connections keep their own settings."));
    note->setWordWrap(true);
    layout->addWidget(note);

    const auto update = [protocols, protocol, user, authentication, status, editor] {
        const RemoteProfiles::Protocol chosen = protocols.value(protocol->currentIndex(), RemoteProfiles::Protocol::Sftp);
        authentication->setEnabled(RemoteProfiles::supportsSsh(chosen));
        const QString error = RemoteProfiles::userError(user->text().trimmed());
        status->setText(error.isEmpty() ? QString() : i18nc("@info %1 explains a problem", "%1 New connections start without a user name.", error));
        status->setVisible(!error.isEmpty());
        editor->setNewProfileDefaults(RemoteProfiles::newProfile(chosen,
                                                                 user->text(),
                                                                 authentication->currentIndex() == Settings::EnumRemoteDefaultAuthentication::KeyOrAgent
                                                                     ? RemoteProfiles::Authentication::KeyOrAgent
                                                                     : RemoteProfiles::Authentication::Password));
    };
    connect(protocol, &QComboBox::currentIndexChanged, group, update);
    connect(user, &QLineEdit::textChanged, group, update);
    connect(authentication, &QComboBox::currentIndexChanged, group, update);
    // Defaults and Reset may update the widgets without their signals.
    connect(this, &KConfigDialog::widgetModified, group, update);
    editor->setNewProfileDefaults(RemoteProfilesEditor::defaultsFromSettings());
    return group;
}

QGroupBox *SettingsDialog::createRemoteDiscoveryGroup()
{
    auto *group = new StatusGroup(i18nc("@title:group", "Local Network"));
    group->setObjectName(QStringLiteral("remoteConnectionsDiscoveryGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *shown = checkBox(QStringLiteral("RemoteShowNetwork"), i18nc("@option:check", "Show the shares and services discovered on the local network"));
    shown->setToolTip(i18nc("@info:tooltip", "Offers Network in the Go menu and in Go › Remote Connections"));
    layout->addWidget(shown);
    auto *status = statusLabel(QStringLiteral("remoteConnectionsDiscoveryStatus"));
    layout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "The Network place in the Remote section of the Places panel is shared with Dolphin: hide it, or the whole "
                                  "section under Preferences › Interface › Panels."));
    note->setWordWrap(true);
    layout->addWidget(note);

    const auto refresh = [shown, status] {
        if (!shown->isChecked()) {
            status->setText(i18nc("@info", "Go › Network is hidden, together with its shortcut."));
            return;
        }
        const QUrl url = RemoteProfiles::networkUrl();
        status->setText(url.isEmpty() ? i18nc("@info", "No KIO worker lists the local network, so Go › Network is unavailable. Install kio-extras.")
                                      : i18nc("@info %1 is a location such as network:/",
                                              "Go › Network opens %1, which lists the shares and services that computers on the local "
                                              "network announce.",
                                              url.toDisplayString()));
    };
    // A worker may have been installed while the page was hidden.
    group->refresh = refresh;
    connect(shown, &QCheckBox::toggled, group, refresh);
    refresh();
    return group;
}

QWidget *SettingsDialog::createRcloneIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("rcloneIntegrationPage"));
    auto *layout = new QVBoxLayout(page);

    auto *remotesGroup = new StatusGroup(i18nc("@title:group", "Cloud Storage"));
    remotesGroup->setObjectName(QStringLiteral("rcloneRemotesGroup"));
    auto *remotesLayout = new QVBoxLayout(remotesGroup);
    auto *enabled = checkBox(QStringLiteral("RcloneEnabled"), i18nc("@option:check", "Offer the remotes configured in rclone in Go › Cloud Storage"));
    remotesLayout->addWidget(enabled);
    auto *listLabel = new QLabel(i18nc("@label", "Show these remotes:"));
    remotesLayout->addWidget(listLabel);
    auto *remotes = bound(new HiddenItemsList, QStringLiteral("RcloneHiddenRemotes"), "hiddenItems");
    remotesLayout->addWidget(remotes, 1);
    auto *status = statusLabel(QStringLiteral("rcloneStatus"));
    remotesLayout->addWidget(status);
    auto *refresh = actionButton(QStringLiteral("refreshRcloneRemotes"), i18nc("@action:button", "Refresh List"));
    refresh->setIcon(QIcon::fromTheme(QStringLiteral("view-refresh")));
    refresh->setToolTip(i18nc("@info:tooltip", "Read the remotes from rclone again"));
    remotesLayout->addLayout(buttonRow({refresh}));
    auto *note = new QLabel(i18nc("@info",
                                  "Plasma Opus lists only the names and types of rclone's remotes, and never reads, stores or changes their "
                                  "credentials. Add, sign in to or remove remotes by running rclone config in a terminal. Clearing a remote "
                                  "only leaves it out of Go › Cloud Storage; cloud sync still offers it. Remotes added later are shown until "
                                  "they are cleared here."));
    note->setWordWrap(true);
    remotesLayout->addWidget(note);
    layout->addWidget(remotesGroup, 1);

    auto *openingGroup = new StatusGroup(i18nc("@title:group", "Opening Remotes"));
    openingGroup->setObjectName(QStringLiteral("rcloneOpeningGroup"));
    auto *openingLayout = new QVBoxLayout(openingGroup);
    auto *form = new QFormLayout;
    auto *mode = comboBox(QStringLiteral("RcloneOpenMode"),
                          {i18nc("@item:inlistbox", "Mount it as a local folder"), i18nc("@item:inlistbox", "Serve it over WebDAV on this computer only")});
    mode->setToolTip(i18nc("@info:tooltip", "How Go › Cloud Storage opens a remote that isn't open yet"));
    form->addRow(i18nc("@label:listbox", "Open a remote:"), mode);
    openingLayout->addLayout(form);
    auto *modeStatus = statusLabel(QStringLiteral("rcloneOpenModeStatus"));
    openingLayout->addWidget(modeStatus);
    auto *modeNote = new QLabel(i18nc("@info",
                                      "A remote that is already open stays mounted or served until you choose it under Unmount or Stop "
                                      "Serving in Go › Cloud Storage, or quit Plasma Opus."));
    modeNote->setWordWrap(true);
    openingLayout->addWidget(modeNote);
    layout->addWidget(openingGroup);

    // rclone runs only while the integration is enabled, as in the main window.
    auto *lister = new RcloneMounts(page);
    const auto reload = [enabled, status, lister] {
        if (!enabled->isChecked()) {
            status->setText(i18nc("@info", "Go › Cloud Storage is hidden, together with its shortcut."));
            return;
        }
        status->setText(i18nc("@info", "Reading the remotes from rclone…"));
        lister->listRemotes();
    };
    connect(lister, &RcloneMounts::remotesListed, page, [enabled, remotes, status](const QList<Rclone::Remote> &listed, const QString &error) {
        if (!enabled->isChecked()) {
            return;
        }
        if (!error.isEmpty()) {
            status->setText(error);
            return;
        }
        QList<std::pair<QString, QString>> items;
        for (const Rclone::Remote &remote : listed) {
            items.append(
                {remote.name, remote.type.isEmpty() ? remote.name : i18nc("@item %1 is an rclone remote, %2 its type", "%1 (%2)", remote.name, remote.type)});
        }
        remotes->setItems(items);
        for (int row = 0; row < remotes->count(); ++row) {
            remotes->item(row)->setIcon(QIcon::fromTheme(QStringLiteral("folder-cloud")));
        }
        status->setText(listed.isEmpty() ? i18nc("@info", "rclone has no remotes. Run rclone config in a terminal to add one.")
                                         : i18ncp("@info", "rclone has one remote.", "rclone has %1 remotes.", listed.size()));
    });
    explainUnavailable(remotes, i18nc("@info:tooltip", "Available when Offer the remotes configured in rclone is on"));
    explainUnavailable(refresh, i18nc("@info:tooltip", "Available when Offer the remotes configured in rclone is on"));
    explainUnavailable(mode, i18nc("@info:tooltip", "Available when Offer the remotes configured in rclone is on"));
    const auto update = [enabled, remotes, listLabel, refresh, mode] {
        listLabel->setEnabled(enabled->isChecked());
        remotes->setEnabled(enabled->isChecked());
        refresh->setEnabled(enabled->isChecked());
        mode->setEnabled(enabled->isChecked());
    };
    const auto updateMode = [mode, modeStatus] {
        if (mode->currentIndex() == int(Settings::EnumRcloneOpenMode::WebDav)) {
            modeStatus->setText(KProtocolInfo::isKnownProtocol(QStringLiteral("webdav"))
                                    ? i18nc("@info",
                                            "rclone serves the remote on 127.0.0.1, which only this computer can reach, and Plasma Opus opens "
                                            "it through KIO. Its password is created once and kept by KDE's password server, in KDE "
                                            "Wallet when it is enabled. Applications that don't use KIO can't open the remote's files.")
                                    : i18nc("@info", "KIO can't open WebDAV locations, so served remotes can't be opened. Install KIO's HTTP worker."));
            return;
        }
        const bool fuse =
            !QStandardPaths::findExecutable(QStringLiteral("fusermount3")).isEmpty() || !QStandardPaths::findExecutable(QStringLiteral("fusermount")).isEmpty();
        modeStatus->setText(fuse ? i18nc("@info %1 is a folder",
                                         "rclone mounts the remote in %1, where every application can open its files.",
                                         QDir::toNativeSeparators(Rclone::mountRoot()))
                                 : i18nc("@info", "Mounting needs FUSE, which is not installed. Install the fuse3 package, or serve remotes over WebDAV."));
    };
    remotesGroup->refresh = reload;
    openingGroup->refresh = updateMode;
    connect(enabled, &QCheckBox::toggled, page, [update, reload] {
        update();
        reload();
    });
    connect(mode, &QComboBox::currentIndexChanged, page, updateMode);
    // Defaults and Reset change the widgets without user input.
    connect(this, &KConfigDialog::widgetModified, page, [update, updateMode] {
        update();
        updateMode();
    });
    update();
    updateMode();
    connect(refresh, &QPushButton::clicked, page, reload);
    return page;
}

QWidget *SettingsDialog::createRemoteDrivesIntegrationPage()
{
    using RemoteMounts::Backend;
    using RemoteProfiles::Protocol;
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("remoteDrivesIntegrationPage"));
    auto *layout = new QVBoxLayout(page);

    auto *backendsGroup = new StatusGroup(i18nc("@title:group", "Mount Backends"));
    backendsGroup->setObjectName(QStringLiteral("remoteDrivesBackendsGroup"));
    auto *backendsLayout = new QVBoxLayout(backendsGroup);
    auto *backendsForm = new QFormLayout;
    // The choices of each entry follow RemoteMounts::backends() for its protocol.
    const QList<std::tuple<QString, Protocol, QString>> entries{
        {QStringLiteral("RemoteDriveSftpBackend"), Protocol::Sftp, i18nc("@label:listbox", "SFTP:")},
        {QStringLiteral("RemoteDriveWebDavBackend"), Protocol::WebDav, i18nc("@label:listbox", "WebDAV:")},
        {QStringLiteral("RemoteDriveSmbBackend"), Protocol::Smb, i18nc("@label:listbox", "SMB:")},
    };
    QList<std::pair<QComboBox *, Protocol>> combos;
    for (const auto &[entry, protocol, label] : entries) {
        QStringList names;
        const QList<Backend> available = RemoteMounts::backends(protocol);
        for (Backend backend : available) {
            names.append(RemoteMounts::name(backend));
        }
        QComboBox *combo = comboBox(entry, names);
        backendsForm->addRow(label, combo);
        combos.append({combo, protocol});
    }
    auto *ftp = new QLabel(RemoteMounts::name(Backend::KioFuse));
    ftp->setToolTip(i18nc("@info:tooltip", "Only KIO FUSE can mount FTP and FTPS connections"));
    backendsForm->addRow(i18nc("@label", "FTP and FTPS:"), ftp);
    backendsLayout->addLayout(backendsForm);
    auto *backendsStatus = statusLabel(QStringLiteral("remoteDrivesBackendsStatus"));
    backendsLayout->addWidget(backendsStatus);
    auto *backendsNote = new QLabel(i18nc("@info",
                                          "These settings apply when a saved connection is mounted with Mount as Folder in Go › Remote "
                                          "Connections, unless its own Mount Options… were saved. KIO FUSE mounts through KDE and keeps "
                                          "passwords in KDE Wallet; the others are the system's own clients."));
    backendsNote->setWordWrap(true);
    backendsLayout->addWidget(backendsNote);
    layout->addWidget(backendsGroup);

    auto *folderGroup = new StatusGroup(i18nc("@title:group", "Mount Folder and Access"));
    folderGroup->setObjectName(QStringLiteral("remoteDrivesFolderGroup"));
    auto *folderLayout = new QVBoxLayout(folderGroup);
    auto *folderForm = new QFormLayout;
    auto *folder = new KUrlRequester;
    folder->setObjectName(QStringLiteral("kcfg_RemoteDriveMountFolder"));
    folder->setMode(KFile::Directory | KFile::LocalOnly);
    folder->setPlaceholderText(RemoteMounts::mountRoot());
    folder->setToolTip(i18nc("@info:tooltip", "Each connection is mounted in a folder named after it inside this folder"));
    folderForm->addRow(i18nc("@label:chooser", "Mount in:"), folder);
    folderLayout->addLayout(folderForm);
    auto *readOnly = checkBox(QStringLiteral("RemoteDriveReadOnly"), i18nc("@option:check", "Mount read-only, so applications can't change files"));
    readOnly->setToolTip(i18nc("@info:tooltip", "Mount Options… can still make a connection writable"));
    folderLayout->addWidget(readOnly);
    auto *folderStatus = statusLabel(QStringLiteral("remoteDrivesFolderStatus"));
    folderLayout->addWidget(folderStatus);
    auto *folderNote = new QLabel(i18nc("@info",
                                        "KIO FUSE chooses its own folder and can't mount read-only, so these settings apply to sshfs, davfs2 "
                                        "and CIFS. A connection's own folder in Mount Options… is used instead."));
    folderNote->setWordWrap(true);
    folderLayout->addWidget(folderNote);
    layout->addWidget(folderGroup);

    auto *automaticGroup = new StatusGroup(i18nc("@title:group", "Automatic Mounting"));
    automaticGroup->setObjectName(QStringLiteral("remoteDrivesAutomaticGroup"));
    auto *automaticLayout = new QVBoxLayout(automaticGroup);
    auto *atLogin = checkBox(QStringLiteral("RemoteDriveMountAtLogin"),
                             i18nc("@option:check", "Start Plasma Opus in the system tray at login to mount the connections chosen to mount at startup"));
    atLogin->setToolTip(i18nc("@info:tooltip", "Adds Plasma Opus to Plasma's Autostart settings, without a window"));
    automaticLayout->addWidget(atLogin);
    auto *onWorkspace = checkBox(QStringLiteral("RemoteDriveMountOnWorkspace"),
                                 i18nc("@option:check", "Mount the connections holding a workspace's locations when it is activated"));
    onWorkspace->setToolTip(i18nc("@info:tooltip",
                                  "Mounts each saved connection that holds a Favorite or Place assigned to the workspace, or the folder it is "
                                  "mounted on, when the workspace is activated or Plasma Opus starts in it"));
    automaticLayout->addWidget(onWorkspace);
    auto *unmountOnExit =
        checkBox(QStringLiteral("RemoteDriveUnmountOnExit"), i18nc("@option:check", "Unmount sshfs, davfs2 and CIFS mounts when Plasma Opus quits"));
    unmountOnExit->setToolTip(i18nc("@info:tooltip", "When cleared, mounts stay until you unmount them, and Plasma Opus takes them over when it starts again"));
    automaticLayout->addWidget(unmountOnExit);
    auto *automaticStatus = statusLabel(QStringLiteral("remoteDrivesAutomaticStatus"));
    automaticLayout->addWidget(automaticStatus);
    auto *autostart = actionButton(QStringLiteral("openAutostartSettings"), i18nc("@action:button", "Open Autostart Settings…"));
    autostart->setIcon(QIcon::fromTheme(QStringLiteral("preferences-system-login")));
    autostart->setToolTip(i18nc("@info:tooltip", "Review the applications Plasma starts at login"));
    automaticLayout->addLayout(buttonRow({autostart}));
    auto *message = messageWidget(QStringLiteral("remoteDrivesMessage"));
    automaticLayout->addWidget(message);
    layout->addWidget(automaticGroup);
    layout->addStretch();

    const auto refreshBackends = [combos, backendsStatus] {
        QStringList problems;
        bool fstab = false;
        for (const auto &[combo, protocol] : combos) {
            const QList<Backend> available = RemoteMounts::backends(protocol);
            for (int index = 0; index < available.size() && index < combo->count(); ++index) {
                const QString reason = RemoteMounts::unavailableReason(available.at(index));
                combo->setItemText(index,
                                   reason.isEmpty()
                                       ? RemoteMounts::name(available.at(index))
                                       : i18nc("@item:inlistbox %1 is a mount backend", "%1 (not installed)", RemoteMounts::name(available.at(index))));
                combo->setItemData(index, reason, Qt::ToolTipRole);
            }
            const Backend chosen = available.value(combo->currentIndex(), Backend::KioFuse);
            const QString reason = RemoteMounts::unavailableReason(chosen);
            if (!reason.isEmpty() && !problems.contains(reason)) {
                problems.append(reason);
            }
            fstab = fstab || chosen == Backend::Davfs2 || chosen == Backend::Cifs;
        }
        if (fstab) {
            problems.append(i18nc("@info",
                                  "davfs2 and CIFS mount only the connections an administrator adds to /etc/fstab; Mount Options… shows the "
                                  "line to add."));
        }
        backendsStatus->setText(problems.isEmpty() ? i18nc("@info", "The chosen backends are installed.") : problems.join(QLatin1Char(' ')));
    };
    const auto refreshFolder = [folder, folderStatus] {
        const QString chosen = folder->url().isLocalFile() ? folder->url().toLocalFile() : QString();
        if (folder->url().isEmpty()) {
            folderStatus->setText(i18nc("@info %1 is a folder",
                                        "Mounts go in %1, a private folder that only you can open and that is emptied when you log out.",
                                        QDir::toNativeSeparators(RemoteMounts::mountRoot())));
        } else if (chosen.isEmpty() || !QDir::isAbsolutePath(chosen)) {
            folderStatus->setText(
                i18nc("@info %1 is a folder", "Choose a local folder. Until then, mounts go in %1.", QDir::toNativeSeparators(RemoteMounts::mountRoot())));
        } else {
            folderStatus->setText(i18nc("@info %1 is a folder",
                                        "Mounts go in %1, which is created if needed. Other users can open them if the folder's permissions "
                                        "allow it. Mounts already in place stay where they are.",
                                        QDir::toNativeSeparators(QDir::cleanPath(chosen))));
        }
    };
    const auto refreshAutomatic = [atLogin, unmountOnExit, automaticStatus] {
        const KConfigGroup options = KSharedConfig::openConfig()->group(QStringLiteral("RemoteMounts"));
        const QList<RemoteProfiles::Profile> profiles = RemoteProfiles::load(KSharedConfig::openConfig()->group(QStringLiteral("RemoteProfiles")));
        const qsizetype atStartup = std::count_if(profiles.cbegin(), profiles.cend(), [&options](const RemoteProfiles::Profile &profile) {
            return RemoteMounts::loadOptions(options, profile).atStartup;
        });
        QStringList lines;
        lines.append(
            atStartup == 0
                ? i18nc("@info",
                        "No saved connection mounts at startup. Choose Mount when Plasma Opus starts in its Mount Options… "
                        "in Go › Remote Connections.")
                : i18ncp("@info", "One saved connection mounts when Plasma Opus starts.", "%1 saved connections mount when Plasma Opus starts.", atStartup));
        if (atLogin->isChecked()) {
            lines.append(RemoteMounts::mountsAtLogin() ? i18nc("@info", "Plasma Opus starts at login, in the system tray.")
                                                       : i18nc("@info", "Plasma Opus will start at login once you apply this."));
        } else if (CloudSync::startsAtLogin()) {
            lines.append(i18nc("@info", "Plasma Opus already starts at login for cloud sync, so these connections are mounted then too."));
        }
        if (!unmountOnExit->isChecked()) {
            lines.append(i18nc("@info",
                               "sshfs, davfs2 and CIFS mounts started from now on stay after Plasma Opus quits, until you unmount them in Go "
                               "› Remote Connections or log out."));
        }
        lines.append(i18nc("@info", "KIO FUSE mounts stay until KIO FUSE stops, whichever you choose."));
        automaticStatus->setText(lines.join(QLatin1Char('\n')));
    };
    backendsGroup->refresh = refreshBackends;
    folderGroup->refresh = refreshFolder;
    // Connections may have been chosen to mount at startup while the page was hidden.
    automaticGroup->refresh = refreshAutomatic;
    for (const auto &[combo, protocol] : std::as_const(combos)) {
        connect(combo, &QComboBox::currentIndexChanged, page, refreshBackends);
    }
    connect(folder, &KUrlRequester::textChanged, page, refreshFolder);
    connect(atLogin, &QCheckBox::toggled, page, refreshAutomatic);
    connect(unmountOnExit, &QCheckBox::toggled, page, refreshAutomatic);
    // Applying writes the autostart entry that the status reports, after this dialog's own handlers.
    connect(this, &KConfigDialog::settingsChanged, page, [page, refreshAutomatic] {
        QTimer::singleShot(0, page, refreshAutomatic);
    });
    // Defaults and Reset change the widgets without user input.
    connect(this, &KConfigDialog::widgetModified, page, [refreshBackends, refreshFolder, refreshAutomatic] {
        refreshBackends();
        refreshFolder();
        refreshAutomatic();
    });
    connect(autostart, &QPushButton::clicked, page, [message] {
        openSettingsModule(QStringLiteral("kcm_autostart"), i18nc("@info", "Plasma's Autostart settings are not installed."), message);
    });
    refreshBackends();
    refreshFolder();
    refreshAutomatic();
    return page;
}

QWidget *SettingsDialog::createSyncIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("syncIntegrationPage"));
    auto *layout = new QVBoxLayout(page);
    QObject *owner = serviceOwner(parentWidget());
    CloudSync::Scheduler *scheduler = owner ? owner->findChild<CloudSync::Scheduler *>() : nullptr;

    auto *pairsGroup = new StatusGroup(i18nc("@title:group", "Cloud Sync Pairs"));
    pairsGroup->setObjectName(QStringLiteral("cloudSyncPairsGroup"));
    auto *pairsLayout = new QVBoxLayout(pairsGroup);
    if (scheduler) {
        RcloneMounts *rclone = owner->findChild<RcloneMounts *>();
        if (!rclone) {
            // Lists the remotes offered by Add… and Edit… without mounting anything.
            rclone = new RcloneMounts(page);
        }
        pairsLayout->addWidget(new CloudSyncPairsWidget(scheduler, KSharedConfig::openConfig(), rclone), 1);
    } else {
        auto *unavailable = new QLabel(i18nc("@info", "Cloud sync pairs can be managed only from a Plasma Opus window."));
        unavailable->setWordWrap(true);
        pairsLayout->addWidget(unavailable);
    }
    auto *pairsNote = new QLabel(i18nc("@info",
                                       "Each pair has its own mode, filters, deletion handling and conflict choice; choose Edit… to change them. "
                                       "Changes to pairs take effect immediately, even if Preferences is cancelled, as in Tools › Cloud Sync…. "
                                       "Passwords are never saved with a pair."));
    pairsNote->setWordWrap(true);
    pairsLayout->addWidget(pairsNote);
    layout->addWidget(pairsGroup, 1);

    auto *backgroundGroup = new StatusGroup(i18nc("@title:group", "Background Synchronization"));
    backgroundGroup->setObjectName(QStringLiteral("cloudSyncBackgroundGroup"));
    auto *backgroundLayout = new QVBoxLayout(backgroundGroup);
    auto *atLogin = checkBox(QStringLiteral("CloudSyncAtLogin"),
                             i18nc("@option:check", "Start Plasma Opus in the system tray at login to synchronize pairs in the background"));
    atLogin->setToolTip(i18nc("@info:tooltip", "Adds Plasma Opus to Plasma's Autostart settings, without a window"));
    backgroundLayout->addWidget(atLogin);
    auto *metered = checkBox(QStringLiteral("CloudSyncPauseOnMetered"), i18nc("@option:check", "Pause background synchronization on metered connections"));
    metered->setToolTip(i18nc("@info:tooltip", "Sync Now and Review… still run on metered connections"));
    backgroundLayout->addWidget(metered);
    auto *intervalForm = new QFormLayout;
    auto *interval = new QSpinBox;
    interval->setObjectName(QStringLiteral("kcfg_CloudSyncCheckInterval"));
    interval->setRange(1, 24 * 60);
    interval->setSuffix(i18nc("@item:valuesuffix", " minutes"));
    interval->setToolTip(i18nc("@info:tooltip", "Pairs that use the default interval are checked this often. A pair can have its own interval in Edit…"));
    intervalForm->addRow(i18nc("@label:spinbox", "Check remotes every:"), interval);
    backgroundLayout->addLayout(intervalForm);
    auto *backgroundStatus = statusLabel(QStringLiteral("cloudSyncBackgroundStatus"));
    backgroundLayout->addWidget(backgroundStatus);
    auto *autostart = actionButton(QStringLiteral("openCloudSyncAutostartSettings"), i18nc("@action:button", "Open Autostart Settings…"));
    autostart->setIcon(QIcon::fromTheme(QStringLiteral("preferences-system-login")));
    autostart->setToolTip(i18nc("@info:tooltip", "Review the applications Plasma starts at login"));
    backgroundLayout->addLayout(buttonRow({autostart}));
    auto *message = messageWidget(QStringLiteral("syncSettingsMessage"));
    backgroundLayout->addWidget(message);
    layout->addWidget(backgroundGroup);

    auto *rsyncGroup = new StatusGroup(i18nc("@title:group", "rsync Backend"));
    rsyncGroup->setObjectName(QStringLiteral("rsyncBackendGroup"));
    auto *rsyncLayout = new QVBoxLayout(rsyncGroup);
    auto *rsyncEnabled = checkBox(QStringLiteral("RsyncEnabled"), i18nc("@option:check", "Offer rsync for folder synchronization and SSH folders"));
    rsyncEnabled->setToolTip(i18nc("@info:tooltip",
                                   "Offers rsync under Synchronize with in Tools › Compare › Compare and Synchronize Folders…. Folders on SSH hosts "
                                   "can be compared only with rsync."));
    rsyncLayout->addWidget(rsyncEnabled);
    auto *rsyncSettings = new QWidget;
    rsyncSettings->setObjectName(QStringLiteral("rsyncBackendSettings"));
    auto *rsyncSettingsLayout = new QVBoxLayout(rsyncSettings);
    rsyncSettingsLayout->setContentsMargins(0, 0, 0, 0);
    auto *forLocal = checkBox(QStringLiteral("RsyncForLocalFolders"), i18nc("@option:check", "Synchronize local folders with rsync by default"));
    forLocal->setToolTip(i18nc("@info:tooltip", "Otherwise local folders start with Plasma Opus's built-in synchronization"));
    rsyncSettingsLayout->addWidget(forLocal);
    auto *rsyncForm = new QFormLayout;
    auto *profile = new FolderSyncProfileCombo;
    profile->setObjectName(QStringLiteral("kcfg_RsyncProfile"));
    profile->setToolTip(i18nc("@info:tooltip", "Loads this profile's filters and comparison choices when the dialog starts with rsync"));
    rsyncForm->addRow(i18nc("@label:listbox", "Comparison profile:"), profile);
    rsyncForm->addRow(i18nc("@label:listbox", "Copy policy:"),
                      comboBox(QStringLiteral("RsyncCopyPolicy"),
                               {i18nc("@item:inlistbox", "Copy all eligible files"),
                                i18nc("@item:inlistbox", "Skip existing files"),
                                i18nc("@item:inlistbox", "Only replace older files")}));
    rsyncSettingsLayout->addLayout(rsyncForm);
    auto *deletions =
        checkBox(QStringLiteral("RsyncAllowDeletions"), i18nc("@option:check", "Allow rsync to delete files that are missing from the other folder"));
    deletions->setToolTip(i18nc("@info:tooltip", "When cleared, the dialog doesn't offer deletions with rsync and refuses plans that include them"));
    rsyncSettingsLayout->addWidget(deletions);
    rsyncLayout->addWidget(rsyncSettings);
    auto *rsyncStatus = statusLabel(QStringLiteral("rsyncBackendStatus"));
    rsyncLayout->addWidget(rsyncStatus);
    auto *rsyncNote = new QLabel(i18nc("@info",
                                       "rsync always checks the plan with a dry run and asks for confirmation before it changes files. Save "
                                       "comparison profiles in Tools › Compare › Compare and Synchronize Folders…; the copy speed limit in Tools › "
                                       "Folder Sync also applies to rsync. Cloud sync pairs don't use rsync."));
    rsyncNote->setObjectName(QStringLiteral("rsyncBackendNote"));
    rsyncNote->setWordWrap(true);
    rsyncLayout->addWidget(rsyncNote);
    layout->addWidget(rsyncGroup);

    const auto refreshRsync = [rsyncEnabled, rsyncSettings, profile, deletions, rsyncStatus] {
        rsyncSettings->setEnabled(rsyncEnabled->isChecked());
        QStringList lines;
        if (!rsyncEnabled->isChecked()) {
            lines.append(i18nc("@info", "Folders on SSH hosts can't be compared while rsync is turned off."));
        } else if (RsyncSync::program().isEmpty()) {
            lines.append(i18nc("@info", "rsync is not installed. Install it from your distribution to use it."));
        } else {
            lines.append(i18nc("@info", "rsync is installed."));
        }
        if (rsyncEnabled->isChecked() && profile->isUnavailable()) {
            lines.append(i18nc("@info", "The chosen comparison profile no longer exists, so the dialog starts without one."));
        }
        if (rsyncEnabled->isChecked() && deletions->isChecked()) {
            lines.append(i18nc("@info", "Deletions with rsync are permanent; they don't go to the trash."));
        }
        rsyncStatus->setText(lines.join(QLatin1Char('\n')));
    };
    // Profiles may have been saved or deleted while the page was hidden.
    rsyncGroup->refresh = [profile, refreshRsync] {
        profile->reload();
        refreshRsync();
    };
    connect(rsyncEnabled, &QCheckBox::toggled, page, refreshRsync);
    connect(deletions, &QCheckBox::toggled, page, refreshRsync);
    connect(profile, &FolderSyncProfileCombo::profileIdChanged, page, refreshRsync);
    connect(this, &KConfigDialog::widgetModified, page, refreshRsync);
    refreshRsync();

    QPointer<CloudSync::Scheduler> pairs(scheduler);
    const auto refreshBackground = [atLogin, metered, interval, backgroundStatus, pairs] {
        QStringList lines;
        if (atLogin->isChecked()) {
            lines.append(CloudSync::startsAtLogin() ? i18nc("@info", "Plasma Opus starts at login, in the system tray.")
                                                    : i18nc("@info", "Plasma Opus will start at login once you apply this."));
        } else if (RemoteMounts::mountsAtLogin()) {
            lines.append(i18nc("@info", "Plasma Opus already starts at login to mount remote drives, so pairs are synchronized then too."));
        } else {
            lines.append(i18nc("@info", "Pairs are synchronized in the background only while Plasma Opus is running."));
        }
        if (metered->isChecked()) {
            const std::optional<bool> meteredNow = CloudSync::isConnectionMetered();
            if (!meteredNow) {
                lines.append(i18nc("@info", "This system doesn't report whether the connection is metered, so background runs aren't paused."));
            } else if (*meteredNow) {
                lines.append(i18nc("@info", "The connection is metered now, so background runs wait."));
            }
        }
        if (pairs) {
            const QList<CloudSync::Pair> list = pairs->pairs();
            const qsizetype usingDefault = std::count_if(list.cbegin(), list.cend(), [](const CloudSync::Pair &pair) {
                return pair.useDefaultInterval;
            });
            const QString every = i18ncp("@info", "every minute", "every %1 minutes", interval->value());
            if (list.isEmpty()) {
                lines.append(
                    i18nc("@info %1 is an interval such as every 15 minutes", "New pairs are checked %1 unless you choose their own interval.", every));
            } else if (usingDefault == 0) {
                lines.append(i18nc("@info", "No pair uses the default interval. Choose Edit… to change a pair's interval."));
            } else {
                lines.append(
                    i18ncp("@info %2 is an interval such as every 15 minutes", "One pair is checked %2.", "%1 pairs are checked %2.", usingDefault, every));
            }
        }
        lines.append(i18nc("@info", "Network folders, online accounts and rclone remotes don't report changes, so each pair is checked on its interval."));
        backgroundStatus->setText(lines.join(QLatin1Char('\n')));
    };
    backgroundGroup->refresh = refreshBackground;
    connect(atLogin, &QCheckBox::toggled, page, refreshBackground);
    connect(metered, &QCheckBox::toggled, page, refreshBackground);
    connect(interval, &QSpinBox::valueChanged, page, refreshBackground);
    if (scheduler) {
        connect(scheduler, &CloudSync::Scheduler::statusChanged, page, refreshBackground);
    }
    // Applying writes the autostart entry that the status reports, after this dialog's own handlers.
    connect(this, &KConfigDialog::settingsChanged, page, [page, refreshBackground] {
        QTimer::singleShot(0, page, refreshBackground);
    });
    connect(this, &KConfigDialog::widgetModified, page, refreshBackground);
    connect(autostart, &QPushButton::clicked, page, [message] {
        openSettingsModule(QStringLiteral("kcm_autostart"), i18nc("@info", "Plasma's Autostart settings are not installed."), message);
    });
    refreshBackground();
    return page;
}

QWidget *SettingsDialog::createNextcloudIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("nextcloudIntegrationPage"));
    auto *layout = new QVBoxLayout(page);

    auto *accountsGroup = new StatusGroup(i18nc("@title:group", "Accounts"));
    accountsGroup->setObjectName(QStringLiteral("nextcloudAccountsGroup"));
    auto *accountsLayout = new QVBoxLayout(accountsGroup);
    auto *accountsStatus = statusLabel(QStringLiteral("nextcloudAccountsStatus"));
    accountsLayout->addWidget(accountsStatus);
    auto *manage = actionButton(QStringLiteral("manageNextcloudAccounts"), i18nc("@action:button", "Manage Nextcloud Accounts…"));
    manage->setIcon(SymbolicIcon::fromTheme(QStringLiteral("configure")));
    manage->setToolTip(i18nc("@info:tooltip", "Add, edit, sign in to or remove the Nextcloud accounts of Plasma Opus, as in Go › Nextcloud"));
    auto *onlineAccounts = actionButton(QStringLiteral("nextcloudShowOnlineAccounts"), i18nc("@action:button", "Go to KDE Plasma › Online Accounts"));
    onlineAccounts->setToolTip(i18nc("@info:tooltip", "Choose whether the Nextcloud accounts of KDE Online Accounts are listed too"));
    accountsLayout->addLayout(buttonRow({manage, onlineAccounts}));
    auto *accountsNote = new QLabel(i18nc("@info",
                                          "Plasma Opus keeps the server and user of each account in its configuration, and app passwords "
                                          "only in KDE's password server, never in its configuration or in addresses."));
    accountsNote->setWordWrap(true);
    accountsLayout->addWidget(accountsNote);
    layout->addWidget(accountsGroup);

    auto *browsingGroup = new StatusGroup(i18nc("@title:group", "Browsing and Previews"));
    browsingGroup->setObjectName(QStringLiteral("nextcloudBrowsingGroup"));
    auto *browsingLayout = new QVBoxLayout(browsingGroup);
    auto *serverPreviews =
        checkBox(QStringLiteral("NextcloudServerPreviews"), i18nc("@option:check", "Show the server's previews of Nextcloud files in the preview panel"));
    serverPreviews->setToolTip(i18nc("@info:tooltip",
                                     "The server makes previews of images, documents and videos without sending the whole file. When "
                                     "cleared, the preview panel downloads files to preview them, as in other remote folders."));
    browsingLayout->addWidget(serverPreviews);
    auto *permissions =
        checkBox(QStringLiteral("NextcloudCheckPermissions"), i18nc("@option:check", "Disable the actions a folder's permissions on the server don't allow"));
    permissions->setToolTip(i18nc("@info:tooltip",
                                  "Reads the permissions of the folders open in the panes, such as of folders shared read-only. When "
                                  "cleared, actions stay enabled and the server refuses what it doesn't allow."));
    browsingLayout->addWidget(permissions);
    auto *thumbnailsStatus = statusLabel(QStringLiteral("nextcloudThumbnailsStatus"));
    browsingLayout->addWidget(thumbnailsStatus);
    auto *showPreviews = actionButton(QStringLiteral("nextcloudShowPreviewSettings"), i18nc("@action:button", "Go to Interface › Previews"));
    browsingLayout->addLayout(buttonRow({showPreviews}));
    layout->addWidget(browsingGroup);

    auto *metadataGroup = new QGroupBox(i18nc("@title:group", "Metadata and Search"));
    metadataGroup->setObjectName(QStringLiteral("nextcloudMetadataGroup"));
    auto *metadataLayout = new QVBoxLayout(metadataGroup);
    auto *serverMetadata =
        checkBox(QStringLiteral("NextcloudServerMetadata"), i18nc("@option:check", "Show the server's metadata of Nextcloud files in the information panel"));
    serverMetadata->setToolTip(i18nc("@info:tooltip",
                                     "Owner, sharing, favourite, server tags and photo details. When cleared, the information panel "
                                     "shows only what any remote folder offers."));
    metadataLayout->addWidget(serverMetadata);
    auto *favoritesAndTags =
        checkBox(QStringLiteral("NextcloudFavoritesAndTags"), i18nc("@option:check", "Offer favourites and tags in the context menu of Nextcloud files"));
    favoritesAndTags->setToolTip(i18nc("@info:tooltip", "Search and Organize lists favourites and tags either way"));
    metadataLayout->addWidget(favoritesAndTags);
    auto *metadataForm = new QFormLayout;
    auto *maxAge = new QSpinBox;
    maxAge->setObjectName(QStringLiteral("kcfg_NextcloudMetadataMaxAge"));
    maxAge->setRange(10, 3600);
    maxAge->setSingleStep(10);
    maxAge->setSuffix(i18nc("@item:valuesuffix", " seconds"));
    maxAge->setToolTip(i18nc("@info:tooltip", "Selecting a file again within this time shows the metadata already read instead of asking the server"));
    metadataForm->addRow(i18nc("@label:spinbox", "Read metadata again after:"), maxAge);
    auto *resultLimit = new QSpinBox;
    resultLimit->setObjectName(QStringLiteral("kcfg_NextcloudResultLimit"));
    resultLimit->setRange(50, 5000);
    resultLimit->setSingleStep(50);
    resultLimit->setSuffix(i18nc("@item:valuesuffix", " results"));
    resultLimit->setToolTip(
        i18nc("@info:tooltip", "Search and Organize asks the server for at most this many files at once; refine the search to find others"));
    metadataForm->addRow(i18nc("@label:spinbox", "Search and Organize lists at most:"), resultLimit);
    metadataLayout->addLayout(metadataForm);
    layout->addWidget(metadataGroup);

    auto *sharingGroup = new StatusGroup(i18nc("@title:group", "Sharing"));
    sharingGroup->setObjectName(QStringLiteral("nextcloudSharingGroup"));
    auto *sharingLayout = new QVBoxLayout(sharingGroup);
    auto *shares = checkBox(QStringLiteral("NextcloudShares"), i18nc("@option:check", "Offer Nextcloud shares in Go › Nextcloud and the context menu"));
    shares->setToolTip(i18nc("@info:tooltip", "Share files with users, groups and public links, and change or revoke the shares"));
    sharingLayout->addWidget(shares);
    auto *sharingForm = new QFormLayout;
    auto *linkExpiry = new QSpinBox;
    linkExpiry->setObjectName(QStringLiteral("kcfg_NextcloudLinkExpiryDays"));
    linkExpiry->setRange(0, 3650);
    linkExpiry->setSpecialValueText(i18nc("@item:inrange link expiration", "Never"));
    linkExpiry->setSuffix(i18nc("@item:valuesuffix", " days"));
    linkExpiry->setToolTip(i18nc("@info:tooltip",
                                 "The expiration date new public links start with; it can be changed before the link is created. A "
                                 "server that enforces an earlier expiration date uses that instead."));
    sharingForm->addRow(i18nc("@label:spinbox", "New public links expire after:"), linkExpiry);
    sharingLayout->addLayout(sharingForm);
    auto *sharingStatus = statusLabel(QStringLiteral("nextcloudSharingStatus"));
    sharingLayout->addWidget(sharingStatus);
    layout->addWidget(sharingGroup);

    auto *desktopGroup = new StatusGroup(i18nc("@title:group", "Desktop Client"));
    desktopGroup->setObjectName(QStringLiteral("nextcloudDesktopGroup"));
    auto *desktopLayout = new QVBoxLayout(desktopGroup);
    auto *desktopMenu = checkBox(QStringLiteral("NextcloudDesktopClientMenu"),
                                 i18nc("@option:check", "Offer the folders the Nextcloud desktop client synchronizes in Go › Nextcloud"));
    desktopMenu->setToolTip(i18nc("@info:tooltip", "Plasma Opus only reads the desktop client's configuration; it never changes it"));
    desktopLayout->addWidget(desktopMenu);
    auto *desktopStatus =
        checkBox(QStringLiteral("NextcloudDesktopStatus"), i18nc("@option:check", "Ask the desktop client for the synchronization status of its folders"));
    desktopStatus->setToolTip(i18nc("@info:tooltip", "Asked through the local socket of the running client when Go › Nextcloud opens"));
    desktopLayout->addWidget(desktopStatus);
    auto *clientStatus = statusLabel(QStringLiteral("nextcloudDesktopStatus"));
    desktopLayout->addWidget(clientStatus);
    layout->addWidget(desktopGroup);

    auto *photosGroup = new QGroupBox(i18nc("@title:group", "Photos"));
    photosGroup->setObjectName(QStringLiteral("nextcloudPhotosGroup"));
    auto *photosLayout = new QVBoxLayout(photosGroup);
    auto *photosAlbums = checkBox(QStringLiteral("NextcloudPhotosShowAlbums"), i18nc("@option:check", "Show your albums"));
    auto *photosShared = checkBox(QStringLiteral("NextcloudPhotosShowSharedAlbums"), i18nc("@option:check", "Show albums shared with you"));
    auto *photosPlaces = checkBox(QStringLiteral("NextcloudPhotosShowPlaces"), i18nc("@option:check", "Show places"));
    photosAlbums->setToolTip(i18nc("@info:tooltip", "Listed in the Photos window and in Add to Nextcloud Album; New Album needs them"));
    photosShared->setToolTip(i18nc("@info:tooltip", "Listed in the Photos window and, when they accept photos, in Add to Nextcloud Album"));
    photosPlaces->setToolTip(i18nc("@info:tooltip", "The groups of photos the server made by where they were taken, listed in the Photos window"));
    photosLayout->addWidget(photosAlbums);
    photosLayout->addWidget(photosShared);
    photosLayout->addWidget(photosPlaces);
    auto *photosForm = new QFormLayout;
    auto *photosGrouping = comboBox(QStringLiteral("NextcloudPhotosGrouping"),
                                    {i18nc("@item:inlistbox grouping", "As last chosen in the window"),
                                     i18nc("@item:inlistbox grouping", "No groups"),
                                     i18nc("@item:inlistbox grouping", "Month taken"),
                                     i18nc("@item:inlistbox grouping", "Place")});
    photosGrouping->setToolTip(i18nc("@info:tooltip", "How the Photos window groups photos when it opens; Group by in the window changes it for a while"));
    photosForm->addRow(i18nc("@label:listbox", "Group photos by:"), photosGrouping);
    photosLayout->addLayout(photosForm);
    auto *photosConfirm =
        checkBox(QStringLiteral("NextcloudPhotosConfirmChanges"), i18nc("@option:check", "Ask before adding photos to or removing them from your albums"));
    photosConfirm->setToolTip(i18nc("@info:tooltip",
                                    "Changes to albums shared with others are always confirmed, because everyone the album is shared "
                                    "with sees them. Removing a photo from an album never deletes the file."));
    photosLayout->addWidget(photosConfirm);
    auto *photosStatus = statusLabel(QStringLiteral("nextcloudPhotosStatus"));
    photosLayout->addWidget(photosStatus);
    layout->addWidget(photosGroup);
    layout->addStretch();

    const auto refreshAccounts = [this, accountsStatus, onlineAccounts] {
        QStringList lines;
        if (const QString reason = RemoteProfiles::unavailableReason(RemoteProfiles::Protocol::WebDavs); !reason.isEmpty()) {
            lines.append(reason);
        }
        QString error;
        const QList<NextcloudAccounts::Account> saved = NextcloudAccounts::load(KSharedConfig::openConfig()->group(NextcloudAccounts::groupName()), &error);
        if (!error.isEmpty()) {
            lines.append(error);
        }
        lines.append(saved.isEmpty()
                         ? i18nc("@info", "No Nextcloud account is saved in Plasma Opus.")
                         : i18ncp("@info", "One Nextcloud account is saved in Plasma Opus.", "%1 Nextcloud accounts are saved in Plasma Opus.", saved.size()));
        const auto *online = findChild<QCheckBox *>(QStringLiteral("kcfg_OnlineAccountsEnabled"));
        const bool onlineEnabled = !online || online->isChecked();
        lines.append(onlineEnabled
                         ? i18nc("@info", "Nextcloud accounts of KDE Online Accounts are listed too, unless they are cleared on the Online Accounts tab.")
                         : i18nc("@info", "KDE Online Accounts are not read, so only the Nextcloud accounts saved in Plasma Opus are listed."));
        accountsStatus->setText(lines.join(QLatin1Char('\n')));
        onlineAccounts->setEnabled(online != nullptr);
    };
    const auto refreshBrowsing = [this, thumbnailsStatus] {
        const auto *remotePreviews = findChild<QCheckBox *>(QStringLiteral("kcfg_ShowRemotePreviews"));
        thumbnailsStatus->setText(
            !remotePreviews || remotePreviews->isChecked()
                ? i18nc("@info", "Folder views show thumbnails of Nextcloud files, as Show previews in remote folders is checked in Interface › Previews.")
                : i18nc("@info", "Folder views show no thumbnails of Nextcloud files, as Show previews in remote folders is cleared in Interface › Previews."));
    };
    explainUnavailable(maxAge, i18nc("@info:tooltip", "Available when Show the server's metadata of Nextcloud files is on"));
    const auto refreshMetadata = [serverMetadata, maxAge] {
        maxAge->setEnabled(serverMetadata->isChecked());
    };
    explainUnavailable(linkExpiry, i18nc("@info:tooltip", "Available when Offer Nextcloud shares is on"));
    const auto refreshSharing = [this, shares, linkExpiry, sharingStatus] {
        linkExpiry->setEnabled(shares->isChecked());
        const auto *email = findChild<QCheckBox *>(QStringLiteral("kcfg_SendByEmail"));
        if (!shares->isChecked()) {
            sharingStatus->setText(i18nc("@info", "Shares made on the server or in the web interface stay as they are."));
        } else if (!email || email->isChecked()) {
            sharingStatus->setText(i18nc("@info", "Links can also be sent by email, as Applications › Mail allows."));
        } else {
            sharingStatus->setText(i18nc("@info", "Links can't be sent by email, as Send by Email is turned off in Applications › Mail."));
        }
    };
    explainUnavailable(desktopStatus, i18nc("@info:tooltip", "Available when Offer the folders the Nextcloud desktop client synchronizes is on"));
    const auto refreshDesktop = [desktopMenu, desktopStatus, clientStatus] {
        desktopStatus->setEnabled(desktopMenu->isChecked());
        const NextcloudDesktop::Configuration configuration = NextcloudDesktop::readConfiguration(NextcloudDesktop::defaultConfigurationPath());
        const bool installed = NextcloudMenu::desktopClientService();
        QString text;
        if (!configuration.exists && !installed) {
            text = i18nc("@info", "The Nextcloud desktop client is not installed, so Go › Nextcloud doesn't offer it.");
        } else if (!configuration.error.isEmpty()) {
            text = configuration.error;
        } else if (!configuration.exists) {
            text = i18nc("@info", "The Nextcloud desktop client is installed but has no account yet.");
        } else {
            text = i18ncp("@info",
                          "The Nextcloud desktop client synchronizes one folder.",
                          "The Nextcloud desktop client synchronizes %1 folders.",
                          configuration.folders.size());
        }
        clientStatus->setText(text);
    };
    const auto refreshPhotos = [photosAlbums, photosShared, photosPlaces, photosGrouping, photosConfirm, photosStatus] {
        const bool anyAlbums = photosAlbums->isChecked() || photosShared->isChecked();
        const bool any = anyAlbums || photosPlaces->isChecked();
        photosGrouping->setEnabled(any);
        photosConfirm->setEnabled(anyAlbums);
        if (!any) {
            photosStatus->setText(i18nc("@info", "Go › Nextcloud doesn't offer Photos, and the context menu doesn't offer Add to Nextcloud Album."));
        } else if (!anyAlbums) {
            photosStatus->setText(i18nc("@info", "The context menu doesn't offer Add to Nextcloud Album, as no albums are shown."));
        } else {
            photosStatus->clear();
        }
        photosStatus->setVisible(!photosStatus->text().isEmpty());
    };
    accountsGroup->refresh = refreshAccounts;
    browsingGroup->refresh = refreshBrowsing;
    sharingGroup->refresh = refreshSharing;
    desktopGroup->refresh = refreshDesktop;
    connect(serverMetadata, &QCheckBox::toggled, page, refreshMetadata);
    connect(shares, &QCheckBox::toggled, page, refreshSharing);
    connect(desktopMenu, &QCheckBox::toggled, desktopStatus, &QWidget::setEnabled);
    for (QCheckBox *kind : {photosAlbums, photosShared, photosPlaces}) {
        connect(kind, &QCheckBox::toggled, page, refreshPhotos);
    }
    // Defaults and Reset change the widgets without user input, and other tabs change Online Accounts, previews and mail.
    connect(this, &KConfigDialog::widgetModified, page, [refreshAccounts, refreshBrowsing, refreshMetadata, refreshSharing, refreshPhotos] {
        refreshAccounts();
        refreshBrowsing();
        refreshMetadata();
        refreshSharing();
        refreshPhotos();
    });
    connect(manage, &QPushButton::clicked, page, [this, page, refreshAccounts] {
        auto *window = qobject_cast<KXmlGuiWindow *>(parentWidget());
        QAction *action = window ? window->actionCollection()->action(QStringLiteral("manage_nextcloud_accounts")) : nullptr;
        if (!action) {
            return;
        }
        action->trigger();
        // The dialog is the main window's, so that it stays open after Preferences closes.
        const QList<NextcloudAccountsDialog *> dialogs = window->findChildren<NextcloudAccountsDialog *>(Qt::FindDirectChildrenOnly);
        if (!dialogs.isEmpty()) {
            connect(dialogs.last(), &NextcloudAccountsDialog::accountsChanged, page, refreshAccounts);
        }
    });
    connect(onlineAccounts, &QPushButton::clicked, page, [this] {
        setCurrentPage(m_plasmaPage);
        m_plasmaTabs->setCurrentWidget(findChild<QWidget *>(QStringLiteral("onlineAccountsIntegrationPage")));
    });
    connect(showPreviews, &QPushButton::clicked, page, [this] {
        setCurrentPage(m_toolbarPage);
        m_toolbarTabs->setCurrentWidget(findChild<QWidget *>(QStringLiteral("previewsPage")));
    });
    // The Manage button needs the main window's action.
    manage->setEnabled(qobject_cast<KXmlGuiWindow *>(parentWidget())
                       && qobject_cast<KXmlGuiWindow *>(parentWidget())->actionCollection()->action(QStringLiteral("manage_nextcloud_accounts")));
    refreshAccounts();
    refreshBrowsing();
    refreshMetadata();
    refreshSharing();
    refreshDesktop();
    refreshPhotos();

    auto *scroll = new QScrollArea;
    scroll->setObjectName(QStringLiteral("nextcloudIntegrationScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setWidget(page);
    return scroll;
}

QWidget *SettingsDialog::createTransfersIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("transfersIntegrationPage"));
    auto *layout = new QVBoxLayout(page);

    auto *transfersGroup = new StatusGroup(i18nc("@title:group", "rclone Transfers"));
    transfersGroup->setObjectName(QStringLiteral("cloudTransfersGroup"));
    auto *transfersLayout = new QVBoxLayout(transfersGroup);
    auto *transfersForm = new QFormLayout;
    auto *bandwidth = new QSpinBox;
    bandwidth->setObjectName(QStringLiteral("kcfg_CloudBandwidthLimitKiB"));
    bandwidth->setRange(0, 1024 * 1024);
    bandwidth->setSingleStep(128);
    bandwidth->setSpecialValueText(i18nc("@item:inrange", "No limit"));
    bandwidth->setSuffix(i18nc("@item:valuesuffix kibibytes per second", " KiB/s"));
    bandwidth->setToolTip(i18nc("@info:tooltip", "Limits uploads and downloads of each rclone mount and of each rclone sync run"));
    transfersForm->addRow(i18nc("@label:spinbox", "Bandwidth limit:"), bandwidth);
    auto *parallel = new QSpinBox;
    parallel->setObjectName(QStringLiteral("kcfg_CloudParallelTransfers"));
    parallel->setRange(1, 32);
    parallel->setToolTip(i18nc("@info:tooltip", "The number of files rclone uploads or downloads at once"));
    transfersForm->addRow(i18nc("@label:spinbox", "Parallel transfers:"), parallel);
    transfersLayout->addLayout(transfersForm);
    auto *transfersStatus = statusLabel(QStringLiteral("cloudTransfersStatus"));
    transfersLayout->addWidget(transfersStatus);
    layout->addWidget(transfersGroup);

    auto *cacheGroup = new StatusGroup(i18nc("@title:group", "rclone Cache"));
    cacheGroup->setObjectName(QStringLiteral("cloudCacheGroup"));
    auto *cacheLayout = new QVBoxLayout(cacheGroup);
    auto *cacheForm = new QFormLayout;
    auto *cacheSize = new QSpinBox;
    cacheSize->setObjectName(QStringLiteral("kcfg_CloudCacheSizeMiB"));
    cacheSize->setRange(0, 1024 * 1024);
    cacheSize->setSingleStep(256);
    cacheSize->setSpecialValueText(i18nc("@item:inrange", "Files being written only"));
    cacheSize->setSuffix(i18nc("@item:valuesuffix mebibytes", " MiB"));
    cacheSize->setToolTip(i18nc("@info:tooltip", "Keeps recently opened files of mounted remotes, so they open again without downloading"));
    cacheForm->addRow(i18nc("@label:spinbox", "Offline cache size:"), cacheSize);
    auto *cacheAge = new QSpinBox;
    cacheAge->setObjectName(QStringLiteral("kcfg_CloudCacheMaxAgeHours"));
    cacheAge->setRange(1, 8760);
    cacheAge->setSuffix(i18nc("@item:valuesuffix", " hours"));
    cacheAge->setToolTip(i18nc("@info:tooltip", "Files not opened for this long leave the offline cache, even when it has room"));
    cacheForm->addRow(i18nc("@label:spinbox", "Keep cached files for:"), cacheAge);
    cacheLayout->addLayout(cacheForm);
    auto *cacheStatus = statusLabel(QStringLiteral("cloudCacheStatus"));
    cacheLayout->addWidget(cacheStatus);
    layout->addWidget(cacheGroup);

    auto *backendsNote = new QLabel(i18nc("@info",
                                          "These settings apply only to rclone remotes, which Go › Cloud Storage mounts or serves, and to rclone "
                                          "sync pairs. KIO FUSE has no bandwidth, transfer or cache options, so remote drives it mounts ignore them, "
                                          "as do sshfs and CIFS mounts; davfs2 keeps its own cache settings in davfs2.conf. Cloud sync pairs with "
                                          "network folders and copies in the transfer queue go through KIO, which has no such limits."));
    backendsNote->setObjectName(QStringLiteral("cloudLimitsBackendsNote"));
    backendsNote->setWordWrap(true);
    layout->addWidget(backendsNote);

    auto *panelGroup = new StatusGroup(i18nc("@title:group", "Activity Panel"));
    panelGroup->setObjectName(QStringLiteral("cloudActivityPanelGroup"));
    auto *panelLayout = new QVBoxLayout(panelGroup);
    auto *inTray = checkBox(QStringLiteral("CloudActivityInTray"), i18nc("@option:check", "Offer Cloud Activity… in the system tray menu"));
    inTray->setToolTip(i18nc("@info:tooltip", "Cloud Activity… shows connections, transfers, speeds, pending uploads and recent errors"));
    panelLayout->addWidget(inTray);
    auto *panelStatus = statusLabel(QStringLiteral("cloudActivityPanelStatus"));
    panelLayout->addWidget(panelStatus);
    layout->addWidget(panelGroup);
    layout->addStretch();

    // Created once rclone remotes are first used.
    const auto mounts = [this]() -> RcloneMounts * {
        QObject *owner = serviceOwner(parentWidget());
        return owner ? owner->findChild<RcloneMounts *>() : nullptr;
    };
    const auto refreshTransfers = [this, transfersStatus, mounts] {
        QStringList lines;
        const auto *rcloneEnabled = findChild<QCheckBox *>(QStringLiteral("kcfg_RcloneEnabled"));
        if (Rclone::findExecutable().isEmpty()) {
            lines.append(i18nc("@info", "rclone is not installed, so these settings have no effect until it is."));
        } else if (rcloneEnabled && !rcloneEnabled->isChecked()) {
            lines.append(i18nc("@info", "Go › Cloud Storage is turned off on the rclone tab; these settings still apply to rclone sync pairs."));
        }
        const RcloneMounts *rclone = mounts();
        const qsizetype running = rclone ? rclone->mountedRemotes().size() + rclone->servedRemotes().size() : 0;
        if (running > 0) {
            lines.append(i18ncp("@info",
                                "One remote is mounted or served now; unmount it and open it again for changes to apply.",
                                "%1 remotes are mounted or served now; unmount them and open them again for changes to apply.",
                                running));
        }
        lines.append(i18nc("@info", "Remotes use changes when they are next mounted or served, and rclone sync pairs at their next run."));
        transfersStatus->setText(lines.join(QLatin1Char('\n')));
    };
    // Scanning for pending uploads reads every cached file's metadata, so it runs off the GUI thread and
    // only when the group is shown; changing the widgets only rewrites the text (#399).
    auto pending = std::make_shared<std::optional<QStringList>>();
    explainUnavailable(cacheAge, i18nc("@info:tooltip", "Available when Offline cache size isn't Files being written only"));
    const auto showCache = [cacheSize, cacheAge, cacheStatus, pending] {
        // Only full caching keeps files that aren't being written.
        cacheAge->setEnabled(cacheSize->value() > 0);
        QStringList lines;
        lines.append(cacheSize->value() > 0
                         ? i18nc("@info", "Opened files stay available offline until the cache is full or they expire.")
                         : i18nc("@info", "Files you open are downloaded each time; only files being written are cached until they upload."));
        if (!pending->has_value()) {
            lines.append(i18nc("@info", "Checking for files waiting to upload…"));
        } else if (const QStringList &remotes = **pending; !remotes.isEmpty()) {
            lines.append(i18ncp("@info %2 is a list of rclone remotes",
                                "Files written to %2 are waiting to upload.",
                                "Files written to %1 remotes are waiting to upload: %2.",
                                remotes.size(),
                                QLocale().createSeparatedList(remotes)));
        }
        lines.append(i18nc("@info %1 is a folder", "The cache is kept in %1.", QDir::toNativeSeparators(CloudActivity::rcloneCacheDir())));
        cacheStatus->setText(lines.join(QLatin1Char('\n')));
    };
    const auto refreshCache = [showCache, pending, reader = new StatusReader(cacheGroup)] {
        showCache();
        const QString cacheDir = CloudActivity::rcloneCacheDir();
        reader->read(
            [cacheDir] {
                return CloudActivity::remotesWithPendingUploads(cacheDir);
            },
            [showCache, pending](const QStringList &remotes) {
                *pending = remotes;
                showCache();
            });
    };
    const auto refreshPanel = [this, inTray, panelStatus] {
        const auto *trayIcon = findChild<QCheckBox *>(QStringLiteral("kcfg_ShowTrayIcon"));
        if (trayIcon && !trayIcon->isChecked()) {
            panelStatus->setText(i18nc("@info",
                                       "The system tray icon is turned off in KDE Plasma › System Tray, so the tray menu appears only while "
                                       "pairs synchronize in the background. Tools › Cloud Activity… is always available."));
        } else if (inTray->isChecked()) {
            panelStatus->setText(i18nc("@info", "The tray menu offers Cloud Activity…, as does Tools › Cloud Activity…."));
        } else {
            panelStatus->setText(i18nc("@info", "Cloud Activity… is offered only in the Tools menu."));
        }
    };
    transfersGroup->refresh = refreshTransfers;
    cacheGroup->refresh = refreshCache;
    panelGroup->refresh = refreshPanel;
    connect(cacheSize, &QSpinBox::valueChanged, page, showCache);
    connect(inTray, &QCheckBox::toggled, page, refreshPanel);
    // Defaults and Reset change the widgets without user input, and other tabs change the tray icon and rclone.
    connect(this, &KConfigDialog::widgetModified, page, [refreshTransfers, showCache, refreshPanel] {
        refreshTransfers();
        showCache();
        refreshPanel();
    });
    connect(this, &KConfigDialog::settingsChanged, page, [page, refreshTransfers] {
        QTimer::singleShot(0, page, refreshTransfers);
    });
    refreshTransfers();
    showCache();
    refreshPanel();
    return page;
}

QWidget *SettingsDialog::createLanSharingIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("lanSharingIntegrationPage"));
    auto *layout = new QVBoxLayout(page);

    auto *connectionGroup = new StatusGroup(i18nc("@title:group", "Connections"));
    connectionGroup->setObjectName(QStringLiteral("lanShareConnectionGroup"));
    auto *connectionLayout = new QVBoxLayout(connectionGroup);
    auto *connectionForm = new QFormLayout;
    auto *protocol = comboBox(QStringLiteral("LanShareProtocol"),
                              {i18nc("@item:inlistbox", "Browsers and file managers (WebDAV)"),
                               i18nc("@item:inlistbox", "Browsers only"),
                               i18nc("@item:inlistbox", "File managers only (WebDAV)")});
    protocol->setToolTip(i18nc("@info:tooltip",
                               "Browsers get a page listing each folder; file managers and other WebDAV clients can browse, download and "
                               "upload like in a network folder"));
    connectionForm->addRow(i18nc("@label:listbox", "Serve to:"), protocol);
    auto *https = checkBox(QStringLiteral("LanShareHttps"), i18nc("@option:check", "Encrypt with HTTPS"));
    https->setToolTip(i18nc("@info:tooltip", "Each share makes its own certificate, whose fingerprint clients compare before accepting it"));
    connectionForm->addRow(QString(), https);
    auto *port = new QSpinBox;
    port->setObjectName(QStringLiteral("kcfg_LanSharePort"));
    port->setRange(0, 65535);
    port->setSpecialValueText(i18nc("@item:inrange port chosen automatically", "Automatic"));
    port->setToolTip(i18nc("@info:tooltip", "The port that clients connect to. Choose a fixed port to open it in a firewall."));
    connectionForm->addRow(i18nc("@label:spinbox", "Port:"), port);
    auto *timeout = new QSpinBox;
    timeout->setObjectName(QStringLiteral("kcfg_LanShareTimeoutMinutes"));
    timeout->setRange(1, 24 * 60);
    const auto updateTimeoutSuffix = [timeout](int minutes) {
        timeout->setSuffix(i18ncp("@item:valuesuffix", " minute", " minutes", minutes));
    };
    updateTimeoutSuffix(timeout->value());
    connect(timeout, &QSpinBox::valueChanged, timeout, updateTimeoutSuffix);
    timeout->setToolTip(i18nc("@info:tooltip", "Sharing stops by itself after this time, when the window closes or when Plasma Opus quits"));
    connectionForm->addRow(i18nc("@label:spinbox", "Stop after:"), timeout);
    connectionLayout->addLayout(connectionForm);
    auto *connectionStatus = statusLabel(QStringLiteral("lanShareConnectionStatus"));
    connectionLayout->addWidget(connectionStatus);
    layout->addWidget(connectionGroup);

    auto *interfacesGroup = new StatusGroup(i18nc("@title:group", "Network Interfaces"));
    interfacesGroup->setObjectName(QStringLiteral("lanShareInterfacesGroup"));
    auto *interfacesLayout = new QVBoxLayout(interfacesGroup);
    interfacesLayout->addWidget(new QLabel(i18nc("@label", "Choose the private addresses of these interfaces:")));
    auto *interfaces = bound(new HiddenItemsList, QStringLiteral("LanShareExcludedInterfaces"), "hiddenItems");
    interfaces->setToolTip(i18nc("@info:tooltip", "Addresses on cleared interfaces start unchecked, and the window can still check them"));
    interfacesLayout->addWidget(interfaces, 1);
    auto *interfacesStatus = statusLabel(QStringLiteral("lanShareInterfacesStatus"));
    interfacesLayout->addWidget(interfacesStatus);
    layout->addWidget(interfacesGroup, 1);

    auto *uploadsGroup = new StatusGroup(i18nc("@title:group", "Uploads"));
    uploadsGroup->setObjectName(QStringLiteral("lanShareUploadsGroup"));
    auto *uploadsLayout = new QVBoxLayout(uploadsGroup);
    auto *uploads = checkBox(QStringLiteral("LanShareAllowUploads"), i18nc("@option:check", "Allow uploads"));
    uploads->setToolTip(i18nc("@info:tooltip", "Shares start with uploads allowed; uploads never replace existing files"));
    uploadsLayout->addWidget(uploads);
    auto *uploadsForm = new QFormLayout;
    auto *folder = new KUrlRequester;
    folder->setObjectName(QStringLiteral("kcfg_LanShareUploadFolder"));
    folder->setMode(KFile::Directory | KFile::LocalOnly | KFile::ExistingOnly);
    folder->setPlaceholderText(LanShare::defaultUploadFolder());
    folder->setToolTip(i18nc("@info:tooltip", "Uploaded files are saved in this folder, which clients can also browse"));
    uploadsForm->addRow(i18nc("@label:chooser", "Save uploads in:"), folder);
    uploadsLayout->addLayout(uploadsForm);
    auto *uploadsStatus = statusLabel(QStringLiteral("lanShareUploadsStatus"));
    uploadsLayout->addWidget(uploadsStatus);
    layout->addWidget(uploadsGroup);

    auto *note = new QLabel(i18nc("@info",
                                  "File › Send and Share › Share on Local Network… starts with these choices, and each share can change them before it starts. "
                                  "Shares that are running keep their choices. Plasma Opus never opens firewall ports."));
    note->setObjectName(QStringLiteral("lanShareDefaultsNote"));
    note->setWordWrap(true);
    layout->addWidget(note);

    const auto refreshConnection = [protocol, https, port, connectionStatus] {
        QStringList lines;
        const QString tlsUnavailable = LanShare::tlsUnavailableReason();
        if (!https->isChecked()) {
            lines.append(i18nc("@info", "Others on the network can see the links and what is transferred."));
        } else if (!tlsUnavailable.isEmpty()) {
            lines.append(i18nc("@info %1 explains what is missing", "Shares can't use HTTPS until this is fixed: %1", tlsUnavailable));
        } else {
            lines.append(i18nc("@info", "Browsers warn that each share's certificate isn't trusted; clients should compare its fingerprint."));
        }
        if (protocol->currentIndex() == int(Settings::EnumLanShareProtocol::Browsers)) {
            lines.append(i18nc("@info", "File managers can still download files through their links, but can't browse folders."));
        } else if (protocol->currentIndex() == int(Settings::EnumLanShareProtocol::WebDav)) {
            lines.append(i18nc("@info", "Browsers can still download a shared file through its link, but get no folder pages or upload form."));
        }
        if (port->value() == 0) {
            lines.append(i18nc("@info", "Each share uses a free port, which a firewall may block."));
        } else if (port->value() < 1024) {
            lines.append(i18nc("@info", "Ports below 1024 normally need administrator rights, so sharing may fail to start."));
        } else {
            lines.append(i18nc("@info %1 is a port number", "Open TCP port %1 in the firewall for other devices to connect.", QString::number(port->value())));
        }
        connectionStatus->setText(lines.join(QLatin1Char('\n')));
    };
    const auto refreshInterfaces = [interfaces, interfacesStatus] {
        const QList<LanShare::NetworkInterface> available = LanShare::networkInterfaces();
        const QStringList excluded = interfaces->hiddenItems();
        QStringList connected;
        const QList<LanShare::InterfaceAddress> addresses = LanShare::interfaceAddresses();
        for (const LanShare::InterfaceAddress &address : addresses) {
            if (LanShare::chosenByDefault(address, excluded) && !connected.contains(address.interface)) {
                connected.append(address.interface);
            }
        }
        QStringList lines;
        if (available.isEmpty()) {
            lines.append(i18nc("@info", "This computer has no network interfaces."));
        } else if (connected.isEmpty()) {
            lines.append(i18nc("@info", "No chosen interface has a private address now, so shares start with no address checked."));
        } else {
            lines.append(
                i18nc("@info %1 is a list of network interfaces", "Shares start on the private addresses of %1.", QLocale().createSeparatedList(connected)));
        }
        lines.append(i18nc("@info", "Public addresses, which the internet may reach, always start unchecked."));
        interfacesStatus->setText(lines.join(QLatin1Char('\n')));
    };
    // The folder may be on a slow or unreachable drive, so it is checked off the GUI thread once typing pauses (#399).
    auto *uploadsReader = new StatusReader(uploadsGroup);
    uploadsReader->setDelay(PathCheckDelay);
    auto checkedUploads = std::make_shared<QString>();
    explainUnavailable(folder, i18nc("@info:tooltip", "Available when Allow uploads is on"));
    const auto refreshUploads = [uploads, folder, uploadsStatus, uploadsReader, checkedUploads] {
        folder->setEnabled(uploads->isChecked());
        if (!uploads->isChecked()) {
            uploadsReader->cancel();
            checkedUploads->clear();
            uploadsStatus->setText(i18nc("@info", "Shares start read-only; each share can still allow uploads."));
            return;
        }
        const QUrl url = folder->url();
        const QString path = url.isLocalFile() && !url.toLocalFile().isEmpty() ? url.toLocalFile() : LanShare::defaultUploadFolder();
        if (path != *checkedUploads) {
            uploadsStatus->setText(i18nc("@info %1 is a folder", "Checking %1…", QDir::toNativeSeparators(path)));
        }
        uploadsReader->read(
            [path] {
                const QFileInfo info(path);
                return info.isDir() && info.isWritable();
            },
            [uploadsStatus, path, checkedUploads](bool writable) {
                *checkedUploads = path;
                if (!writable) {
                    uploadsStatus->setText(
                        i18nc("@info %1 is a folder", "%1 can't receive uploads; choose a folder you can write to.", QDir::toNativeSeparators(path)));
                    return;
                }
                uploadsStatus->setText(i18nc("@info %1 is a folder",
                                             "Anyone with a link can upload to %1 and browse it, so choose a folder without private files.",
                                             QDir::toNativeSeparators(path)));
            });
    };
    // Rebuilding the list while one of its items reports a change would delete that item, so only
    // showing the page and creating it list the interfaces again.
    const auto reloadInterfaces = [interfaces, refreshInterfaces] {
        QList<std::pair<QString, QString>> items;
        const QList<LanShare::NetworkInterface> available = LanShare::networkInterfaces();
        for (const LanShare::NetworkInterface &interface : available) {
            items.append({interface.name, interface.up ? interface.label : i18nc("@item %1 is a network interface", "%1, not connected", interface.label)});
        }
        interfaces->setItems(items);
        refreshInterfaces();
    };
    connectionGroup->refresh = refreshConnection;
    interfacesGroup->refresh = reloadInterfaces;
    uploadsGroup->refresh = refreshUploads;
    connect(protocol, &QComboBox::currentIndexChanged, page, refreshConnection);
    connect(https, &QCheckBox::toggled, page, refreshConnection);
    connect(port, &QSpinBox::valueChanged, page, refreshConnection);
    connect(interfaces, &HiddenItemsList::hiddenItemsChanged, page, refreshInterfaces);
    connect(uploads, &QCheckBox::toggled, page, refreshUploads);
    connect(folder, &KUrlRequester::textChanged, page, refreshUploads);
    // Defaults and Reset change the widgets without user input.
    connect(this, &KConfigDialog::widgetModified, page, [refreshConnection, refreshInterfaces, refreshUploads] {
        refreshConnection();
        refreshInterfaces();
        refreshUploads();
    });
    connect(this, &KConfigDialog::settingsChanged, page, [page, refreshInterfaces] {
        QTimer::singleShot(0, page, refreshInterfaces);
    });
    refreshConnection();
    reloadInterfaces();
    refreshUploads();
    return page;
}
