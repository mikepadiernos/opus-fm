// SPDX-License-Identifier: GPL-3.0-or-later

// SettingsDialog: the Security integration pages: MCP access, password-gated folders and encryption.

#include "settingsdialog.h"

#include "fileencryption.h"
#include "foldergatedialog.h"
#include "foldergates.h"
#include "integrationsettingshelpers.h"
#include "mcpsettings.h"
#include "plasmavaultmenu.h"
#include "plasmavaults.h"
#include "settings.h"
#include "settingswidgets.h"
#include "symbolicicon.h"

#include <KLocalizedString>
#include <KMessageWidget>

#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPointer>
#include <QPushButton>
#include <QStandardPaths>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace
{
using IntegrationSettings::actionButton;
using IntegrationSettings::buttonRow;
using IntegrationSettings::report;
using IntegrationSettings::StatusGroup;
using IntegrationSettings::statusLabel;
using SettingsWidgets::bound;
using SettingsWidgets::checkBox;
using SettingsWidgets::comboBox;
using SettingsWidgets::explainUnavailable;
}

QWidget *SettingsDialog::createMcpIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("mcpIntegrationPage"));
    auto *layout = new QVBoxLayout(page);

    auto *accessGroup = new StatusGroup(i18nc("@title:group", "Access"));
    accessGroup->setObjectName(QStringLiteral("mcpAccessGroup"));
    auto *accessLayout = new QVBoxLayout(accessGroup);
    auto *accessForm = new QFormLayout;
    auto *access = comboBox(QStringLiteral("McpAccess"),
                            {i18nc("@item:inlistbox MCP access", "Off"),
                             i18nc("@item:inlistbox MCP access", "Read files and folders"),
                             i18nc("@item:inlistbox MCP access", "Read and change files and folders")});
    access->setToolTip(i18nc("@info:tooltip",
                             "What AI assistants, editors and other MCP clients may do through opus-file-manager-mcp. Nothing is ever deleted "
                             "permanently; removed items go to the trash."));
    accessForm->addRow(i18nc("@label:listbox", "MCP clients may:"), access);
    accessLayout->addLayout(accessForm);
    auto *accessStatus = statusLabel(QStringLiteral("mcpAccessStatus"));
    accessLayout->addWidget(accessStatus);
    auto *tokenNote = new QLabel(i18nc("@info",
                                       "No access token is needed or offered: each MCP client starts the server itself, as you, and talks to it "
                                       "over standard input and output, so no network port is opened and only programs that you run can use it. "
                                       "Any of them can, so choose the access and folders for the least trusted client."));
    tokenNote->setObjectName(QStringLiteral("mcpTokenNote"));
    tokenNote->setWordWrap(true);
    accessLayout->addWidget(tokenNote);
    auto *clientForm = new QFormLayout;
    auto *clientRow = new QHBoxLayout;
    auto *clientConfiguration = new QLineEdit(McpSettings::clientConfiguration());
    clientConfiguration->setObjectName(QStringLiteral("mcpClientConfiguration"));
    clientConfiguration->setReadOnly(true);
    clientConfiguration->setToolTip(i18nc("@info:tooltip",
                                          "Add this to the MCP servers in the client's configuration; add --read-only to its arguments "
                                          "to keep that client to reading"));
    clientRow->addWidget(clientConfiguration, 1);
    auto *copy = actionButton(QStringLiteral("mcpCopyConfiguration"), i18nc("@action:button", "Copy"));
    copy->setIcon(SymbolicIcon::fromTheme(QStringLiteral("edit-copy")));
    clientRow->addWidget(copy);
    clientForm->addRow(i18nc("@label:textbox", "Client configuration:"), clientRow);
    accessLayout->addLayout(clientForm);
    layout->addWidget(accessGroup);

    auto *foldersGroup = new StatusGroup(i18nc("@title:group", "Folders"));
    foldersGroup->setObjectName(QStringLiteral("mcpFoldersGroup"));
    auto *foldersLayout = new QVBoxLayout(foldersGroup);
    foldersLayout->addWidget(new QLabel(i18nc("@label", "MCP clients may use these folders and everything inside them; with none, the home folder:")));
    auto *folders = bound(new FolderListEditor(i18nc("@title:window", "Choose a Folder for MCP Clients")), QStringLiteral("McpFolders"), "folders");
    folders->setToolTip(i18nc("@info:tooltip", "Symbolic links that lead outside these folders are refused"));
    foldersLayout->addWidget(folders, 1);
    auto *foldersStatus = statusLabel(QStringLiteral("mcpFoldersStatus"));
    foldersLayout->addWidget(foldersStatus);
    layout->addWidget(foldersGroup, 1);

    auto *auditGroup = new StatusGroup(i18nc("@title:group", "Audit Log"));
    auditGroup->setObjectName(QStringLiteral("mcpAuditGroup"));
    auto *auditLayout = new QVBoxLayout(auditGroup);
    auto *auditLog = checkBox(QStringLiteral("McpAuditLog"), i18nc("@option:check", "Record each tool call in the audit log"));
    auditLog->setToolTip(i18nc("@info:tooltip", "The log records the time, the tool, its paths and whether it succeeded, but no file contents"));
    auditLayout->addWidget(auditLog);
    auto *showLog = actionButton(QStringLiteral("mcpShowAuditLog"), i18nc("@action:button", "Show Audit Log"));
    showLog->setIcon(SymbolicIcon::fromTheme(QStringLiteral("document-open-folder")));
    auditLayout->addLayout(buttonRow({showLog}));
    auto *auditStatus = statusLabel(QStringLiteral("mcpAuditStatus"));
    auditLayout->addWidget(auditStatus);
    layout->addWidget(auditGroup);

    const auto serverExecutable = [] {
        const QString sibling = QCoreApplication::applicationDirPath() + QStringLiteral("/opus-file-manager-mcp");
        return QFileInfo(sibling).isExecutable() ? sibling : QStandardPaths::findExecutable(QStringLiteral("opus-file-manager-mcp"));
    };
    const auto refreshAccess = [access, accessStatus, clientConfiguration, copy, serverExecutable] {
        QStringList lines;
        switch (access->currentIndex()) {
        case int(Settings::EnumMcpAccess::Off):
            lines.append(i18nc("@info", "The server offers no tools, so clients can't see or change files."));
            break;
        case int(Settings::EnumMcpAccess::Write):
            lines.append(i18nc("@info",
                               "Clients can list, read and search files, and also create folders, save text files, copy, move, rename and "
                               "move items to the trash. They can replace a file only when they ask to overwrite it."));
            break;
        default:
            lines.append(i18nc("@info", "Clients can list folders, read text files and search by name, but not change anything."));
            break;
        }
        lines.append(i18nc("@info",
                           "Running servers follow these settings from the next request; a client shows tools added by raising the access only "
                           "after it restarts the server."));
        if (serverExecutable().isEmpty()) {
            lines.append(i18nc("@info", "opus-file-manager-mcp isn't installed, so MCP clients can't start the server."));
        }
        accessStatus->setText(lines.join(QLatin1Char('\n')));
        const bool on = access->currentIndex() != int(Settings::EnumMcpAccess::Off);
        clientConfiguration->setEnabled(on);
        copy->setEnabled(on);
    };
    const auto refreshFolders = [access, folders, foldersStatus] {
        folders->setEnabled(access->currentIndex() != int(Settings::EnumMcpAccess::Off));
        const McpSettings::Folders resolved = McpSettings::resolveFolders(folders->folders(), FolderGates::instance()->folders());
        QStringList lines;
        if (folders->folders().isEmpty()) {
            lines.append(i18nc("@info %1 is a folder", "Clients may use your home folder, %1.", QDir::toNativeSeparators(QDir::homePath())));
        }
        if (!resolved.skipped.isEmpty()) {
            lines.append(i18nc("@info %1 is a list of folders",
                               "The server skips %1, because it isn't an existing local folder.",
                               QLocale().createSeparatedList(resolved.skipped)));
        }
        if (resolved.used.isEmpty()) {
            lines.append(i18nc("@info", "No listed folder exists, so clients can't use any files."));
        }
        if (!resolved.gated.isEmpty()) {
            lines.append(i18nc("@info %1 is a list of folders",
                               "Clients are refused %1, because it is password-protected or inside a protected folder.",
                               QLocale().createSeparatedList(resolved.gated)));
        }
        lines.append(i18nc("@info", "Clients are always refused password-protected folders and everything inside them, even when unlocked."));
        foldersStatus->setText(lines.join(QLatin1Char('\n')));
    };
    const auto refreshAudit = [access, auditLog, showLog, auditStatus] {
        const QFileInfo log(McpSettings::auditLogPath());
        showLog->setEnabled(log.exists());
        QStringList lines;
        if (access->currentIndex() == int(Settings::EnumMcpAccess::Off)) {
            lines.append(i18nc("@info", "Nothing is recorded while MCP access is off."));
        } else if (!auditLog->isChecked()) {
            lines.append(i18nc("@info", "Tool calls aren't recorded."));
        }
        if (log.exists()) {
            lines.append(i18nc("@info %1 is a file, %2 its size",
                               "The log is %1, %2. It grows until you delete it.",
                               QDir::toNativeSeparators(log.filePath()),
                               QLocale().formattedDataSize(log.size(), 1, QLocale::DataSizeIecFormat)));
        } else {
            lines.append(i18nc("@info %1 is a file", "No tool call has been recorded yet; the log will be %1.", QDir::toNativeSeparators(log.filePath())));
        }
        auditStatus->setText(lines.join(QLatin1Char('\n')));
    };
    accessGroup->refresh = refreshAccess;
    foldersGroup->refresh = refreshFolders;
    auditGroup->refresh = refreshAudit;
    connect(copy, &QPushButton::clicked, page, [clientConfiguration] {
        QGuiApplication::clipboard()->setText(clientConfiguration->text());
    });
    connect(showLog, &QPushButton::clicked, this, [this] {
        Q_EMIT showItemsRequested({QUrl::fromLocalFile(McpSettings::auditLogPath())});
    });
    connect(access, &QComboBox::currentIndexChanged, page, [refreshAccess, refreshFolders, refreshAudit] {
        refreshAccess();
        refreshFolders();
        refreshAudit();
    });
    connect(folders, &FolderListEditor::foldersChanged, page, refreshFolders);
    connect(auditLog, &QCheckBox::toggled, page, refreshAudit);
    connect(FolderGates::instance(), &FolderGates::changed, page, refreshFolders);
    // Defaults and Reset change the widgets without user input.
    connect(this, &KConfigDialog::widgetModified, page, [refreshAccess, refreshFolders, refreshAudit] {
        refreshAccess();
        refreshFolders();
        refreshAudit();
    });
    refreshAccess();
    refreshFolders();
    refreshAudit();
    return page;
}

void SettingsDialog::setFolderGateChooser(std::function<QString()> choose)
{
    m_chooseGateFolder = std::move(choose);
}

QWidget *SettingsDialog::createFolderGatesIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("folderGatesIntegrationPage"));
    auto *layout = new QVBoxLayout(page);

    auto *warning = new KMessageWidget(i18nc("@info",
                                             "Password protection applies only inside Plasma Opus and is not encryption. Other applications, "
                                             "terminals and file sharing still open protected folders, and their files and permissions don't "
                                             "change. Keep private files in a Plasma Vault or encrypt them instead."));
    warning->setObjectName(QStringLiteral("folderGatesWarning"));
    warning->setMessageType(KMessageWidget::Warning);
    warning->setWordWrap(true);
    warning->setCloseButtonVisible(false);
    layout->addWidget(warning);

    auto *gatesGroup = new StatusGroup(i18nc("@title:group", "Protected Folders"));
    gatesGroup->setObjectName(QStringLiteral("folderGatesGroup"));
    auto *gatesLayout = new QVBoxLayout(gatesGroup);
    auto *list = new QTreeWidget;
    list->setObjectName(QStringLiteral("folderGatesList"));
    list->setRootIsDecorated(false);
    list->setHeaderLabels({i18nc("@title:column", "Folder"), i18nc("@title:column", "State")});
    list->header()->setStretchLastSection(false);
    list->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    list->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    gatesLayout->addWidget(list, 1);
    auto *protect = actionButton(QStringLiteral("folderGatesProtect"), i18nc("@action:button", "Protect Folder…"));
    protect->setIcon(SymbolicIcon::fromTheme(QStringLiteral("folder-locked")));
    auto *unlock = actionButton(QStringLiteral("folderGatesUnlock"), i18nc("@action:button", "Unlock…"));
    unlock->setIcon(SymbolicIcon::fromTheme(QStringLiteral("object-unlocked")));
    auto *lock = actionButton(QStringLiteral("folderGatesLock"), i18nc("@action:button", "Lock"));
    lock->setIcon(SymbolicIcon::fromTheme(QStringLiteral("object-locked")));
    auto *lockAll = actionButton(QStringLiteral("folderGatesLockAll"), i18nc("@action:button", "Lock All"));
    auto *change = actionButton(QStringLiteral("folderGatesChangePassword"), i18nc("@action:button", "Change Password…"));
    change->setIcon(SymbolicIcon::fromTheme(QStringLiteral("lock-edit")));
    auto *remove = actionButton(QStringLiteral("folderGatesRemove"), i18nc("@action:button", "Remove Protection…"));
    remove->setIcon(SymbolicIcon::fromTheme(QStringLiteral("edit-delete-remove")));
    gatesLayout->addLayout(buttonRow({protect, unlock, lock, lockAll}));
    gatesLayout->addLayout(buttonRow({change, remove}));
    auto *status = statusLabel(QStringLiteral("folderGatesStatus"));
    gatesLayout->addWidget(status);
    layout->addWidget(gatesGroup, 1);

    auto *note = new QLabel(i18nc("@info",
                                  "Changes here take effect immediately in every Plasma Opus window, even if Preferences is cancelled. "
                                  "Plasma Opus stores only a salted verifier of each password, never the password, so a forgotten "
                                  "password can't be recovered. Protected folders start locked each time Plasma Opus starts, and MCP "
                                  "clients are always refused them."));
    note->setObjectName(QStringLiteral("folderGatesNote"));
    note->setWordWrap(true);
    layout->addWidget(note);

    const auto selectedGate = [list] {
        const QTreeWidgetItem *item = list->currentItem();
        return item ? item->data(0, Qt::UserRole).toString() : QString();
    };
    const auto updateButtons = [selectedGate, unlock, lock, lockAll, change, remove] {
        FolderGates *gates = FolderGates::instance();
        const QString gate = selectedGate();
        const bool selected = !gate.isEmpty() && gates->isGate(gate);
        unlock->setEnabled(selected && gates->isGateLocked(gate));
        lock->setEnabled(selected && !gates->isGateLocked(gate));
        change->setEnabled(selected);
        remove->setEnabled(selected);
        lockAll->setEnabled(gates->hasUnlocked());
    };
    const auto reload = [list, status, selectedGate, updateButtons] {
        FolderGates *gates = FolderGates::instance();
        const QString current = selectedGate();
        const QStringList folders = gates->folders();
        list->clear();
        int unlocked = 0;
        QStringList missing;
        for (const QString &folder : folders) {
            const bool locked = gates->isGateLocked(folder);
            const bool exists = QFileInfo(folder).isDir();
            QString state = locked ? i18nc("@item password-gated folder state", "Locked") : i18nc("@item password-gated folder state", "Unlocked");
            if (!exists) {
                state = i18nc("@item password-gated folder state, %1 is Locked or Unlocked", "%1, missing", state);
                missing.append(QDir::toNativeSeparators(folder));
            }
            auto *item = new QTreeWidgetItem(list, {QDir::toNativeSeparators(folder), state});
            item->setIcon(0, SymbolicIcon::fromTheme(locked ? QStringLiteral("object-locked") : QStringLiteral("object-unlocked")));
            item->setData(0, Qt::UserRole, folder);
            if (folder == current) {
                list->setCurrentItem(item);
            }
            unlocked += locked ? 0 : 1;
        }
        QStringList lines;
        if (folders.isEmpty()) {
            lines.append(i18nc("@info", "No folders are protected with a password."));
        } else {
            lines.append(i18ncp("@info", "%1 folder is protected.", "%1 folders are protected.", folders.size()));
            if (unlocked > 0) {
                lines.append(i18ncp("@info",
                                    "%1 is unlocked until it is locked again or Plasma Opus quits.",
                                    "%1 are unlocked until they are locked again or Plasma Opus quits.",
                                    unlocked));
            }
        }
        if (!missing.isEmpty()) {
            lines.append(i18ncp("@info %2 is a list of folders",
                                "%2 no longer exists. Its protection is kept and applies to a new folder created there.",
                                "%2 no longer exist. Their protection is kept and applies to new folders created there.",
                                missing.size(),
                                QLocale().createSeparatedList(missing)));
        }
        status->setText(lines.join(QLatin1Char('\n')));
        updateButtons();
    };
    gatesGroup->refresh = reload;
    connect(list, &QTreeWidget::currentItemChanged, page, updateButtons);
    connect(FolderGates::instance(), &FolderGates::changed, page, reload);
    connect(protect, &QPushButton::clicked, this, [this, list, status] {
        const QString folder = m_chooseGateFolder
            ? m_chooseGateFolder()
            : QFileDialog::getExistingDirectory(this, i18nc("@title:window", "Choose a Folder to Protect"), QDir::homePath());
        if (folder.isEmpty()) {
            return;
        }
        // Select a folder that is already protected rather than asking for a password that would be refused.
        const QString gate = FolderGates::canonicalPath(folder);
        if (FolderGates::instance()->isGate(gate)) {
            for (int row = 0; row < list->topLevelItemCount(); ++row) {
                if (list->topLevelItem(row)->data(0, Qt::UserRole).toString() == gate) {
                    list->setCurrentItem(list->topLevelItem(row));
                }
            }
            status->setText(i18nc("@info", "%1 is already protected with a password.", QDir::toNativeSeparators(gate)));
            return;
        }
        FolderGateDialog::protect(this, folder);
    });
    connect(unlock, &QPushButton::clicked, this, [this, selectedGate] {
        if (const QString gate = selectedGate(); !gate.isEmpty()) {
            FolderGateDialog::unlock(this, gate);
        }
    });
    connect(lock, &QPushButton::clicked, page, [selectedGate] {
        if (const QString gate = selectedGate(); !gate.isEmpty()) {
            FolderGates::instance()->lock(gate);
        }
    });
    connect(lockAll, &QPushButton::clicked, FolderGates::instance(), &FolderGates::lockAll);
    connect(change, &QPushButton::clicked, this, [this, selectedGate] {
        if (const QString gate = selectedGate(); !gate.isEmpty()) {
            FolderGateDialog::changePassword(this, gate);
        }
    });
    connect(remove, &QPushButton::clicked, this, [this, selectedGate] {
        if (const QString gate = selectedGate(); !gate.isEmpty()) {
            FolderGateDialog::removeProtection(this, gate);
        }
    });
    reload();
    return page;
}

QWidget *SettingsDialog::createEncryptionIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("encryptionIntegrationPage"));
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(createPlasmaVaultGroup(), 1);
    layout->addWidget(createFileEncryptionGroup());
    return page;
}

QGroupBox *SettingsDialog::createPlasmaVaultGroup()
{
    auto *group = new StatusGroup(i18nc("@title:group", "Plasma Vault"));
    group->setObjectName(QStringLiteral("plasmaVaultGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *enabled = checkBox(QStringLiteral("PlasmaVaultMenu"), i18nc("@option:check", "Offer Plasma Vault's encrypted vaults in Go › Plasma Vaults"));
    layout->addWidget(enabled);
    auto *listLabel = new QLabel(i18nc("@label", "Show these vaults:"));
    layout->addWidget(listLabel);
    auto *vaults = bound(new HiddenItemsList, QStringLiteral("PlasmaVaultHidden"), "hiddenItems");
    layout->addWidget(vaults, 1);
    auto *showState =
        checkBox(QStringLiteral("PlasmaVaultShowState"), i18nc("@option:check", "Show whether each vault is open or closed beside its name and in its icon"));
    layout->addWidget(showState);
    auto *status = statusLabel(QStringLiteral("plasmaVaultStatus"));
    layout->addWidget(status);
    auto *refresh = actionButton(QStringLiteral("refreshPlasmaVaults"), i18nc("@action:button", "Refresh List"));
    refresh->setIcon(QIcon::fromTheme(QStringLiteral("view-refresh")));
    refresh->setToolTip(i18nc("@info:tooltip", "Read the vaults and their state from Plasma Vault again"));
    layout->addLayout(buttonRow({refresh}));
    auto *note = new QLabel(i18nc("@info",
                                  "Plasma Opus lists the vaults that Plasma Vault knows and never stores their passwords. Clearing a vault "
                                  "only leaves it out of Go › Plasma Vaults; it stays open or closed, and Plasma Vault's system tray applet "
                                  "and other applications still show it. Vaults added later are shown until they are cleared here. Create, "
                                  "configure or delete vaults with Plasma Vault."));
    note->setWordWrap(true);
    layout->addWidget(note);

    // Use the main window's client, so tests and the menu see the same vaults.
    const auto *menu = parentWidget() ? parentWidget()->findChild<PlasmaVaultMenu *>() : nullptr;
    QPointer<VaultClient> client = menu ? menu->client() : nullptr;
    if (!client) {
        client = new DBusVaultClient(group);
    }
    // Plasma Vault is asked for its vaults only while the list is shown, as the menu does when it opens,
    // and without waiting for it, so an unresponsive Plasma Vault doesn't block the dialog (#399).
    auto generation = std::make_shared<quint64>(0);
    const auto showVaults = [vaults, status](const QList<PlasmaVaults::Vault> &listed, const QString &error) {
        if (!error.isEmpty()) {
            status->setText(error);
            return;
        }
        QList<std::pair<QString, QString>> items;
        for (const PlasmaVaults::Vault &vault : listed) {
            items.append({vault.device, i18nc("@item vault name and status", "%1 (%2)", vault.displayName(), PlasmaVaults::statusText(vault.status))});
        }
        vaults->setItems(items);
        int open = 0;
        for (int row = 0; row < vaults->count(); ++row) {
            const PlasmaVaults::Vault &vault = listed.at(row);
            vaults->item(row)->setIcon(QIcon::fromTheme(PlasmaVaults::iconName(vault)));
            vaults->item(row)->setToolTip(i18nc("@info:tooltip %1 is the vault's folder, %2 its encrypted data folder",
                                                "Folder: %1\nEncrypted data: %2",
                                                QDir::toNativeSeparators(vault.mountPoint),
                                                QDir::toNativeSeparators(vault.device)));
            open += vault.isOpen() ? 1 : 0;
        }
        if (listed.isEmpty()) {
            status->setText(i18nc("@info", "Plasma Vault has no vaults. Create one with Go › Plasma Vaults › Create Vault… or Plasma Vault's applet."));
            return;
        }
        const QString count = i18ncp("@info", "Plasma Vault has one vault.", "Plasma Vault has %1 vaults.", listed.size());
        const QString opened = open == 0 ? i18nc("@info", "None is open.") : i18ncp("@info", "One is open.", "%1 are open.", open);
        status->setText(i18nc("@info %1 is the number of vaults, %2 the number that are open", "%1 %2", count, opened));
    };
    const auto reload = [group, enabled, status, client, generation, showVaults] {
        // A reply to an earlier request, or one arriving after the menu is turned off, is dropped.
        const quint64 request = ++*generation;
        if (!enabled->isChecked()) {
            status->setText(
                i18nc("@info", "Go › Plasma Vaults is hidden, together with any shortcut, and Plasma Opus does not ask Plasma Vault for its vaults."));
            return;
        }
        if (!client) {
            return;
        }
        if (status->text().isEmpty()) {
            status->setText(i18nc("@info", "Asking Plasma Vault for its vaults…"));
        }
        client->fetchVaults(group, [generation, request, showVaults](const QList<PlasmaVaults::Vault> &listed, const QString &error) {
            if (request == *generation) {
                showVaults(listed, error);
            }
        });
    };
    explainUnavailable(vaults, i18nc("@info:tooltip", "Available when Offer Plasma Vault's encrypted vaults is on"));
    explainUnavailable(showState, i18nc("@info:tooltip", "Available when Offer Plasma Vault's encrypted vaults is on"));
    explainUnavailable(refresh, i18nc("@info:tooltip", "Available when Offer Plasma Vault's encrypted vaults is on"));
    const auto update = [enabled, vaults, listLabel, showState, refresh] {
        listLabel->setEnabled(enabled->isChecked());
        vaults->setEnabled(enabled->isChecked());
        showState->setEnabled(enabled->isChecked());
        refresh->setEnabled(enabled->isChecked());
    };
    group->refresh = reload;
    // Loading the settings toggles the box before the list is shown.
    const auto follow = [group, reload] {
        if (group->isVisible()) {
            reload();
        }
    };
    connect(enabled, &QCheckBox::toggled, group, [enabled, update, reload, follow] {
        update();
        // Turning the menu off needs no answer from Plasma Vault.
        if (enabled->isChecked()) {
            follow();
        } else {
            reload();
        }
    });
    update();
    connect(refresh, &QPushButton::clicked, group, reload);
    if (client) {
        // Follow vaults opened, closed, added or removed while the list is shown.
        connect(client, &VaultClient::changed, group, follow);
        connect(client, &VaultClient::vaultChanged, group, follow);
    }
    return group;
}

QGroupBox *SettingsDialog::createFileEncryptionGroup()
{
    using FileEncryption::Tool;
    auto *group = new StatusGroup(i18nc("@title:group", "Files"));
    group->setObjectName(QStringLiteral("fileEncryptionGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *gnupg = checkBox(QStringLiteral("GnuPGActions"),
                           i18nc("@option:check", "Offer GnuPG's encrypt, decrypt, sign and verify actions, and Kleopatra's, in File › Encryption"));
    layout->addWidget(gnupg);
    auto *aesCrypt = checkBox(QStringLiteral("AesCryptActions"), i18nc("@option:check", "Offer AES Crypt's encrypt and decrypt actions in File › Encryption"));
    layout->addWidget(aesCrypt);
    auto *armor = checkBox(QStringLiteral("EncryptionArmor"), i18nc("@option:check", "Save encrypted files and signatures as text (.asc) unless changed"));
    armor->setToolTip(i18nc("@info:tooltip", "Chooses the text option when GnuPG's Encrypt and Sign windows open; text files can be pasted into emails"));
    layout->addWidget(armor);
    auto *form = new QFormLayout;
    auto *suffix = comboBox(QStringLiteral("EncryptedSuffix"),
                            {i18nc("@item:inlistbox encrypted file name", "Add .gpg, as GnuPG does (report.pdf.gpg)"),
                             i18nc("@item:inlistbox encrypted file name", "Add .pgp (report.pdf.pgp)")});
    suffix->setToolTip(i18nc("@info:tooltip", "Binary files encrypted with GnuPG; text files always end in .asc and AES Crypt files in .aes"));
    form->addRow(i18nc("@label:listbox", "Encrypted files:"), suffix);
    auto *decrypted = comboBox(QStringLiteral("DecryptedNames"),
                               {i18nc("@item:inlistbox decrypted file name", "Name before encryption (report.pdf)"),
                                i18nc("@item:inlistbox decrypted file name", "Marked as decrypted (report (decrypted).pdf)")});
    form->addRow(i18nc("@label:listbox", "Decrypted copies:"), decrypted);
    layout->addLayout(form);
    auto *status = statusLabel(QStringLiteral("fileEncryptionStatus"));
    layout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "Results are always new files beside the originals, which are kept. When a name is taken, a number is "
                                  "added, as in report (1).pdf. Signatures end in .sig, or .asc as text. Kleopatra's own windows name "
                                  "their files themselves, and the information panel names encrypted files whichever actions are offered."));
    note->setWordWrap(true);
    layout->addWidget(note);

    explainUnavailable(armor, i18nc("@info:tooltip", "Available when Offer GnuPG's encrypt, decrypt, sign and verify actions is on"));
    explainUnavailable(suffix, i18nc("@info:tooltip", "Available when Offer GnuPG's encrypt, decrypt, sign and verify actions is on"));
    explainUnavailable(decrypted, i18nc("@info:tooltip", "Available when GnuPG's or AES Crypt's actions are offered"));
    const auto update = [gnupg, aesCrypt, armor, suffix, decrypted, status] {
        armor->setEnabled(gnupg->isChecked());
        suffix->setEnabled(gnupg->isChecked());
        decrypted->setEnabled(gnupg->isChecked() || aesCrypt->isChecked());
        if (!gnupg->isChecked() && !aesCrypt->isChecked()) {
            status->setText(i18nc("@info", "File › Encryption is hidden, together with any shortcuts for its actions."));
            return;
        }
        QStringList lines;
        if (gnupg->isChecked()) {
            if (const QString gpg = FileEncryption::findExecutable(Tool::GnuPG); gpg.isEmpty()) {
                lines.append(FileEncryption::missingText(Tool::GnuPG));
            } else {
                lines.append(i18nc("@info %1 is a program's path", "GnuPG: %1", QDir::toNativeSeparators(gpg)));
            }
            if (FileEncryption::findExecutable(Tool::Kleopatra).isEmpty()) {
                lines.append(i18nc("@info", "Kleopatra is not installed, so its actions are hidden."));
            }
        }
        if (aesCrypt->isChecked()) {
            if (const QString aes = FileEncryption::findExecutable(Tool::AesCrypt); aes.isEmpty()) {
                lines.append(FileEncryption::missingText(Tool::AesCrypt));
            } else {
                lines.append(i18nc("@info %1 is a program's path", "AES Crypt: %1", QDir::toNativeSeparators(aes)));
            }
        }
        status->setText(lines.join(QLatin1Char('\n')));
    };
    // Tools installed while Preferences is open are found when the tab is shown again.
    group->refresh = update;
    connect(gnupg, &QCheckBox::toggled, group, update);
    connect(aesCrypt, &QCheckBox::toggled, group, update);
    update();
    return group;
}
