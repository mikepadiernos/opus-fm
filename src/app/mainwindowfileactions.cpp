// SPDX-License-Identifier: GPL-3.0-or-later

// MainWindow: File menu actions, including archives, disk images and packages.

#include "mainwindow.h"

#include "activitylock.h"
#include "foldergatedialog.h"
#include "foldergates.h"
#include "folderview.h"
#include "pane.h"
#include "passwordstore.h"
#include "settings.h"
#include "symbolicicon.h"
#include "terminallauncher.h"

#include <KActionCollection>
#include <KActionMenu>
#include <KLocalizedString>
#include <KNewFileMenu>
#include <KStandardAction>
#include <KToggleAction>
#include <Solid/Device>

#include <QMenu>
#include <QPointer>
#include <QToolButton>

QString MainWindow::passwordFolder(Pane *pane, const KFileItemList &selected)
{
    QUrl url;
    if (selected.size() == 1 && selected.first().isDir()) {
        url = selected.first().url();
    } else if (selected.isEmpty()) {
        if (const QString gate = FolderGates::instance()->lockedGateFor(pane->url()); !gate.isEmpty()) {
            return gate;
        }
        url = pane->url();
    }
    const QString path = FolderGates::localPath(url);
    return path.isEmpty() ? QString() : FolderGates::canonicalPath(path);
}

void MainWindow::setupFileActions(KActionCollection *actions)
{
    m_newFileMenu = new KNewFileMenu(this);
    m_newFileMenu->setParentWidget(this);
    m_newFileMenu->setPopupMode(QToolButton::InstantPopup);
    actions->addAction(QStringLiteral("new_menu"), m_newFileMenu);
    actions->setDefaultShortcut(m_newFileMenu, Qt::CTRL | Qt::Key_N);
    connect(m_newFileMenu, &QAction::triggered, this, &MainWindow::showNewMenu);
    connect(m_newFileMenu->menu(), &QMenu::aboutToShow, this, [this] {
        m_newFileMenu->setWorkingDirectory(activePane()->url());
        m_newFileMenu->checkUpToDate();
    });

    QAction *newFolder = actions->addAction(QStringLiteral("new_folder"), this, &MainWindow::newFolder);
    newFolder->setText(i18nc("@action", "New Folder…"));
    newFolder->setIcon(QIcon::fromTheme(QStringLiteral("folder-new")));
    actions->setDefaultShortcut(newFolder, Qt::Key_F7);
    m_newFileMenu->setNewFolderShortcutAction(newFolder);

    QAction *copyTo = actions->addAction(QStringLiteral("copy_to_other_pane"), this, &MainWindow::copyToOtherPane);
    copyTo->setText(i18nc("@action", "Copy to Other Pane"));
    copyTo->setIcon(QIcon::fromTheme(QStringLiteral("edit-copy")));
    actions->setDefaultShortcut(copyTo, Qt::Key_F5);

    QAction *moveTo = actions->addAction(QStringLiteral("move_to_other_pane"), this, &MainWindow::moveToOtherPane);
    moveTo->setText(i18nc("@action", "Move to Other Pane"));
    moveTo->setIcon(QIcon::fromTheme(QStringLiteral("edit-move")));
    actions->setDefaultShortcut(moveTo, Qt::Key_F6);

    QAction *renameAction = actions->addAction(QStringLiteral("rename"), this, &MainWindow::rename);
    renameAction->setText(i18nc("@action", "Rename…"));
    renameAction->setIcon(QIcon::fromTheme(QStringLiteral("edit-rename")));
    actions->setDefaultShortcut(renameAction, Qt::Key_F2);
    QAction *batchRenameAction = actions->addAction(QStringLiteral("batch_rename"), this, &MainWindow::batchRename);
    batchRenameAction->setText(i18nc("@action", "Batch Rename…"));
    batchRenameAction->setIcon(QIcon::fromTheme(QStringLiteral("edit-rename")));
    actions->setDefaultShortcut(batchRenameAction, Qt::SHIFT | Qt::Key_F2);
    QAction *editMetadata = actions->addAction(QStringLiteral("edit_metadata"), this, &MainWindow::editMetadata);
    editMetadata->setText(i18nc("@action", "Edit Metadata…"));
    editMetadata->setIcon(QIcon::fromTheme(QStringLiteral("document-edit")));

    QAction *symlink = actions->addAction(QStringLiteral("create_symlink"), this, &MainWindow::createSymlink);
    symlink->setText(i18nc("@action", "Create Symbolic Link…"));
    symlink->setIcon(QIcon::fromTheme(QStringLiteral("emblem-symbolic-link")));

    QAction *trashAction = actions->addAction(QStringLiteral("move_to_trash"), this, &MainWindow::trash);
    trashAction->setText(i18nc("@action", "Move to Trash"));
    trashAction->setIcon(QIcon::fromTheme(QStringLiteral("user-trash")));
    actions->setDefaultShortcuts(trashAction, {Qt::Key_F8, Qt::Key_Delete});

    QAction *deleteAction = actions->addAction(QStringLiteral("delete"), this, &MainWindow::deletePermanently);
    deleteAction->setText(i18nc("@action", "Delete Permanently"));
    deleteAction->setIcon(QIcon::fromTheme(QStringLiteral("edit-delete")));
    actions->setDefaultShortcut(deleteAction, Qt::SHIFT | Qt::Key_Delete);

    QAction *properties = actions->addAction(QStringLiteral("properties"), this, &MainWindow::showProperties);
    properties->setText(i18nc("@action", "Properties"));
    properties->setIcon(QIcon::fromTheme(QStringLiteral("document-properties")));
    actions->setDefaultShortcut(properties, Qt::ALT | Qt::Key_Return);

    QAction *occupiedSpace = actions->addAction(QStringLiteral("calculate_occupied_space"), this, &MainWindow::calculateOccupiedSpace);
    occupiedSpace->setText(i18nc("@action", "Calculate Occupied Space"));
    occupiedSpace->setIcon(QIcon::fromTheme(QStringLiteral("dialog-information")));
    QAction *contentChart = actions->addAction(QStringLiteral("content_chart"), this, &MainWindow::showContentChart);
    contentChart->setText(i18nc("@action", "Folder Content Chart"));
    contentChart->setIcon(QIcon::fromTheme(QStringLiteral("view-statistics")));
    QAction *search = actions->addAction(QStringLiteral("search_folder"), this, &MainWindow::showSearch);
    search->setText(i18nc("@action", "Search Current Folder…"));
    search->setToolTip(i18nc("@info:tooltip", "Search the active pane's folder"));
    search->setIcon(QIcon::fromTheme(QStringLiteral("edit-find")));
    actions->setDefaultShortcut(search, Qt::CTRL | Qt::ALT | Qt::Key_F);
    QAction *indexStatus = actions->addAction(QStringLiteral("index_status"), this, &MainWindow::showIndexStatus);
    indexStatus->setText(i18nc("@action", "Indexing Status…"));
    indexStatus->setToolTip(i18nc("@info:tooltip", "Show the file indexer's state, indexed folders and coverage of the current folder"));
    indexStatus->setIcon(QIcon::fromTheme(QStringLiteral("baloo")));
    QAction *duplicateFinder = actions->addAction(QStringLiteral("find_duplicates"), this, &MainWindow::showDuplicateFinder);
    duplicateFinder->setText(i18nc("@action", "Find Duplicate Files…"));
    QAction *compareFolders = actions->addAction(QStringLiteral("compare_pane_folders"), this, &MainWindow::comparePaneFolders);
    compareFolders->setText(i18nc("@action", "Compare Pane Folders"));
    QAction *filteredComparison = actions->addAction(QStringLiteral("compare_folders_filtered"), this, &MainWindow::compareFoldersFiltered);
    filteredComparison->setText(i18nc("@action", "Compare and Synchronize Folders…"));
    QAction *cloudSync = actions->addAction(QStringLiteral("cloud_sync"), this, &MainWindow::showCloudSync);
    cloudSync->setText(i18nc("@action", "Cloud Sync…"));
    cloudSync->setIcon(QIcon::fromTheme(QStringLiteral("folder-cloud")));
    cloudSync->setToolTip(i18nc("@info:tooltip", "Keep local folders synchronized with cloud and network folders"));
    QAction *cloudActivity = actions->addAction(QStringLiteral("cloud_activity"), this, &MainWindow::showCloudActivity);
    cloudActivity->setText(i18nc("@action", "Cloud Activity…"));
    cloudActivity->setIcon(QIcon::fromTheme(QStringLiteral("network-transmit-receive")));
    cloudActivity->setToolTip(i18nc("@info:tooltip", "Show cloud connections, transfers, speeds and recent errors"));
    QAction *createChecksum = actions->addAction(QStringLiteral("create_checksum"), this, &MainWindow::createChecksumFile);
    createChecksum->setText(i18nc("@action", "Create SHA-256 Checksum File…"));
    QAction *verifyChecksum = actions->addAction(QStringLiteral("verify_checksum"), this, &MainWindow::verifyChecksumFile);
    verifyChecksum->setText(i18nc("@action", "Verify SHA-256 Checksum File"));
    QAction *splitFile = actions->addAction(QStringLiteral("split_file"), this, &MainWindow::splitFile);
    splitFile->setText(i18nc("@action", "Split File…"));
    QAction *combineFiles = actions->addAction(QStringLiteral("combine_files"), this, &MainWindow::combineFiles);
    combineFiles->setText(i18nc("@action", "Combine Files…"));

    auto *encryption = new KActionMenu(SymbolicIcon::fromTheme(QStringLiteral("document-encrypt")), i18nc("@action", "Encryption"), this);
    encryption->setToolTip(i18nc("@info:tooltip", "Encrypt, decrypt, sign or verify the selected files"));
    encryption->setPopupMode(QToolButton::InstantPopup);
    actions->addAction(QStringLiteral("encryption"), encryption);
    QMenu *encryptionMenu = encryption->menu();
    encryptionMenu->setToolTipsVisible(true);
    const auto addEncryptionAction = [this, actions, encryptionMenu](const QString &name, const QString &text, const QString &icon, auto slot) {
        QAction *action = actions->addAction(name, this, slot);
        action->setText(text);
        action->setIcon(SymbolicIcon::fromTheme(icon));
        encryptionMenu->addAction(action);
        return action;
    };
    const auto runOperation = [this](FileEncryption::Operation operation) {
        return [this, operation] {
            encryptSelection(operation);
        };
    };
    addEncryptionAction(QStringLiteral("encrypt_files"),
                        i18nc("@action", "Encrypt…"),
                        QStringLiteral("document-encrypt"),
                        runOperation(FileEncryption::Operation::Encrypt));
    addEncryptionAction(QStringLiteral("decrypt_files"),
                        i18nc("@action", "Decrypt"),
                        QStringLiteral("document-decrypt"),
                        runOperation(FileEncryption::Operation::Decrypt));
    addEncryptionAction(QStringLiteral("sign_files"),
                        i18nc("@action", "Sign…"),
                        QStringLiteral("document-sign"),
                        runOperation(FileEncryption::Operation::Sign));
    addEncryptionAction(QStringLiteral("verify_signatures"),
                        i18nc("@action", "Verify Signature"),
                        QStringLiteral("document-edit-verify"),
                        runOperation(FileEncryption::Operation::Verify));
    encryptionMenu->addSeparator();
    addEncryptionAction(QStringLiteral("aes_encrypt_files"),
                        i18nc("@action", "Encrypt with AES Crypt…"),
                        QStringLiteral("document-encrypt"),
                        runOperation(FileEncryption::Operation::AesEncrypt));
    addEncryptionAction(QStringLiteral("aes_decrypt_files"),
                        i18nc("@action", "Decrypt with AES Crypt…"),
                        QStringLiteral("document-decrypt"),
                        runOperation(FileEncryption::Operation::AesDecrypt));
    encryptionMenu->addSeparator();
    addEncryptionAction(QStringLiteral("kleopatra_encrypt_sign"),
                        i18nc("@action", "Sign and Encrypt with Kleopatra…"),
                        QStringLiteral("document-edit-sign-encrypt"),
                        [this] {
                            openSelectionInKleopatra(false);
                        })
        ->setToolTip(i18nc("@info:tooltip", "Open Kleopatra's own sign and encrypt dialog for the selected files"));
    addEncryptionAction(QStringLiteral("kleopatra_decrypt_verify"),
                        i18nc("@action", "Decrypt and Verify with Kleopatra…"),
                        QStringLiteral("document-edit-decrypt-verify"),
                        [this] {
                            openSelectionInKleopatra(true);
                        })
        ->setToolTip(i18nc("@info:tooltip", "Open Kleopatra's own decrypt and verify dialog for the selected files"));
    connect(encryptionMenu, &QMenu::aboutToShow, this, &MainWindow::updateEncryptionActions);
    // The menu disables actions that do not suit the selection; shortcuts check the selection themselves.
    connect(encryptionMenu, &QMenu::aboutToHide, this, [encryptionMenu] {
        for (QAction *action : encryptionMenu->actions()) {
            action->setEnabled(true);
        }
    });

    QAction *terminal = actions->addAction(QStringLiteral("open_terminal"), this, &MainWindow::openTerminal);
    terminal->setText(i18nc("@action", "Open Terminal Here"));
    terminal->setIcon(QIcon::fromTheme(QStringLiteral("utilities-terminal")));
    actions->setDefaultShortcut(terminal, Qt::SHIFT | Qt::Key_F4);
    auto *terminalWith = new KActionMenu(QIcon::fromTheme(QStringLiteral("utilities-terminal")), i18nc("@action", "Open Terminal With"), this);
    terminalWith->setToolTip(i18nc("@info:tooltip", "Open the active folder in a chosen terminal application"));
    terminalWith->setPopupMode(QToolButton::InstantPopup);
    actions->addAction(QStringLiteral("open_terminal_with"), terminalWith);
    QMenu *terminalWithMenu = terminalWith->menu();
    terminalWithMenu->setToolTipsVisible(true);
    for (const TerminalProviders::Provider provider : TerminalProviders::separateProviders()) {
        QAction *entry = terminalWithMenu->addAction(QIcon::fromTheme(TerminalProviders::iconName(provider)), TerminalProviders::name(provider));
        entry->setObjectName(QStringLiteral("openTerminalWith_") + TerminalProviders::id(provider));
        entry->setData(static_cast<int>(provider));
        connect(entry, &QAction::triggered, this, [this, provider] {
            TerminalLauncher::open(provider, activePane()->url(), this, [window = QPointer<MainWindow>(this)](const QString &message) {
                if (window) {
                    window->showStatusMessage(message);
                }
            });
        });
    }
    connect(terminalWithMenu, &QMenu::aboutToShow, this, [terminalWithMenu] {
        const QList<QAction *> entries = terminalWithMenu->actions();
        for (QAction *entry : entries) {
            const auto provider = static_cast<TerminalProviders::Provider>(entry->data().toInt());
            const QString reason = TerminalProviders::unavailableReason(provider);
            entry->setEnabled(reason.isEmpty());
            entry->setToolTip(reason.isEmpty()
                                  ? i18nc("@info:tooltip %1 is a terminal application", "Open the active folder in %1", TerminalProviders::name(provider))
                                  : reason);
        }
    });
    QAction *customCommand = actions->addAction(QStringLiteral("custom_command"), this, &MainWindow::showCustomCommand);
    customCommand->setText(i18nc("@action", "Scripts and Custom Commands…"));
    customCommand->setIcon(QIcon::fromTheme(QStringLiteral("system-run")));
    refreshCustomCommandActions();
    QAction *transferQueue = actions->addAction(QStringLiteral("transfer_queue"), this, &MainWindow::showTransferQueue);
    transferQueue->setText(i18nc("@action", "Transfer Queue…"));
    transferQueue->setIcon(QIcon::fromTheme(QStringLiteral("view-list-details")));
    QAction *downloads = actions->addAction(QStringLiteral("downloads"), this, [this] {
        showDownloads();
    });
    downloads->setText(i18nc("@action", "Downloads…"));
    downloads->setIcon(QIcon::fromTheme(QStringLiteral("folder-download")));
    downloads->setToolTip(i18nc("@info:tooltip", "Show the download list, which also opens on its own with opus-fm --downloads"));
    QAction *addDownload = actions->addAction(QStringLiteral("add_download"), this, &MainWindow::addDownload);
    addDownload->setText(i18nc("@action", "Add Download…"));
    addDownload->setIcon(QIcon::fromTheme(QStringLiteral("download")));
    addDownload->setToolTip(i18nc("@info:tooltip", "Download addresses, magnet links, streams or the files linked from a web page into the active folder"));
    QAction *passwords = actions->addAction(QStringLiteral("passwords"), this, [this] {
        showPasswords();
    });
    passwords->setText(i18nc("@action", "Passwords…"));
    passwords->setIcon(QIcon::fromTheme(QStringLiteral("dialog-password")));
    passwords->setToolTip(i18nc("@info:tooltip", "Manage the pass password store, which also opens on its own with opus-fm --passwords"));
    QAction *openInPasswords = actions->addAction(QStringLiteral("open_in_passwords"), this, [this] {
        const KFileItemList items = activePane()->view()->selectedItems();
        const QString store = PasswordStore::directory();
        if (items.size() != 1 || items.first().localPath().isEmpty()) {
            return;
        }
        const QString path = items.first().localPath();
        const QString entry = PasswordStore::entryForFile(store, path);
        showPasswords(entry.isEmpty() ? PasswordStore::folderForPath(store, path).value_or(QString()) : entry);
    });
    openInPasswords->setText(i18nc("@action", "Open in Passwords"));
    openInPasswords->setIcon(QIcon::fromTheme(QStringLiteral("dialog-password")));
    openInPasswords->setToolTip(i18nc("@info:tooltip", "Show this folder or entry of the password store in Passwords"));
    QAction *operations = actions->addAction(QStringLiteral("operations"), this, &MainWindow::showOperations);
    operations->setText(i18nc("@action", "Operations…"));
    operations->setIcon(QIcon::fromTheme(QStringLiteral("view-history")));
    operations->setToolTip(i18nc("@info:tooltip", "Show the running and finished file operations of this session"));
    QAction *editor = actions->addAction(QStringLiteral("open_editor"), this, &MainWindow::openEditor);
    editor->setText(i18nc("@action", "Open Editor"));
    editor->setIcon(SymbolicIcon::fromTheme(QStringLiteral("view-pim-notes")));
    QAction *editFile = actions->addAction(QStringLiteral("edit_file"), this, &MainWindow::editFile);
    editFile->setText(i18nc("@action", "Edit"));
    editFile->setIcon(SymbolicIcon::fromTheme(QStringLiteral("document-edit")));
    actions->setDefaultShortcut(editFile, Qt::Key_F4);
    auto *editWith = new KActionMenu(SymbolicIcon::fromTheme(QStringLiteral("document-edit")), i18nc("@action", "Edit With"), this);
    editWith->setToolTip(i18nc("@info:tooltip", "Open the selected files in a chosen text editor"));
    editWith->setPopupMode(QToolButton::InstantPopup);
    actions->addAction(QStringLiteral("edit_with"), editWith);
    QMenu *editWithMenu = editWith->menu();
    editWithMenu->setToolTipsVisible(true);
    for (const EditorProviders::Editor editorProvider : EditorProviders::editors()) {
        QAction *entry = editWithMenu->addAction(QIcon::fromTheme(EditorProviders::iconName(editorProvider)), EditorProviders::name(editorProvider));
        entry->setObjectName(QStringLiteral("editWith_") + EditorProviders::id(editorProvider));
        entry->setData(static_cast<int>(editorProvider));
        connect(entry, &QAction::triggered, this, [this, editorProvider] {
            editWithEditor(editorProvider);
        });
    }
    connect(editWithMenu, &QMenu::aboutToShow, this, [editWithMenu] {
        const QList<QAction *> entries = editWithMenu->actions();
        for (QAction *entry : entries) {
            const auto editorProvider = static_cast<EditorProviders::Editor>(entry->data().toInt());
            const QString reason = EditorProviders::unavailableReason(editorProvider);
            entry->setEnabled(reason.isEmpty());
            if (!reason.isEmpty()) {
                entry->setToolTip(reason);
            } else if (EditorProviders::runsInTerminal(editorProvider)) {
                entry->setToolTip(EditorProviders::usesSeparateTerminal() ? i18nc("@info:tooltip %1 is a text editor",
                                                                                  "Open the selected files with %1 in a separate terminal",
                                                                                  EditorProviders::name(editorProvider))
                                                                          : i18nc("@info:tooltip %1 is a text editor",
                                                                                  "Open the selected files with %1 in the embedded terminal",
                                                                                  EditorProviders::name(editorProvider)));
            } else {
                entry->setToolTip(i18nc("@info:tooltip %1 is a text editor", "Open the selected files in %1", EditorProviders::name(editorProvider)));
            }
        }
    });
    auto *openInOffice = new KActionMenu(SymbolicIcon::fromTheme(QStringLiteral("x-office-document")), i18nc("@action", "Open in Office Application"), this);
    openInOffice->setToolTip(i18nc("@info:tooltip", "Open the selected documents, spreadsheets or presentations in a chosen office application"));
    openInOffice->setPopupMode(QToolButton::InstantPopup);
    actions->addAction(QStringLiteral("open_in_office"), openInOffice);
    QMenu *openInOfficeMenu = openInOffice->menu();
    openInOfficeMenu->setToolTipsVisible(true);
    for (const OfficeApps::App app : OfficeApps::apps()) {
        QAction *entry = openInOfficeMenu->addAction(QIcon::fromTheme(OfficeApps::iconName(app)), OfficeApps::name(app));
        entry->setObjectName(QStringLiteral("openInOffice_") + OfficeApps::id(app));
        entry->setData(static_cast<int>(app));
        connect(entry, &QAction::triggered, this, [this, app] {
            openInOfficeApp(app);
        });
    }
    connect(openInOfficeMenu, &QMenu::aboutToShow, this, [this, openInOfficeMenu] {
        QList<OfficeApps::Kind> kinds;
        const KFileItemList items = actionItems();
        for (const KFileItem &item : items) {
            const OfficeApps::Kind kind = OfficeApps::kind(item.mimetype());
            if (!kinds.contains(kind)) {
                kinds.append(kind);
            }
        }
        const QList<QAction *> entries = openInOfficeMenu->actions();
        for (QAction *entry : entries) {
            const auto app = static_cast<OfficeApps::App>(entry->data().toInt());
            const QString reason = OfficeApps::unavailableReason(app, kinds);
            entry->setEnabled(reason.isEmpty());
            entry->setToolTip(reason.isEmpty() ? i18nc("@info:tooltip %1 is an office application", "Open the selected documents in %1", OfficeApps::name(app))
                                               : reason);
        }
    });
    QAction *sendToDevice = actions->addAction(QStringLiteral("kdeconnect_send"), this, &MainWindow::sendToDevice);
    sendToDevice->setText(i18nc("@action", "Send to Device…"));
    sendToDevice->setToolTip(i18nc("@info:tooltip", "Send the selected files to a paired device with KDE Connect"));
    sendToDevice->setIcon(SymbolicIcon::fromTheme(QStringLiteral("smartphone")));
    QAction *sendByEmail = actions->addAction(QStringLiteral("send_by_email"), this, &MainWindow::sendByEmail);
    sendByEmail->setText(i18nc("@action", "Send by Email…"));
    sendByEmail->setToolTip(i18nc("@info:tooltip", "Open a new message in your mail client with the selected files attached"));
    sendByEmail->setIcon(SymbolicIcon::fromTheme(QStringLiteral("mail-send")));
    QAction *shareOnNetwork = actions->addAction(QStringLiteral("share_on_network"), this, &MainWindow::shareOnNetwork);
    shareOnNetwork->setText(i18nc("@action", "Share on Local Network…"));
    shareOnNetwork->setToolTip(
        i18nc("@info:tooltip", "Share the selected items, or the current folder, with browsers on the local network for a limited time"));
    shareOnNetwork->setIcon(SymbolicIcon::fromTheme(QStringLiteral("network-server")));
    auto *actAsAdmin = new KToggleAction(SymbolicIcon::fromTheme(QStringLiteral("system-switch-user")), i18nc("@action", "Act as Administrator"), this);
    actAsAdmin->setToolTip(i18nc("@info:tooltip", "Open the current local folder with administrator rights through KIO's admin worker"));
    actions->addAction(QStringLiteral("act_as_admin"), actAsAdmin);
    connect(actAsAdmin, &KToggleAction::triggered, this, &MainWindow::setActingAsAdministrator);
    QAction *protectFolder = actions->addAction(QStringLiteral("protect_folder"), this, [this] {
        FolderGateDialog::protect(this, passwordFolder(activePane(), actionItems()));
    });
    protectFolder->setText(i18nc("@action", "Protect with Password…"));
    protectFolder->setToolTip(i18nc("@info:tooltip", "Require a password before Plasma Opus shows the selected folder's contents; this is not encryption"));
    protectFolder->setIcon(SymbolicIcon::fromTheme(QStringLiteral("folder-locked")));
    QAction *unlockFolder = actions->addAction(QStringLiteral("unlock_folder"), this, [this] {
        FolderGateDialog::unlock(this, passwordFolder(activePane(), actionItems()));
    });
    unlockFolder->setText(i18nc("@action", "Unlock…"));
    unlockFolder->setToolTip(i18nc("@info:tooltip", "Enter the password of the selected protected folder to show its contents"));
    unlockFolder->setIcon(SymbolicIcon::fromTheme(QStringLiteral("object-unlocked")));
    QAction *changeFolderPassword = actions->addAction(QStringLiteral("change_folder_password"), this, [this] {
        FolderGateDialog::changePassword(this, passwordFolder(activePane(), actionItems()));
    });
    changeFolderPassword->setText(i18nc("@action", "Change Password…"));
    changeFolderPassword->setToolTip(i18nc("@info:tooltip", "Change the password of the selected protected folder"));
    changeFolderPassword->setIcon(SymbolicIcon::fromTheme(QStringLiteral("lock-edit")));
    QAction *removeFolderPassword = actions->addAction(QStringLiteral("remove_folder_password"), this, [this] {
        FolderGateDialog::removeProtection(this, passwordFolder(activePane(), actionItems()));
    });
    removeFolderPassword->setText(i18nc("@action", "Remove Password Protection…"));
    removeFolderPassword->setToolTip(i18nc("@info:tooltip", "Stop requiring a password for the selected protected folder"));
    removeFolderPassword->setIcon(SymbolicIcon::fromTheme(QStringLiteral("edit-delete-remove")));
    QAction *lockFolders = actions->addAction(QStringLiteral("lock_protected_folders"), FolderGates::instance(), &FolderGates::lockAll);
    lockFolders->setText(i18nc("@action", "Lock Protected Folders"));
    lockFolders->setToolTip(i18nc("@info:tooltip", "Lock every unlocked password-protected folder again"));
    lockFolders->setIcon(SymbolicIcon::fromTheme(QStringLiteral("object-locked")));
    QAction *lockActivity = actions->addAction(QStringLiteral("lock_activity"), this, &ActivityLock::lockCurrent);
    lockActivity->setText(i18nc("@action", "Lock This Activity"));
    lockActivity->setToolTip(i18nc("@info:tooltip", "Ask for your password or fingerprint before this Plasma Activity can be used again"));
    lockActivity->setIcon(SymbolicIcon::fromTheme(QStringLiteral("system-lock-screen")));
    lockActivity->setVisible(ActivityLock::isInstalled());
    connect(FolderGates::instance(), &FolderGates::changed, this, &MainWindow::updateActions);
    QAction *mountManager = actions->addAction(QStringLiteral("mount_manager"), this, &MainWindow::showMountManager);
    mountManager->setText(i18nc("@action", "Mount Manager…"));
    mountManager->setToolTip(i18nc("@info:tooltip", "List file systems and mount, unmount or eject them"));
    mountManager->setIcon(SymbolicIcon::fromTheme(QStringLiteral("drive-harddisk")));
    QAction *compare = actions->addAction(QStringLiteral("compare_files"), this, &MainWindow::compareFiles);
    compare->setText(i18nc("@action", "Compare Files"));
    compare->setIcon(QIcon::fromTheme(QStringLiteral("document-edit")));
    QAction *compareImages = actions->addAction(QStringLiteral("compare_images"), this, &MainWindow::compareImages);
    compareImages->setText(i18nc("@action", "Compare Images"));
    compareImages->setToolTip(i18nc("@info:tooltip", "Show the selected images side by side in the gallery"));
    compareImages->setIcon(SymbolicIcon::fromTheme(QStringLiteral("view-split-left-right")));
    QAction *compareDocuments = actions->addAction(QStringLiteral("compare_documents"), this, &MainWindow::compareDocuments);
    compareDocuments->setText(i18nc("@action", "Compare Documents"));
    compareDocuments->setToolTip(i18nc("@info:tooltip", "Open the two selected documents side by side in a document viewer"));
    compareDocuments->setIcon(SymbolicIcon::fromTheme(QStringLiteral("view-split-left-right")));
    QAction *exportDefault = actions->add<QAction>(QStringLiteral("export_listing"));
    exportDefault->setText(i18nc("@action", "Export Listing…"));
    connect(exportDefault, &QAction::triggered, this, [this] {
        exportListing(Settings::listingExportFormat() == Settings::EnumListingExportFormat::Pdf);
    });
    QAction *exportCsv = actions->add<QAction>(QStringLiteral("export_listing_csv"));
    exportCsv->setText(i18nc("@action", "Export Listing to CSV…"));
    connect(exportCsv, &QAction::triggered, this, [this] {
        exportListing(false);
    });
    QAction *exportPdf = actions->add<QAction>(QStringLiteral("export_listing_pdf"));
    exportPdf->setText(i18nc("@action", "Export Listing to PDF…"));
    connect(exportPdf, &QAction::triggered, this, [this] {
        exportListing(true);
    });

    KStandardAction::quit(this, &MainWindow::close, actions);
}

void MainWindow::setupArchiveActions(KActionCollection *actions)
{
    QAction *compressAction = actions->addAction(QStringLiteral("compress"), this, &MainWindow::compress);
    compressAction->setText(i18nc("@action", "Compress…"));
    compressAction->setIcon(QIcon::fromTheme(QStringLiteral("archive-insert")));

    QAction *addToArchiveAction = actions->addAction(QStringLiteral("add_to_archive"), this, &MainWindow::addToArchive);
    addToArchiveAction->setText(i18nc("@action", "Add to Archive…"));
    addToArchiveAction->setToolTip(i18nc("@info:tooltip", "Add the selection to an existing archive with Ark"));
    addToArchiveAction->setIcon(QIcon::fromTheme(QStringLiteral("archive-insert")));

    QAction *extract = actions->addAction(QStringLiteral("extract_to_other_pane"), this, &MainWindow::extractToOtherPane);
    extract->setText(i18nc("@action", "Extract to Other Pane"));
    extract->setIcon(QIcon::fromTheme(QStringLiteral("archive-extract")));

    QAction *extractProtected = actions->addAction(QStringLiteral("extract_protected_archive"), this, &MainWindow::extractProtectedToOtherPane);
    extractProtected->setText(i18nc("@action", "Extract Password-Protected Archive to Other Pane…"));
    extractProtected->setIcon(QIcon::fromTheme(QStringLiteral("archive-extract")));

    QAction *testArchive = actions->addAction(QStringLiteral("test_archive_integrity"), this, &MainWindow::testArchiveIntegrity);
    testArchive->setText(i18nc("@action", "Test Archive Integrity…"));
    testArchive->setIcon(QIcon::fromTheme(QStringLiteral("dialog-ok-apply")));

    QAction *openInArk = actions->addAction(QStringLiteral("open_in_ark"), this, &MainWindow::openInArk);
    openInArk->setText(i18nc("@action", "Open in Ark"));
    openInArk->setToolTip(i18nc("@info:tooltip", "Open the archive in Ark to add, rename or remove its entries"));
    openInArk->setIcon(QIcon::fromTheme(QStringLiteral("ark")));

    QAction *mountImage = actions->addAction(QStringLiteral("mount_disk_image"), this, [this] {
        setDiskImageMounted(true);
    });
    mountImage->setText(i18nc("@action", "Mount Disk Image"));
    mountImage->setToolTip(i18nc("@info:tooltip", "Mount the selected ISO or disk image with Dolphin's Mount ISO plugin"));
    mountImage->setIcon(QIcon::fromTheme(QStringLiteral("media-mount")));

    QAction *unmountImage = actions->addAction(QStringLiteral("unmount_disk_image"), this, [this] {
        setDiskImageMounted(false);
    });
    unmountImage->setText(i18nc("@action", "Unmount Disk Image"));
    unmountImage->setIcon(QIcon::fromTheme(QStringLiteral("media-eject")));

    QAction *applicationPackage = actions->addAction(QStringLiteral("application_package"), this, &MainWindow::showApplicationPackage);
    applicationPackage->setText(i18nc("@action", "Application Package…"));
    applicationPackage->setToolTip(i18nc("@info:tooltip", "Show the selected AppImage, Flatpak or snap package and run, install, update or remove it"));
    applicationPackage->setIcon(QIcon::fromTheme(QStringLiteral("package-x-generic")));
}
