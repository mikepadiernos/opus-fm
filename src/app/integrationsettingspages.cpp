// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsdialog.h"

#include "activityassociationseditor.h"
#include "activitycontroller.h"
#include "appidentity.h"
#include "appimagemanager.h"
#include "apppackages.h"
#include "atuin.h"
#include "cloudactivity.h"
#include "cloudsync.h"
#include "cloudsyncdialog.h"
#include "cloudsyncrunner.h"
#include "defaultfilemanager.h"
#include "desktoptray.h"
#include "documentformats.h"
#include "editorproviders.h"
#include "favoritesmodel.h"
#include "filechooser.h"
#include "fileencryption.h"
#include "filemanagerservice.h"
#include "filetypeplaces.h"
#include "foldergatedialog.h"
#include "foldergates.h"
#include "indexbackend.h"
#include "indexstatus.h"
#include "integrationsettingshelpers.h"
#include "keybindings.h"
#include "kwinintegration.h"
#include "kwinscript.h"
#include "lanshare.h"
#include "mailhandoff.h"
#include "mailmessage.h"
#include "mcpsettings.h"
#include "mediabackend.h"
#include "motioneffects.h"
#include "nextcloudaccount.h"
#include "nextcloudaccountsdialog.h"
#include "nextclouddesktop.h"
#include "nextcloudmenu.h"
#include "officeapps.h"
#include "onlineaccounts.h"
#include "plasmavaultmenu.h"
#include "plasmavaults.h"
#include "portalsetup.h"
#include "rclone.h"
#include "remotemounts.h"
#include "remoteprofiles.h"
#include "remoteprofileseditor.h"
#include "rsyncsync.h"
#include "runnermatches.h"
#include "settings.h"
#include "settingseffect.h"
#include "settingsscopenotes.h"
#include "settingswidgets.h"
#include "statusreader.h"
#include "symbolicicon.h"
#include "systemsettingsmodule.h"
#include "terminalproviders.h"
#include "traypolicy.h"
#include "vaultsettings.h"
#include "workspacelocations.h"
#include "workspacevaultsettings.h"

#ifdef OPUSFM_HAVE_MPV
#include "mpvvideowidget.h"
#endif

#include <KActionCollection>
#include <KApplicationTrader>
#include <KConfigGroup>
#include <KGlobalAccel>
#include <KIO/ApplicationLauncherJob>
#include <KIO/JobUiDelegateFactory>
#include <KKeySequenceWidget>
#include <KLocalizedString>
#include <KMessageBox>
#include <KMessageWidget>
#include <KParts/PartLoader>
#include <KPluginMetaData>
#include <KProtocolInfo>
#include <KSandbox>
#include <KService>
#include <KSharedConfig>
#include <KToolBar>
#include <KUrlRequester>
#include <KXmlGuiWindow>

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QSet>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QTimer>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <chrono>
#include <functional>
#include <memory>
#include <optional>
#include <tuple>

using IntegrationSettings::actionButton;
using IntegrationSettings::buttonRow;
using IntegrationSettings::messageWidget;
using IntegrationSettings::openSettingsModule;
using IntegrationSettings::report;
using IntegrationSettings::serviceOwner;
using IntegrationSettings::StatusGroup;
using IntegrationSettings::statusLabel;
using SettingsWidgets::bound;
using SettingsWidgets::checkBox;
using SettingsWidgets::comboBox;
using SettingsWidgets::explainUnavailable;

QWidget *SettingsDialog::createNotificationsIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("notificationsIntegrationPage"));
    auto *layout = new QVBoxLayout(page);

    auto *operations = new QGroupBox(i18nc("@title:group", "Operations"));
    operations->setObjectName(QStringLiteral("operationNotificationsGroup"));
    auto *operationsLayout = new QVBoxLayout(operations);
    auto *intro = new QLabel(i18nc("@info", "Report the progress and result of these operations to Plasma, which shows them in its notifications:"));
    intro->setWordWrap(true);
    operationsLayout->addWidget(intro);
    operationsLayout->addWidget(checkBox(QStringLiteral("NotifyChecksums"), i18nc("@option:check", "Creating and verifying checksum files")));
    operationsLayout->addWidget(checkBox(QStringLiteral("NotifyFolderSync"), i18nc("@option:check", "Synchronizing folders")));
    operationsLayout->addWidget(checkBox(QStringLiteral("NotifyDuplicateFinder"), i18nc("@option:check", "Finding duplicate files")));
    operationsLayout->addWidget(checkBox(QStringLiteral("NotifyFileSplit"), i18nc("@option:check", "Splitting and combining files")));
    operationsLayout->addWidget(checkBox(QStringLiteral("NotifyBatchRename"), i18nc("@option:check", "Renaming items in a batch")));
    operationsLayout->addWidget(checkBox(QStringLiteral("NotifyImageConversion"), i18nc("@option:check", "Converting images in a batch")));
    operationsLayout->addWidget(checkBox(QStringLiteral("NotifyLibraryRefresh"), i18nc("@option:check", "Refreshing tag libraries from the Tagging settings")));
    auto *operationsNote = new QLabel(i18nc("@info",
                                            "A change applies to operations started afterwards. Each operation's window still shows its progress "
                                            "and errors. Copying, moving and deleting files report to Plasma as in other KDE applications, so only "
                                            "Plasma's settings change them."));
    operationsNote->setWordWrap(true);
    operationsLayout->addWidget(operationsNote);
    layout->addWidget(operations);

    auto *plasma = new QGroupBox(i18nc("@title:group", "Plasma Notifications"));
    plasma->setObjectName(QStringLiteral("plasmaNotificationsGroup"));
    auto *plasmaLayout = new QVBoxLayout(plasma);
    auto *plasmaNote = new QLabel(i18nc("@info",
                                        "Plasma decides how reports appear, such as whether a finished operation shows a notification, how "
                                        "long notifications stay and when Do Not Disturb hides them. Change these in System Settings."));
    plasmaNote->setWordWrap(true);
    auto *configure = actionButton(QStringLiteral("openNotificationSettings"), i18nc("@action:button", "Configure Plasma Notifications…"));
    configure->setIcon(QIcon::fromTheme(QStringLiteral("preferences-desktop-notification-bell")));
    configure->setToolTip(i18nc("@info:tooltip", "Open Plasma's notification settings for Plasma Opus in System Settings"));
    auto *message = messageWidget(QStringLiteral("notificationsMessage"));
    plasmaLayout->addWidget(plasmaNote);
    plasmaLayout->addLayout(buttonRow({configure}));
    plasmaLayout->addWidget(message);
    layout->addWidget(plasma);
    layout->addStretch();

    connect(configure, &QPushButton::clicked, page, [message] {
        openSettingsModule(QStringLiteral("kcm_notifications"),
                           i18nc("@info", "Plasma's Notifications settings are not installed."),
                           message,
                           QStringLiteral("--desktop-entry=") + AppIdentity::desktopFileName());
    });
    return page;
}

DesktopTray *SettingsDialog::desktopTray() const
{
    QObject *owner = serviceOwner(parentWidget());
    return owner ? owner->findChild<DesktopTray *>() : nullptr;
}

QWidget *SettingsDialog::createShortcutsIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("shortcutsIntegrationPage"));
    auto *layout = new QVBoxLayout(page);

    auto *group = new StatusGroup(i18nc("@title:group", "Global Shortcut"));
    group->setObjectName(QStringLiteral("globalShortcutGroup"));
    auto *groupLayout = new QVBoxLayout(group);
    auto *enabled = checkBox(QStringLiteral("GlobalShortcut"), i18nc("@option:check", "Show or hide Plasma Opus with a global shortcut"));
    enabled->setToolTip(i18nc("@info:tooltip", "The shortcut brings the window to the front, or hides it when it is already in front"));
    groupLayout->addWidget(enabled);
    auto *form = new QFormLayout;
    m_globalShortcutKey = new KKeySequenceWidget;
    m_globalShortcutKey->setObjectName(QStringLiteral("globalShortcutKey"));
    m_globalShortcutKey->setCheckForConflictsAgainst(KKeySequenceWidget::GlobalShortcuts | KKeySequenceWidget::StandardShortcuts);
    SettingsScopeNotes::noteImpact(m_globalShortcutKey, SettingsImpact::Impact::GlobalShortcuts);
    form->addRow(i18nc("@label", "Key combination:"), m_globalShortcutKey);
    groupLayout->addLayout(form);
    auto *status = statusLabel(QStringLiteral("globalShortcutStatus"));
    groupLayout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "The shortcut works anywhere in Plasma, also while the window is hidden in the system tray. While it is "
                                  "on, Plasma's Shortcuts settings list it under Plasma Opus and can change it too; turning it off "
                                  "removes it there until it is turned on again."));
    note->setWordWrap(true);
    groupLayout->addWidget(note);
    auto *configure = actionButton(QStringLiteral("openShortcutSettings"), i18nc("@action:button", "Configure Plasma Shortcuts…"));
    configure->setIcon(QIcon::fromTheme(QStringLiteral("preferences-desktop-keyboard-shortcut")));
    configure->setToolTip(i18nc("@info:tooltip", "Open Plasma's Shortcuts settings in System Settings"));
    auto *message = messageWidget(QStringLiteral("shortcutsMessage"));
    groupLayout->addLayout(buttonRow({configure}));
    groupLayout->addWidget(message);
    layout->addWidget(group);
    layout->addStretch();

    const auto updateKey = [this, enabled] {
        m_globalShortcutKey->setEnabled(enabled->isChecked() && desktopTray());
    };
    connect(enabled, &QCheckBox::toggled, page, updateKey);
    updateKey();
    connect(m_globalShortcutKey, &KKeySequenceWidget::keySequenceChanged, this, &SettingsDialog::editorChanged);

    m_refreshGlobalShortcut = [this, status] {
        const DesktopTray *tray = desktopTray();
        if (!tray) {
            status->setText(i18nc("@info", "Open Preferences from a Plasma Opus window to change the global shortcut."));
            return;
        }
        const QKeySequence key = tray->globalShortcut();
        const KeyBindings::GlobalAvailability availability = DesktopTray::globalShortcutAvailability();
        QString text;
        switch (TrayPolicy::shortcutStatus(tray->globalShortcutRegistered(), availability != KeyBindings::GlobalAvailability::NoService, !key.isEmpty())) {
        case TrayPolicy::ShortcutStatus::Off:
            status->setText(i18nc("@info", "The global shortcut is off."));
            return;
        case TrayPolicy::ShortcutStatus::Unavailable:
            status->setText(i18nc("@info", "KDE's global shortcut service is not running, so the shortcut does not work in this session."));
            return;
        case TrayPolicy::ShortcutStatus::Unassigned:
            text = m_refusedGlobalShortcut.isEmpty() ? i18nc("@info",
                                                             "No key combination is assigned, so the shortcut does nothing. KDE leaves a key "
                                                             "unassigned when another application already uses it; choose another one.")
                                                     : i18nc("@info %1 why KDE refused the key",
                                                             "No key combination is assigned, so the shortcut does nothing. %1",
                                                             KeyBindings::refusedText(m_refusedGlobalShortcut));
            break;
        case TrayPolicy::ShortcutStatus::Assigned:
            text = i18nc("@info %1 is a key combination",
                         "Press %1 to show Plasma Opus, or to hide it when it is in front.",
                         key.toString(QKeySequence::NativeText));
            break;
        }
        const QString limitation = KeyBindings::globalAvailabilityText(availability);
        status->setText(limitation.isEmpty() ? text : text + QLatin1Char(' ') + limitation);
    };
    group->refresh = m_refreshGlobalShortcut;
    m_refreshGlobalShortcut();
    // Plasma's Shortcuts settings can change the key while the dialog is open.
    connect(KGlobalAccel::self(), &KGlobalAccel::globalShortcutChanged, page, [this](QAction *action) {
        if (const DesktopTray *tray = desktopTray(); tray && action == tray->toggleAction()) {
            m_refreshGlobalShortcut();
        }
    });

    connect(configure, &QPushButton::clicked, page, [message] {
        openSettingsModule(QStringLiteral("kcm_keys"), i18nc("@info", "Plasma's Shortcuts settings are not installed."), message);
    });
    return page;
}

ActivityController *SettingsDialog::activityController() const
{
    QObject *owner = serviceOwner(parentWidget());
    return owner ? owner->findChild<ActivityController *>() : nullptr;
}

QWidget *SettingsDialog::createActivitiesIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("workspaceActivitiesPage"));
    auto *layout = new QVBoxLayout(page);

    auto *associations = new QGroupBox(i18nc("@title:group", "Workspaces and Folders"));
    associations->setObjectName(QStringLiteral("activityAssociationsGroup"));
    auto *associationsLayout = new QVBoxLayout(associations);
    auto *enabled = checkBox(QStringLiteral("ActivityAssociations"), i18nc("@option:check", "Associate workspaces and default folders with Plasma Activities"));
    auto *offer = checkBox(QStringLiteral("OfferActivityAssociation"),
                           i18nc("@option:check", "Offer to apply an Activity's association when the current Activity changes"));
    associationsLayout->addWidget(enabled);
    associationsLayout->addWidget(offer);
    m_activityAssociations = new ActivityAssociationsEditor;
    if (const ActivityController *controller = activityController()) {
        m_activityAssociations->setSource(controller->source());
    }
    associationsLayout->addWidget(m_activityAssociations);
    auto *note = new QLabel(i18nc("@info",
                                  "Each Activity can name a workspace, the workspace behaviors to use when switching to it and a default "
                                  "folder for each pane. Associations are only offered, never applied without asking; View › Workspaces › "
                                  "Apply Activity Association applies the current one at any time. Plasma Opus never creates, removes or switches "
                                  "Activities, nor changes their settings."));
    note->setWordWrap(true);
    associationsLayout->addWidget(note);
    auto *configure = actionButton(QStringLiteral("openActivitySettings"), i18nc("@action:button", "Configure Plasma Activities…"));
    configure->setIcon(QIcon::fromTheme(QStringLiteral("activities")));
    configure->setToolTip(i18nc("@info:tooltip", "Open Plasma's Activities settings in System Settings to create, rename or remove Activities"));
    auto *message = messageWidget(QStringLiteral("activitiesMessage"));
    associationsLayout->addLayout(buttonRow({configure}));
    associationsLayout->addWidget(message);
    layout->addWidget(associations, 1);

    auto *usage = new QGroupBox(i18nc("@title:group", "Recent Files"));
    usage->setObjectName(QStringLiteral("activityUsageGroup"));
    auto *usageLayout = new QVBoxLayout(usage);
    usageLayout->addWidget(
        checkBox(QStringLiteral("ReportActivityUsage"), i18nc("@option:check", "Report visited folders and opened files to Plasma Activities")));
    auto *usageNote = new QLabel(i18nc("@info",
                                       "Plasma lists them in the current Activity's recent files and locations, where other applications, "
                                       "such as Plasma Impresario, can offer them too. Temporary files, encrypted vaults, searches and "
                                       "administrator locations are never reported. Choose what Plasma remembers, or clear it, in System "
                                       "Settings › Recent Files."));
    usageNote->setWordWrap(true);
    usageLayout->addWidget(usageNote);
    layout->addWidget(usage);

    explainUnavailable(offer, i18nc("@info:tooltip", "Available when Associate workspaces and default folders with Plasma Activities is on"));
    const auto update = [this, enabled, offer] {
        offer->setEnabled(enabled->isChecked());
        m_activityAssociations->setEditable(enabled->isChecked());
    };
    connect(enabled, &QCheckBox::toggled, page, update);
    update();
    connect(m_activityAssociations, &ActivityAssociationsEditor::changed, this, &SettingsDialog::editorChanged);
    connect(configure, &QPushButton::clicked, page, [message] {
        openSettingsModule(QStringLiteral("kcm_activities"), i18nc("@info", "Plasma's Activities settings are not installed."), message);
    });
    return page;
}

QWidget *SettingsDialog::createKdeConnectIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("kdeConnectIntegrationPage"));
    auto *layout = new QVBoxLayout(page);

    auto *sharing = new QGroupBox(i18nc("@title:group", "Sharing"));
    sharing->setObjectName(QStringLiteral("kdeConnectSharingGroup"));
    auto *sharingLayout = new QVBoxLayout(sharing);
    auto *enabled =
        checkBox(QStringLiteral("KdeConnectSharing"), i18nc("@option:check", "Offer File › Send and Share › Send to Device… to send files with KDE Connect"));
    auto *remember = checkBox(QStringLiteral("KdeConnectRememberDevice"), i18nc("@option:check", "Choose the device the files were last sent to again"));
    sharingLayout->addWidget(enabled);
    sharingLayout->addWidget(remember);
    auto *sharingNote = new QLabel(i18nc("@info",
                                         "Send to Device sends the selected local files to a paired device through KDE Connect, only when Send "
                                         "is pressed. When the device is not remembered, the first device that can receive files is chosen, "
                                         "and the device used last is forgotten once the change is applied."));
    sharingNote->setWordWrap(true);
    sharingLayout->addWidget(sharingNote);
    layout->addWidget(sharing);

    auto *devices = new QGroupBox(i18nc("@title:group", "Devices"));
    devices->setObjectName(QStringLiteral("kdeConnectDevicesGroup"));
    auto *devicesLayout = new QVBoxLayout(devices);
    auto *devicesNote = new QLabel(i18nc("@info",
                                         "Plasma Opus never pairs devices or changes KDE Connect's settings. Pair devices, and turn file "
                                         "sharing on or off for each of them, in KDE Connect's settings."));
    devicesNote->setWordWrap(true);
    auto *configure = actionButton(QStringLiteral("openKdeConnectSettings"), i18nc("@action:button", "Configure KDE Connect…"));
    configure->setIcon(QIcon::fromTheme(QStringLiteral("kdeconnect")));
    configure->setToolTip(i18nc("@info:tooltip", "Open KDE Connect's settings in System Settings to pair devices and choose what they can do"));
    auto *message = messageWidget(QStringLiteral("kdeConnectSettingsMessage"));
    devicesLayout->addWidget(devicesNote);
    devicesLayout->addLayout(buttonRow({configure}));
    devicesLayout->addWidget(message);
    layout->addWidget(devices);
    layout->addStretch();

    explainUnavailable(remember, i18nc("@info:tooltip", "Available when Offer Send to Device is on"));
    connect(enabled, &QCheckBox::toggled, remember, &QWidget::setEnabled);
    remember->setEnabled(enabled->isChecked());
    connect(configure, &QPushButton::clicked, page, [message] {
        openSettingsModule(QStringLiteral("kcm_kdeconnect"), i18nc("@info", "KDE Connect's settings are not installed."), message);
    });
    return page;
}

QWidget *SettingsDialog::createKRunnerIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("plasmaSearchPage"));
    auto *layout = new QVBoxLayout(page);

    auto *discovery = new QGroupBox(i18nc("@title:group", "Discovery"));
    discovery->setObjectName(QStringLiteral("runnerDiscoveryGroup"));
    auto *discoveryLayout = new QVBoxLayout(discovery);
    auto *enabled = checkBox(QStringLiteral("RunnerEnabled"), i18nc("@option:check", "Offer saved workspaces and Favorites in KRunner and Plasma Search"));
    discoveryLayout->addWidget(enabled);
    auto *workspaces = checkBox(QStringLiteral("RunnerWorkspaces"), i18nc("@option:check", "Offer these saved workspaces:"));
    auto *favorites = checkBox(QStringLiteral("RunnerFavorites"), i18nc("@option:check", "Offer these Favorites:"));
    m_runnerWorkspaces = bound(new HiddenItemsList, QStringLiteral("RunnerHiddenWorkspaces"), "hiddenItems");
    m_runnerFavorites = bound(new HiddenItemsList, QStringLiteral("RunnerHiddenFavorites"), "hiddenItems");
    auto *lists = new QGridLayout;
    lists->addWidget(workspaces, 0, 0);
    lists->addWidget(favorites, 0, 1);
    lists->addWidget(m_runnerWorkspaces, 1, 0);
    lists->addWidget(m_runnerFavorites, 1, 1);
    discoveryLayout->addLayout(lists, 1);
    auto *note = new QLabel(i18nc("@info",
                                  "Only the checked workspaces and Favorites are offered, never history, searches or recent folders. "
                                  "Workspaces and Favorites added later are offered until they are cleared here. Choosing a workspace asks "
                                  "before switching, as any workspace switch does. KRunner uses a change from its next search on."));
    note->setWordWrap(true);
    discoveryLayout->addWidget(note);
    layout->addWidget(discovery, 1);

    auto *search = new QGroupBox(i18nc("@title:group", "Plasma Search"));
    search->setObjectName(QStringLiteral("runnerPlasmaSearchGroup"));
    auto *searchLayout = new QVBoxLayout(search);
    auto *searchNote = new QLabel(i18nc("@info",
                                        "KRunner keeps the Plasma Opus search plugin loaded while it offers nothing. Turn the plugin off "
                                        "entirely in Plasma's search settings; Plasma Opus never changes them."));
    searchNote->setWordWrap(true);
    auto *configure = actionButton(QStringLiteral("openPlasmaSearchSettings"), i18nc("@action:button", "Configure Plasma Search…"));
    configure->setIcon(QIcon::fromTheme(QStringLiteral("krunner")));
    configure->setToolTip(i18nc("@info:tooltip", "Open Plasma's search settings in System Settings to turn search plugins on or off"));
    auto *message = messageWidget(QStringLiteral("plasmaSearchMessage"));
    searchLayout->addWidget(searchNote);
    searchLayout->addLayout(buttonRow({configure}));
    searchLayout->addWidget(message);
    layout->addWidget(search);

    explainUnavailable(workspaces, i18nc("@info:tooltip", "Available when Offer saved workspaces and Favorites in KRunner and Plasma Search is on"));
    explainUnavailable(favorites, i18nc("@info:tooltip", "Available when Offer saved workspaces and Favorites in KRunner and Plasma Search is on"));
    explainUnavailable(m_runnerWorkspaces, i18nc("@info:tooltip", "Available when Offer these saved workspaces is on"));
    explainUnavailable(m_runnerFavorites, i18nc("@info:tooltip", "Available when Offer these Favorites is on"));
    const auto update = [this, enabled, workspaces, favorites] {
        workspaces->setEnabled(enabled->isChecked());
        favorites->setEnabled(enabled->isChecked());
        m_runnerWorkspaces->setEnabled(enabled->isChecked() && workspaces->isChecked());
        m_runnerFavorites->setEnabled(enabled->isChecked() && favorites->isChecked());
    };
    for (QCheckBox *box : {enabled, workspaces, favorites}) {
        connect(box, &QCheckBox::toggled, page, update);
    }
    update();
    connect(configure, &QPushButton::clicked, page, [message] {
        openSettingsModule(QStringLiteral("kcm_plasmasearch"), i18nc("@info", "Plasma's search settings are not installed."), message);
    });

    // Follow the main window's Favorites while the dialog is open.
    if (const auto *model = parentWidget() ? parentWidget()->findChild<FavoritesModel *>() : nullptr) {
        connect(model, &QAbstractItemModel::rowsInserted, this, &SettingsDialog::reloadRunnerFavorites);
        connect(model, &QAbstractItemModel::rowsRemoved, this, &SettingsDialog::reloadRunnerFavorites);
        connect(model, &QAbstractItemModel::rowsMoved, this, &SettingsDialog::reloadRunnerFavorites);
        connect(model, &QAbstractItemModel::dataChanged, this, &SettingsDialog::reloadRunnerFavorites);
        connect(model, &QAbstractItemModel::modelReset, this, &SettingsDialog::reloadRunnerFavorites);
    }
    reloadRunnerFavorites();
    return page;
}

void SettingsDialog::reloadRunnerFavorites()
{
    if (!m_runnerFavorites) {
        return;
    }
    const auto list = [this](const FavoritesModel &model) {
        QList<std::pair<QString, QString>> items;
        QStringList locations;
        for (int row = 0; row < model.rowCount(); ++row) {
            const QModelIndex index = model.index(row);
            const QUrl url = index.data(FavoritesModel::UrlRole).toUrl();
            items.append({RunnerMatches::locationId(url), index.data(Qt::DisplayRole).toString()});
            locations.append(url.toDisplayString(QUrl::PreferLocalFile | QUrl::RemoveUserInfo));
        }
        m_runnerFavorites->setItems(items);
        for (int row = 0; row < m_runnerFavorites->count(); ++row) {
            m_runnerFavorites->item(row)->setToolTip(locations.at(row));
        }
    };
    if (const auto *model = parentWidget() ? parentWidget()->findChild<FavoritesModel *>() : nullptr) {
        list(*model);
        return;
    }
    const auto shared = KSharedConfig::openConfig();
    KConfig config(shared->name(), shared->openFlags(), shared->locationType());
    list(FavoritesModel(config.group(QStringLiteral("Favorites"))));
}

QWidget *SettingsDialog::createOnlineAccountsIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("onlineAccountsIntegrationPage"));
    auto *layout = new QVBoxLayout(page);

    auto *access = new StatusGroup(i18nc("@title:group", "Access"));
    access->setObjectName(QStringLiteral("onlineAccountsAccessGroup"));
    auto *accessLayout = new QVBoxLayout(access);
    auto *enabled = checkBox(QStringLiteral("OnlineAccountsEnabled"), i18nc("@option:check", "Show the folders of KDE Online Accounts in Plasma Opus"));
    accessLayout->addWidget(enabled);
    auto *listLabel = new QLabel(i18nc("@label", "Show these accounts:"));
    accessLayout->addWidget(listLabel);
    auto *accounts = bound(new HiddenItemsList, QStringLiteral("OnlineAccountsHidden"), "hiddenItems");
    accessLayout->addWidget(accounts, 1);
    auto *status = statusLabel(QStringLiteral("onlineAccountsStatus"));
    accessLayout->addWidget(status);
    auto *refresh = actionButton(QStringLiteral("refreshOnlineAccounts"), i18nc("@action:button", "Refresh List"));
    refresh->setIcon(QIcon::fromTheme(QStringLiteral("view-refresh")));
    refresh->setToolTip(i18nc("@info:tooltip", "Read the accounts from KDE Online Accounts again"));
    accessLayout->addLayout(buttonRow({refresh}));
    auto *note = new QLabel(i18nc("@info",
                                  "Plasma Opus reads the account list only while this is checked, and never reads, logs or stores "
                                  "passwords or access tokens. Go › Online Accounts and the cloud sync accounts menu offer the checked "
                                  "accounts with file storage. Clearing an account only hides it in Plasma Opus; it stays in KDE Online "
                                  "Accounts for other applications. Accounts added later are shown until they are cleared here."));
    note->setWordWrap(true);
    accessLayout->addWidget(note);
    layout->addWidget(access, 1);

    auto *manage = new QGroupBox(i18nc("@title:group", "KDE Online Accounts"));
    manage->setObjectName(QStringLiteral("onlineAccountsManageGroup"));
    auto *manageLayout = new QVBoxLayout(manage);
    auto *manageNote = new QLabel(i18nc("@info",
                                        "Plasma Opus never adds, removes or signs in to accounts. Do that, and choose the services each "
                                        "account offers, in KDE's Online Accounts settings."));
    manageNote->setWordWrap(true);
    auto *configure = actionButton(QStringLiteral("openOnlineAccountsSettings"), i18nc("@action:button", "Manage Online Accounts…"));
    configure->setIcon(QIcon::fromTheme(QStringLiteral("internet-services")));
    configure->setToolTip(i18nc("@info:tooltip", "Open KDE's Online Accounts settings in System Settings to add, remove or sign in to accounts"));
    auto *message = messageWidget(QStringLiteral("onlineAccountsMessage"));
    manageLayout->addWidget(manageNote);
    manageLayout->addLayout(buttonRow({configure}));
    manageLayout->addWidget(message);
    layout->addWidget(manage);

    // The accounts are read only after opting in, as in the main window.
    const auto reload = [enabled, accounts, status] {
        if (!enabled->isChecked()) {
            status->setText(i18nc("@info", "Plasma Opus does not read KDE Online Accounts."));
            return;
        }
        QString error;
        const QList<OnlineAccounts::Account> all = OnlineAccounts::readAccounts(&error);
        if (!error.isEmpty()) {
            status->setText(error);
            return;
        }
        const QList<OnlineAccounts::Account> storage = OnlineAccounts::shownAccounts(all, {});
        QList<std::pair<QString, QString>> items;
        for (const OnlineAccounts::Account &account : storage) {
            items.append({OnlineAccounts::settingsId(account),
                          account.providerDisplayName.isEmpty()
                              ? account.displayName
                              : i18nc("@item %1 is an account name, %2 its provider", "%1 (%2)", account.displayName, account.providerDisplayName)});
        }
        accounts->setItems(items);
        const OnlineAccounts::ProtocolCheck known = [](const QString &protocol) {
            return KProtocolInfo::isKnownProtocol(protocol);
        };
        for (int row = 0; row < accounts->count(); ++row) {
            const OnlineAccounts::Account &account = storage.at(row);
            accounts->item(row)->setIcon(QIcon::fromTheme(account.iconName, QIcon::fromTheme(QStringLiteral("internet-services"))));
            QStringList folders;
            for (const OnlineAccounts::Location &location : OnlineAccounts::locations(account, known)) {
                folders.append(location.isAvailable() ? location.title
                                                      : i18nc("@info:tooltip %1 is a folder, %2 why it cannot be opened",
                                                              "%1 (unavailable: %2)",
                                                              location.title,
                                                              location.unavailableReason));
            }
            accounts->item(row)->setToolTip(folders.join(QLatin1Char('\n')));
        }
        QStringList others;
        for (const OnlineAccounts::Account &account : all) {
            if (!OnlineAccounts::hasFileStorage(account)) {
                others.append(account.displayName);
            }
        }
        QString text = storage.isEmpty() ? i18nc("@info", "No account offers file storage. Add one in KDE's Online Accounts settings.")
                                         : i18ncp("@info", "One account offers file storage.", "%1 accounts offer file storage.", storage.size());
        if (!others.isEmpty()) {
            text += QLatin1Char(' ')
                + i18nc("@info %1 is a list of account names", "Accounts without file storage are not listed: %1.", QLocale().createSeparatedList(others));
        }
        status->setText(text);
    };
    explainUnavailable(accounts, i18nc("@info:tooltip", "Available when Show the folders of KDE Online Accounts is on"));
    explainUnavailable(refresh, i18nc("@info:tooltip", "Available when Show the folders of KDE Online Accounts is on"));
    const auto update = [enabled, accounts, listLabel, refresh] {
        listLabel->setEnabled(enabled->isChecked());
        accounts->setEnabled(enabled->isChecked());
        refresh->setEnabled(enabled->isChecked());
    };
    access->refresh = reload;
    connect(enabled, &QCheckBox::toggled, page, [update, reload] {
        update();
        reload();
    });
    update();
    connect(refresh, &QPushButton::clicked, page, reload);
    connect(configure, &QPushButton::clicked, page, [message] {
        openSettingsModule(QStringLiteral("kcm_kaccounts"), i18nc("@info", "KDE's Online Accounts settings are not installed."), message);
    });
    return page;
}

QWidget *SettingsDialog::createMountManagerIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("mountManagerIntegrationPage"));
    auto *layout = new QVBoxLayout(page);

    auto *display = new QGroupBox(i18nc("@title:group", "Display"));
    display->setObjectName(QStringLiteral("mountManagerDisplayGroup"));
    auto *displayLayout = new QVBoxLayout(display);
    auto *removable = checkBox(QStringLiteral("MountRemovableOnly"), i18nc("@option:check", "Show only removable devices"));
    removable->setToolTip(i18nc("@info:tooltip",
                                "Lists only removable devices in Go › Mount Points, and checks Show only removable devices "
                                "each time the Mount Manager opens"));
    auto *system = checkBox(QStringLiteral("MountHideSystem"), i18nc("@option:check", "Hide pseudo, snap and other system file systems"));
    system->setToolTip(i18nc("@info:tooltip",
                             "Leaves out kernel and memory file systems, automounts, snaps, containers and the document portal. "
                             "When shown, they are listed but never mounted or unmounted from Plasma Opus."));
    displayLayout->addWidget(removable);
    displayLayout->addWidget(system);

    auto *mainWindow = qobject_cast<KXmlGuiWindow *>(parentWidget());
    const QPointer<KXmlGuiWindow> window(mainWindow);
    const QPointer<QAction> menuAction = mainWindow ? mainWindow->actionCollection()->action(QStringLiteral("mount_points")) : nullptr;
    QCheckBox *toolbar = addSharedToggle(
        QStringLiteral("mountPointsToolbarButton"),
        i18nc("@option:check", "Show the Mount Points menu on the main toolbar"),
        [window, menuAction]() -> bool {
            return window && menuAction && window->toolBar()->actions().contains(menuAction.data());
        },
        [window, menuAction](bool shown) {
            if (!window || !menuAction) {
                return;
            }
            QToolBar *bar = window->toolBar();
            const QList<QAction *> entries = bar->actions();
            if (entries.contains(menuAction.data()) == shown) {
                return;
            }
            if (!shown) {
                bar->removeAction(menuAction);
                return;
            }
            // Place the menu where it is by default, after the Preview button, or before Search or the hamburger menu.
            QAction *before = nullptr;
            bool found = false;
            if (QAction *preview = window->actionCollection()->action(QStringLiteral("show_preview_panel")); preview && entries.contains(preview)) {
                const qsizetype next = entries.indexOf(preview) + 1;
                before = next < entries.size() ? entries.at(next) : nullptr;
                found = true;
            }
            for (const QString &name : {QStringLiteral("search_folder"), QStringLiteral("hamburger_menu")}) {
                QAction *candidate = window->actionCollection()->action(name);
                if (!found && candidate && entries.contains(candidate)) {
                    before = candidate;
                    found = true;
                }
            }
            bar->insertAction(before, menuAction);
        },
        true,
        std::nullopt);
    toolbar->setEnabled(!menuAction.isNull());
    toolbar->setToolTip(i18nc("@info:tooltip", "Adds or removes the Mount Points entry, like the main toolbar editor on the Toolbars page"));
    displayLayout->addWidget(toolbar);
    auto *note = new QLabel(i18nc("@info",
                                  "Tools › Mount Manager… can still show every device while it is open. "
                                  "The root folder and system file systems are never unmounted from Plasma Opus."));
    note->setWordWrap(true);
    displayLayout->addWidget(note);
    layout->addWidget(display);
    layout->addStretch();
    return page;
}

KWinIntegration *SettingsDialog::kwinIntegration() const
{
    QObject *owner = serviceOwner(parentWidget());
    return owner ? owner->findChild<KWinIntegration *>() : nullptr;
}

void SettingsDialog::setKWinRemovalConfirmation(std::function<bool()> confirm)
{
    m_confirmKWinRemoval = std::move(confirm);
}

QWidget *SettingsDialog::createKWinIntegrationPage()
{
    if (!m_confirmKWinRemoval) {
        m_confirmKWinRemoval = [this] {
            return KMessageBox::questionTwoActions(this,
                                                   i18nc("@info", "Remove the Plasma Opus KWin script? Other KWin scripts and settings are not changed."),
                                                   i18nc("@title:window", "Remove KWin Script"),
                                                   KStandardGuiItem::remove(),
                                                   KStandardGuiItem::cancel())
                == KMessageBox::PrimaryAction;
        };
    }
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("kwinIntegrationPage"));
    auto *layout = new QVBoxLayout(page);

    auto *script = new StatusGroup(i18nc("@title:group", "KWin Script"));
    script->setObjectName(QStringLiteral("kwinScriptGroup"));
    auto *scriptLayout = new QVBoxLayout(script);
    auto *intro = new QLabel(i18nc("@info",
                                   "An optional KWin script lets Plasma Opus restore, tile and place its windows, which Wayland applications cannot do "
                                   "themselves. Nothing is installed until you choose to, and the script acts only on Plasma Opus windows."));
    intro->setWordWrap(true);
    scriptLayout->addWidget(intro);
    auto *status = statusLabel(QStringLiteral("kwinStatus"));
    scriptLayout->addWidget(status);
    auto *install = actionButton(QStringLiteral("kwinInstall"), i18nc("@action:button", "Install and Enable"));
    auto *enable = actionButton(QStringLiteral("kwinEnable"), i18nc("@action:button", "Enable"));
    enable->setIcon(QIcon::fromTheme(QStringLiteral("checkmark")));
    enable->setToolTip(i18nc("@info:tooltip", "Turn the installed script on in KWin and load it"));
    auto *disable = actionButton(QStringLiteral("kwinDisable"), i18nc("@action:button", "Disable"));
    disable->setIcon(QIcon::fromTheme(QStringLiteral("dialog-cancel")));
    disable->setToolTip(i18nc("@info:tooltip", "Turn the script off in KWin and unload it, keeping it installed"));
    auto *remove = actionButton(QStringLiteral("kwinRemove"), i18nc("@action:button", "Remove…"));
    remove->setIcon(QIcon::fromTheme(QStringLiteral("edit-delete")));
    remove->setToolTip(i18nc("@info:tooltip", "Unload and uninstall the script; other KWin scripts and settings are not changed"));
    auto *refresh = actionButton(QStringLiteral("kwinRefresh"), i18nc("@action:button", "Refresh"));
    refresh->setIcon(QIcon::fromTheme(QStringLiteral("view-refresh")));
    refresh->setToolTip(i18nc("@info:tooltip", "Read the script's state from KWin again"));
    scriptLayout->addLayout(buttonRow({install, enable, disable, remove, refresh}));
    auto *scripts = actionButton(QStringLiteral("openKWinScriptsSettings"), i18nc("@action:button", "Configure KWin Scripts…"));
    scripts->setIcon(QIcon::fromTheme(QStringLiteral("preferences-system-windows-behavior")));
    scripts->setToolTip(i18nc("@info:tooltip", "Open KWin's script settings in System Settings, which list every installed KWin script"));
    scriptLayout->addLayout(buttonRow({scripts}));
    auto *message = messageWidget(QStringLiteral("kwinMessage"));
    scriptLayout->addWidget(message);
    layout->addWidget(script);

    auto *windows = new QGroupBox(i18nc("@title:group", "Window Management"));
    windows->setObjectName(QStringLiteral("kwinWindowManagementGroup"));
    auto *windowsLayout = new QVBoxLayout(windows);
    windowsLayout->addWidget(
        checkBox(QStringLiteral("KWinRestoreWindows"),
                 i18nc("@option:check", "Restore the window's screen, virtual desktop, size, tile and keep-above state with each workspace")));
    windowsLayout->addWidget(
        checkBox(QStringLiteral("KWinTileCompanions"), i18nc("@option:check", "Place detached previews, editors and panes beside the main window")));
    auto *follow =
        checkBox(QStringLiteral("KWinFollowDesktops"), i18nc("@option:check", "Apply the workspace assigned to the virtual desktop that becomes current:"));
    windowsLayout->addWidget(follow);
    m_desktopWorkspaces = new DesktopWorkspacesEditor;
    m_desktopWorkspaces->setObjectName(QStringLiteral("kwinDesktopWorkspaces"));
    windowsLayout->addWidget(m_desktopWorkspaces);
    auto *windowsNote = new QLabel(i18nc("@info",
                                         "These take effect while the script is running. A workspace restores the window as it was last "
                                         "placed while that workspace was in use. Apart from turning its own script on or off, Plasma Opus never changes "
                                         "KWin's settings; window rules for "
                                         "Plasma Opus and other applications are set in KWin's settings."));
    windowsNote->setWordWrap(true);
    windowsLayout->addWidget(windowsNote);
    auto *rules = actionButton(QStringLiteral("openKWinRulesSettings"), i18nc("@action:button", "Configure Window Rules…"));
    rules->setIcon(QIcon::fromTheme(QStringLiteral("preferences-system-windows-actions")));
    rules->setToolTip(i18nc("@info:tooltip", "Open KWin's window rules in System Settings, which apply to every application"));
    auto *rulesMessage = messageWidget(QStringLiteral("kwinRulesMessage"));
    windowsLayout->addLayout(buttonRow({rules}));
    windowsLayout->addWidget(rulesMessage);
    layout->addWidget(windows);
    layout->addWidget(createDropDownGroup());
    layout->addStretch();

    const QPointer<KWinIntegration> kwin(kwinIntegration());
    const auto update = [kwin, status, install, enable, disable, remove, refresh] {
        if (!kwin) {
            status->setText(i18nc("@info", "Open Preferences from a Plasma Opus window to manage the KWin script."));
            for (QPushButton *button : {install, enable, disable, remove, refresh}) {
                button->setEnabled(false);
            }
            enable->hide();
            disable->hide();
            return;
        }
        const KWinScript::State state = kwin->state();
        const KWinScript::Status current = KWinScript::status(state);
        status->setText(KWinIntegration::statusText(state));
        const bool available = current != KWinScript::Status::KWinUnavailable && current != KWinScript::Status::ScriptingUnavailable;
        const bool installed = state.installedVersion >= 0;
        install->setVisible(!installed || state.installedVersion < state.bundledVersion);
        install->setText(installed ? i18nc("@action:button", "Update") : i18nc("@action:button", "Install and Enable"));
        install->setIcon(QIcon::fromTheme(installed ? QStringLiteral("update-none") : QStringLiteral("download")));
        install->setToolTip(installed ? i18nc("@info:tooltip", "Install the version included with this Plasma Opus, enable it and reload it")
                                      : i18nc("@info:tooltip", "Install the script for your user account, enable it and load it"));
        install->setEnabled(available);
        enable->setVisible(installed && !state.enabled);
        enable->setEnabled(available);
        disable->setVisible(installed && state.enabled);
        disable->setEnabled(true);
        remove->setEnabled(installed);
        refresh->setEnabled(true);
    };
    // Reading the state asks KWin over D-Bus, so it waits until the group is shown.
    script->refresh = update;

    const auto reloadDesktops = [this, kwin] {
        QList<std::pair<QString, QString>> desktops;
        if (kwin) {
            for (const KWinScript::Desktop &desktop : kwin->desktops()) {
                desktops.append({desktop.id, desktop.name});
            }
        }
        m_desktopWorkspaces->setDesktops(desktops);
    };
    reloadDesktops();
    connect(follow, &QCheckBox::toggled, m_desktopWorkspaces, &QWidget::setEnabled);
    m_desktopWorkspaces->setEnabled(follow->isChecked());
    connect(m_desktopWorkspaces, &DesktopWorkspacesEditor::changed, this, &SettingsDialog::editorChanged);

    // The message to show once an install, update or removal succeeds.
    auto succeeded = std::make_shared<QString>();
    if (kwin) {
        connect(kwin, &KWinIntegration::stateChanged, script, [script] {
            script->refreshIfShown();
        });
        connect(kwin, &KWinIntegration::desktopsChanged, page, reloadDesktops);
        connect(kwin, &KWinIntegration::operationFinished, page, [message, succeeded](const QString &error) {
            if (!error.isEmpty()) {
                report(message, KMessageWidget::Error, error);
            } else if (!succeeded->isEmpty()) {
                report(message, KMessageWidget::Positive, *succeeded);
            }
            succeeded->clear();
        });
    }
    connect(install, &QPushButton::clicked, page, [kwin, install, remove, message, succeeded] {
        if (!kwin) {
            return;
        }
        MotionEffects::hideMessage(message);
        *succeeded = kwin->state().installedVersion >= 0 ? i18nc("@info", "The KWin script is updated, enabled and reloaded.")
                                                         : i18nc("@info", "The KWin script is installed and enabled.");
        install->setEnabled(false);
        remove->setEnabled(false);
        kwin->install();
    });
    connect(enable, &QPushButton::clicked, page, [kwin, message] {
        if (kwin) {
            MotionEffects::hideMessage(message);
            kwin->setEnabled(true);
        }
    });
    connect(disable, &QPushButton::clicked, page, [kwin, message] {
        if (kwin) {
            MotionEffects::hideMessage(message);
            kwin->setEnabled(false);
        }
    });
    connect(remove, &QPushButton::clicked, page, [this, kwin, install, remove, message, succeeded] {
        if (!kwin || !m_confirmKWinRemoval()) {
            return;
        }
        MotionEffects::hideMessage(message);
        *succeeded = i18nc("@info", "The KWin script is removed. Other KWin scripts and settings are not changed.");
        install->setEnabled(false);
        remove->setEnabled(false);
        kwin->remove();
    });
    connect(refresh, &QPushButton::clicked, page, [kwin] {
        if (kwin) {
            kwin->refresh();
        }
    });
    connect(scripts, &QPushButton::clicked, page, [message] {
        openSettingsModule(QStringLiteral("kcm_kwin_scripts"), i18nc("@info", "KWin's script settings are not installed."), message);
    });
    connect(rules, &QPushButton::clicked, page, [rulesMessage] {
        openSettingsModule(QStringLiteral("kcm_kwinrules"), i18nc("@info", "KWin's window rules settings are not installed."), rulesMessage);
    });
    return page;
}

void SettingsDialog::setDropDownShortcutHooks(std::function<QKeySequence()> read, std::function<void(const QKeySequence &)> write)
{
    m_readDropDownShortcut = std::move(read);
    m_writeDropDownShortcut = std::move(write);
    m_savedDropDownShortcut = m_readDropDownShortcut ? m_readDropDownShortcut() : QKeySequence();
    m_dropDownShortcut->setKeySequence(m_savedDropDownShortcut);
    m_refreshDropDownShortcut();
}

QGroupBox *SettingsDialog::createDropDownGroup()
{
    auto *group = new StatusGroup(i18nc("@title:group", "Drop-Down Window"));
    group->setObjectName(QStringLiteral("dropDownGroup"));
    auto *groupLayout = new QVBoxLayout(group);
    auto *enabled = checkBox(QStringLiteral("DropDownEnabled"), i18nc("@option:check", "Slide the window in from a screen edge and hide it again"));
    enabled->setToolTip(i18nc("@info:tooltip", "View › Show or Hide Drop-Down Window, its shortcut and its triggers show or hide the main window"));
    groupLayout->addWidget(enabled);
    auto *form = new QFormLayout;
    form->addRow(i18nc("@label:listbox", "Screen edge:"),
                 comboBox(QStringLiteral("DropDownEdge"),
                          {i18nc("@item:inlistbox screen edge", "Top"),
                           i18nc("@item:inlistbox screen edge", "Bottom"),
                           i18nc("@item:inlistbox screen edge", "Left"),
                           i18nc("@item:inlistbox screen edge", "Right")}));
    const auto percentage = [](const QString &entry, const QString &toolTip) {
        auto *spin = new QSpinBox;
        spin->setObjectName(QStringLiteral("kcfg_") + entry);
        spin->setRange(10, 100);
        spin->setSuffix(i18nc("@item:valuesuffix percentage", "%"));
        spin->setToolTip(toolTip);
        return spin;
    };
    form->addRow(i18nc("@label:spinbox", "Width:"), percentage(QStringLiteral("DropDownWidth"), i18nc("@info:tooltip", "A percentage of the screen's width")));
    form->addRow(i18nc("@label:spinbox", "Height:"),
                 percentage(QStringLiteral("DropDownHeight"), i18nc("@info:tooltip", "A percentage of the screen's height")));
    auto *screen = new ScreenCombo;
    screen->setObjectName(QStringLiteral("kcfg_DropDownScreen"));
    form->addRow(i18nc("@label:listbox", "Screen:"), screen);
    form->addRow(i18nc("@label", "Animation:"), checkBox(QStringLiteral("DropDownSlide"), i18nc("@option:check", "Slide in and out")));
    form->addRow(QString(), checkBox(QStringLiteral("DropDownHideOnFocusLoss"), i18nc("@option:check", "Hide when another application is activated")));
    m_dropDownShortcut = new KKeySequenceWidget;
    m_dropDownShortcut->setObjectName(QStringLiteral("dropDownShortcut"));
    m_dropDownShortcut->setCheckForConflictsAgainst(KKeySequenceWidget::GlobalShortcuts | KKeySequenceWidget::StandardShortcuts);
    SettingsScopeNotes::noteImpact(m_dropDownShortcut, SettingsImpact::Impact::GlobalShortcuts);
    form->addRow(i18nc("@label", "Global shortcut:"), m_dropDownShortcut);
    form->addRow(i18nc("@label", "Triggers:"),
                 checkBox(QStringLiteral("DropDownScreenEdge"), i18nc("@option:check", "Show or hide when the pointer pushes against the screen edge")));
    form->addRow(QString(), checkBox(QStringLiteral("DropDownTouchEdge"), i18nc("@option:check", "Show or hide when swiping in from the screen edge")));
    m_dropDownWorkspace =
        bound(new WorkspaceCombo(i18nc("@item:inlistbox no workspace", "Keep its own layout")), QStringLiteral("DropDownWorkspace"), "workspace");
    m_dropDownWorkspace->setToolTip(i18nc("@info:tooltip", "The workspace applied each time the drop-down window is shown"));
    form->addRow(i18nc("@label:listbox", "Workspace:"), m_dropDownWorkspace);
    groupLayout->addLayout(form);
    auto *status = statusLabel(QStringLiteral("dropDownShortcutStatus"));
    groupLayout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "The screen edge, size, screen, animation and triggers need the KWin script; without it, the drop-down "
                                  "window opens as a regular window."));
    note->setWordWrap(true);
    groupLayout->addWidget(note);

    if (!m_readDropDownShortcut) {
        auto *window = qobject_cast<KXmlGuiWindow *>(parentWidget());
        const QPointer<QAction> action = window ? window->actionCollection()->action(QStringLiteral("toggle_drop_down")) : nullptr;
        if (action) {
            m_readDropDownShortcut = [action] {
                return action ? KGlobalAccel::self()->shortcut(action).value(0) : QKeySequence();
            };
            m_writeDropDownShortcut = [action](const QKeySequence &sequence) {
                if (action) {
                    KGlobalAccel::self()->setShortcut(action,
                                                      sequence.isEmpty() ? QList<QKeySequence>() : QList<QKeySequence>{sequence},
                                                      KGlobalAccel::NoAutoloading);
                }
            };
            // Plasma's Shortcuts settings can change the key while the dialog is open.
            connect(KGlobalAccel::self(), &KGlobalAccel::globalShortcutChanged, group, [this, action](QAction *changed) {
                if (!action || changed != action) {
                    return;
                }
                const QKeySequence key = m_readDropDownShortcut();
                if (m_dropDownShortcut->keySequence() == m_savedDropDownShortcut) {
                    m_dropDownShortcut->setKeySequence(key);
                }
                m_savedDropDownShortcut = key;
                m_refreshDropDownShortcut();
                updateButtons();
            });
        }
    }
    m_savedDropDownShortcut = m_readDropDownShortcut ? m_readDropDownShortcut() : QKeySequence();
    m_dropDownShortcut->setKeySequence(m_savedDropDownShortcut);

    const QList<QWidget *> controls = [group, enabled] {
        QList<QWidget *> widgets;
        for (QWidget *widget : group->findChildren<QWidget *>()) {
            if (widget != enabled && (widget->objectName().startsWith(QLatin1String("kcfg_")) || qobject_cast<KKeySequenceWidget *>(widget))) {
                widgets.append(widget);
            }
        }
        return widgets;
    }();
    for (QWidget *widget : controls) {
        // The shortcut's own status explains when it can't be changed from this dialog.
        if (widget->objectName().startsWith(QLatin1String("kcfg_"))) {
            explainUnavailable(widget, i18nc("@info:tooltip", "Available when Slide the window in from a screen edge is on"));
        }
    }
    m_refreshDropDownShortcut = [this, enabled, controls, status] {
        for (QWidget *widget : controls) {
            widget->setEnabled(enabled->isChecked());
        }
        m_dropDownShortcut->setEnabled(enabled->isChecked() && m_writeDropDownShortcut);
        const KeyBindings::GlobalAvailability availability = DesktopTray::globalShortcutAvailability();
        QString text;
        if (!m_writeDropDownShortcut) {
            status->setText(i18nc("@info", "Open Preferences from a Plasma Opus window to change the drop-down window's global shortcut."));
            return;
        }
        if (availability == KeyBindings::GlobalAvailability::NoService) {
            status->setText(i18nc("@info", "KDE's global shortcut service is not running, so the shortcut does not work in this session."));
            return;
        }
        if (m_savedDropDownShortcut.isEmpty() && !m_refusedDropDownShortcut.isEmpty()) {
            text = i18nc("@info %1 why KDE refused the key",
                         "No global shortcut is assigned. %1 View › Show or Hide Drop-Down Window also shows the window.",
                         KeyBindings::refusedText(m_refusedDropDownShortcut));
        } else if (m_savedDropDownShortcut.isEmpty()) {
            text = i18nc("@info",
                         "No global shortcut is assigned; KDE leaves a key unassigned when another application already uses "
                         "it. View › Show or Hide Drop-Down Window also shows the window.");
        } else {
            text = i18nc("@info %1 is a key combination",
                         "Press %1 anywhere in Plasma to show or hide the drop-down window.",
                         m_savedDropDownShortcut.toString(QKeySequence::NativeText));
        }
        const QString limitation = KeyBindings::globalAvailabilityText(availability);
        status->setText(limitation.isEmpty() ? text : text + QLatin1Char(' ') + limitation);
    };
    group->refresh = m_refreshDropDownShortcut;
    connect(enabled, &QCheckBox::toggled, group, [this] {
        m_refreshDropDownShortcut();
    });
    m_refreshDropDownShortcut();
    connect(m_dropDownShortcut, &KKeySequenceWidget::keySequenceChanged, this, &SettingsDialog::editorChanged);
    return group;
}

QWidget *SettingsDialog::createBalooIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("balooIntegrationPage"));
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(createBalooSearchGroup());
    layout->addWidget(createFileTypeCategoriesGroup(), 1);
    return page;
}

QGroupBox *SettingsDialog::createBalooSearchGroup()
{
    auto *group = new StatusGroup(i18nc("@title:group", "Search"));
    group->setObjectName(QStringLiteral("balooSearchGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *ranking = checkBox(QStringLiteral("SearchOfferRanking"), i18nc("@option:check", "Offer ranking results by name similarity in the search panel"));
    ranking->setToolTip(i18nc("@info:tooltip",
                              "Shows Rank results by similarity in the search panel. Ranking only reorders the results found; "
                              "it never adds matches missing from the index."));
    auto *fallback = checkBox(QStringLiteral("SearchOfferLiveFallback"),
                              i18nc("@option:check", "Offer to search live after an indexed search, for matches the index lacks"));
    fallback->setToolTip(i18nc("@info:tooltip", "Shows Search Current Folder Live or Search Workspace Locations Live when an indexed search finishes"));
    layout->addWidget(ranking);
    layout->addWidget(fallback);
    auto *status = statusLabel(QStringLiteral("balooIndexStatus"));
    layout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "KDE File Search chooses the folders, files and contents indexed for all applications; Plasma Opus "
                                  "never changes it. The default search scope, search folders and exclusions of Plasma Opus are "
                                  "under Tools › Search."));
    note->setWordWrap(true);
    layout->addWidget(note);
    auto *configure = actionButton(QStringLiteral("openBalooSettings"), i18nc("@action:button", "Configure File Search…"));
    configure->setIcon(QIcon::fromTheme(QStringLiteral("baloo"), QIcon::fromTheme(QStringLiteral("system-search"))));
    configure->setToolTip(i18nc("@info:tooltip", "Open KDE's File Search settings in System Settings to choose what is indexed"));
    auto *defaults = actionButton(QStringLiteral("showSearchSettings"), i18nc("@action:button", "Search Defaults…"));
    defaults->setIcon(QIcon::fromTheme(QStringLiteral("edit-find")));
    defaults->setToolTip(i18nc("@info:tooltip", "Show Tools › Search, with the default scope, search folders and exclusions"));
    auto *message = messageWidget(QStringLiteral("balooMessage"));
    layout->addLayout(buttonRow({configure, defaults}));
    layout->addWidget(message);

    group->refresh = [status, reader = new StatusReader(group)] {
        const IndexStatus::Config config = IndexStatus::Config::read();
        if (!config.available) {
            reader->cancel();
            status->setText(i18nc("@info", "Indexed search is unavailable because Plasma Opus was built without Baloo, so these options have no effect."));
            return;
        }
        if (!config.enabled) {
            reader->cancel();
            status->setText(i18nc("@info", "File indexing is turned off in KDE File Search settings, so indexed searches find nothing."));
            return;
        }
        // An unresponsive indexer can take seconds to answer, so ask it off the GUI thread (#399).
        if (status->text().isEmpty()) {
            status->setText(i18nc("@info", "File indexing is on. Checking the indexer…"));
        }
        reader->read(&SystemIndexBackend::readService, [status, config](const IndexStatus::Service &service) {
            status->setText(i18nc("@info %1 is the indexer's state", "File indexing is on. Indexer: %1.", IndexStatus::serviceText(config, service)));
        });
    };
    connect(configure, &QPushButton::clicked, group, [message] {
        openSettingsModule(QStringLiteral("kcm_baloofile"), i18nc("@info", "KDE File Search settings are not installed."), message);
    });
    connect(defaults, &QPushButton::clicked, group, [this] {
        setCurrentPage(m_toolsPage);
        m_toolsTabs->setCurrentWidget(findChild<QWidget *>(QStringLiteral("searchSettingsPage")));
    });
    return group;
}

QGroupBox *SettingsDialog::createFileTypeCategoriesGroup()
{
    auto *group = new QGroupBox(i18nc("@title:group", "Categories"));
    group->setObjectName(QStringLiteral("fileTypeCategoriesGroup"));
    auto *layout = new QVBoxLayout(group);
    layout->addWidget(new QLabel(i18nc("@label", "List these file-type categories under Search For in Places:")));
    auto *categories = bound(new HiddenItemsList, QStringLiteral("FileTypeCategoriesHidden"), "hiddenItems");
    for (const FileTypePlaces::Category category : FileTypePlaces::categories()) {
        categories->addItem(FileTypePlaces::id(category), FileTypePlaces::title(category));
        categories->item(categories->count() - 1)->setIcon(SymbolicIcon::fromTheme(FileTypePlaces::iconName(category)));
    }
    layout->addWidget(categories, 1);
    auto *size = new QSpinBox;
    size->setObjectName(QStringLiteral("kcfg_LargeFileSizeMiB"));
    size->setRange(1, 1048576);
    size->setSuffix(i18nc("@item:valuesuffix", " MiB"));
    size->setToolTip(i18nc("@info:tooltip", "Large Files finds the files bigger than this"));
    auto *form = new QFormLayout;
    form->addRow(i18nc("@label:spinbox", "Large files are over:"), size);
    layout->addLayout(form);
    auto *note = new QLabel(i18nc("@info",
                                  "The categories search KDE's file index, except Large Files, which searches a chosen folder live "
                                  "because file sizes aren't indexed. The entries appear only in the Places of Plasma Opus. "
                                  "Removing an entry from Places clears it here."));
    note->setWordWrap(true);
    layout->addWidget(note);

    // The main window records entries removed from Places in the setting; follow
    // those changes here without dropping unsaved changes to other categories.
    if (m_places) {
        auto known = std::make_shared<QStringList>(Settings::fileTypeCategoriesHidden());
        const auto follow = [categories, known] {
            const QStringList saved = Settings::fileTypeCategoriesHidden();
            if (saved == *known) {
                return;
            }
            const QStringList current = categories->hiddenItems();
            QStringList hidden;
            for (const FileTypePlaces::Category category : FileTypePlaces::categories()) {
                const QString id = FileTypePlaces::id(category);
                // A category whose saved state changed follows it; the others keep their unsaved state.
                const bool changed = saved.contains(id) != known->contains(id);
                if (changed ? saved.contains(id) : current.contains(id)) {
                    hidden.append(id);
                }
            }
            *known = saved;
            categories->setHiddenItems(hidden);
        };
        connect(m_places, &QAbstractItemModel::rowsInserted, categories, follow);
        connect(m_places, &QAbstractItemModel::rowsRemoved, categories, follow);
        connect(m_places, &QAbstractItemModel::modelReset, categories, follow);
    }
    return group;
}
