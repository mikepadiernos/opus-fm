// SPDX-License-Identifier: GPL-3.0-or-later

#include "fileoperations.h"

#include "activityreporting.h"
#include "appimagelauncher.h"
#include "executables.h"
#include "foldergates.h"
#include "folderview.h"
#include "librarymovetracker.h"
#include "newfolderdrop.h"
#include "operationhistory.h"
#include "passwordstore.h"
#include "passwordswindow.h"
#include "settings.h"
#include "symbolicicon.h"
#include "symlinks.h"
#include "transferqueue.h"

#include <KFileItemListProperties>
#include <KFileUtils>
#include <KIO/CopyJob>
#include <KIO/DeleteOrTrashJob>
#include <KIO/DropJob>
#include <KIO/FileUndoManager>
#include <KIO/JobUiDelegate>
#include <KIO/JobUiDelegateFactory>
#include <KIO/MkdirJob>
#include <KIO/OpenUrlJob>
#include <KIO/Paste>
#include <KIO/PasteJob>
#include <KIO/RenameFileDialog>
#include <KIO/SimpleJob>
#include <KJobWidgets>
#include <KLocalizedString>
#include <KMessageBox>
#include <KPropertiesDialog>
#include <KProtocolManager>
#include <KTerminalLauncherJob>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QDropEvent>
#include <QFileInfo>
#include <QInputDialog>
#include <QMenu>
#include <QMimeData>
#include <QPointer>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>

#include <sys/stat.h>

#include <memory>

namespace
{
/**
 * Hides the drop menu entry of KIO's own "Move Into New Folder" plugin
 * (KF 6.11 and later), which @p replacement supersedes. The plugin is
 * local-only and bypasses the transfer queue, so only its entry is hidden and
 * other drop plugins stay. It is matched by KIO's translated label; if that
 * changes, both entries show.
 */
void hideKioMoveIntoNewFolder(QAction *replacement)
{
    const QString kioLabel = i18ndc("kio6", "@action:inmenu Context menu shown when files are dragged", "Move Into New Folder");
    const QList<QWidget *> widgets = QApplication::topLevelWidgets();
    for (QWidget *widget : widgets) {
        auto *menu = qobject_cast<QMenu *>(widget);
        if (!menu || !menu->actions().contains(replacement)) {
            continue;
        }
        const QList<QAction *> actions = menu->actions();
        for (QAction *action : actions) {
            if (action != replacement && action->text() == kioLabel) {
                action->setVisible(false);
            }
        }
    }
}

void attachWindow(KJob *job, QWidget *window)
{
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, window));
    KJobWidgets::setWindow(job, window);
}

/**
 * Adds Move into New Folder… to the drop menu of @p job. KIO only shows
 * application actions set before it builds the menu, so the action is added
 * now and its sources and state are filled in when the menu is about to show.
 * KIO ends the drop job when the action is chosen, so it only starts the work.
 */
void addMoveIntoNewFolderAction(KIO::DropJob *job, const QUrl &destination, QWidget *window)
{
    auto *action = new QAction(SymbolicIcon::fromTheme(QStringLiteral("folder-new")), i18nc("@action:inmenu", "Move into New Folder…"), job);
    auto sources = std::make_shared<QList<QUrl>>();
    QObject::connect(job, &KIO::DropJob::popupMenuAboutToShow, action, [action, sources, destination](const KFileItemListProperties &items) {
        *sources = items.urlList();
        const bool movable = items.supportsMoving() || (items.supportsReading() && items.supportsDeleting());
        action->setEnabled(movable && KProtocolManager::supportsMakeDir(destination) && NewFolderDrop::canMoveInto(*sources, destination));
        hideKioMoveIntoNewFolder(action);
    });
    const QPointer<QWidget> safeWindow(window);
    QObject::connect(action, &QAction::triggered, qApp, [sources, destination, safeWindow] {
        // Ask once the drop menu has closed and been deleted.
        const QList<QUrl> chosen = *sources;
        QTimer::singleShot(0, qApp, [chosen, destination, safeWindow] {
            FileOperations::askMoveIntoNewFolder(chosen, destination, safeWindow);
        });
    });
    job->setApplicationActions({action});
}

/**
 * Whether a transfer is refused because a source is, is inside or contains a
 * locked password-gated folder, or the destination is inside one; reports
 * the refusal. Copies, the trash and folders outside Plasma Opus would
 * otherwise show the contents without the password.
 */
bool refusedByGates(const QList<QUrl> &sources, const QUrl &destination, QWidget *window)
{
    const FolderGates *gates = FolderGates::instance();
    if (!gates->hasLocked()) {
        return false;
    }
    const bool refused = (destination.isValid() && gates->isLocked(destination)) || std::any_of(sources.cbegin(), sources.cend(), [gates](const QUrl &url) {
                             return gates->touchesLocked(url);
                         });
    if (refused) {
        KMessageBox::error(window,
                           i18nc("@info",
                                 "Items in or containing a folder that is protected with a password cannot be copied, moved or deleted until the folder "
                                 "is unlocked."),
                           i18nc("@title:window", "Folder Is Locked"));
    }
    return refused;
}

/// Moves password gates along with folders that a move job moves.
void trackGateMoves(KIO::CopyJob *job)
{
    if (!job || job->operationMode() != KIO::CopyJob::Move || FolderGates::instance()->folders().isEmpty()) {
        return;
    }
    QObject::connect(job,
                     &KIO::CopyJob::copyingDone,
                     FolderGates::instance(),
                     [](KIO::Job *, const QUrl &from, const QUrl &to, const QDateTime &, bool directory) {
                         if (directory && from.isLocalFile() && to.isLocalFile()) {
                             FolderGates::instance()->relocate(from.toLocalFile(), to.toLocalFile());
                         }
                     });
}

QString fileIdentity(const QString &path)
{
    struct stat info{};
    if (::lstat(QFile::encodeName(path).constData(), &info) != 0) {
        return {};
    }
    return QString::number(info.st_dev) + u':' + QString::number(info.st_ino);
}

/// Moves password gates along with folders that a rename dialog renames, matched by device and inode.
void trackGateRenames(KIO::RenameFileDialog *dialog, const KFileItemList &items)
{
    const QStringList gates = FolderGates::instance()->folders();
    QHash<QString, QString> sources;
    for (const KFileItem &item : items) {
        const QString path = FolderGates::canonicalPath(FolderGates::localPath(item.url()));
        const bool hasGate = !path.isEmpty() && std::any_of(gates.cbegin(), gates.cend(), [&path](const QString &gate) {
            return gate == path || gate.startsWith(path + u'/');
        });
        if (hasGate) {
            sources.insert(fileIdentity(path), path);
        }
    }
    sources.remove(QString());
    if (sources.isEmpty()) {
        return;
    }
    QObject::connect(dialog, &KIO::RenameFileDialog::renamingFinished, FolderGates::instance(), [sources](const QList<QUrl> &urls) {
        for (const QUrl &url : urls) {
            const QString path = FolderGates::localPath(url);
            const QString from = path.isEmpty() ? QString() : sources.value(fileIdentity(path));
            if (!from.isEmpty()) {
                FolderGates::instance()->relocate(from, path);
            }
        }
    });
}
}

QString FileOperations::openWithMpv(const QList<QUrl> &urls)
{
    QStringList arguments{QStringLiteral("--")};
    for (const QUrl &url : urls) {
        if (!url.isLocalFile()) {
            return i18nc("@info", "Opening media in mpv requires local files.");
        }
        arguments.append(url.toLocalFile());
    }
    if (urls.isEmpty()) {
        return i18nc("@info", "Select a media file to open in mpv.");
    }
    const QString executable = QStandardPaths::findExecutable(QStringLiteral("mpv"));
    if (executable.isEmpty()) {
        return i18nc("@info", "The mpv application is not installed or is not in PATH.");
    }
    if (!QProcess::startDetached(executable, arguments)) {
        return i18nc("@info", "Could not start the mpv application.");
    }
    return {};
}

OperationHistory *FileOperations::operationHistory()
{
    static auto *history = new OperationHistory(qApp);
    return history;
}

TransferQueue *FileOperations::transferQueue()
{
    static auto *queue = [] {
        auto *created = new TransferQueue(qApp);
        // Settings saved while transfers run apply to them at once (#501).
        QObject::connect(Settings::self(), &Settings::configChanged, created, [created] {
            created->setConcurrency(Settings::transferQueueEnabled() ? Settings::transferQueueConcurrency() : 0);
        });
        return created;
    }();
    queue->setConcurrency(Settings::transferQueueEnabled() ? Settings::transferQueueConcurrency() : 0);
    return queue;
}

namespace
{
/**
 * Queues a copy or move and lists it in the operations panel. A first run
 * follows the conflict policy. A retry of @p transferred items writes into
 * the folders the first run created, skips the files it already transferred
 * and asks about any other conflict.
 */
KJob *enqueueTransfer(OperationRecord::Kind kind,
                      const QList<QUrl> &sources,
                      const QUrl &destination,
                      QWidget *window,
                      bool retry = false,
                      const QList<QUrl> &transferred = {})
{
    if (sources.isEmpty() || !destination.isValid() || refusedByGates(sources, destination, window)) {
        return nullptr;
    }
    const bool moving = kind == OperationRecord::Kind::Move;
    const QPointer<QWidget> safeWindow(window);
    const int conflict = retry ? int(Settings::EnumTransferConflictPolicy::Ask) : Settings::transferConflictPolicy();
    auto *transfer = FileOperations::transferQueue()->enqueue(
        OperationHistory::describe(kind, sources, destination),
        [sources, destination, safeWindow, conflict, moving, retry, transferred]() -> KJob * {
            // KIO would take a missing destination folder as the new name of a single item (#500).
            if (destination.isLocalFile() && !QFileInfo(destination.toLocalFile()).isDir()) {
                return QueuedTransfer::failedJob(
                    i18nc("@info %1 is a folder", "The destination folder %1 no longer exists.", destination.toDisplayString(QUrl::PreferLocalFile)));
            }
            const KIO::JobFlags flags = conflict == Settings::EnumTransferConflictPolicy::Overwrite ? KIO::Overwrite : KIO::DefaultFlags;
            KIO::CopyJob *job = moving ? KIO::move(sources, destination, flags) : KIO::copy(sources, destination, flags);
            job->setAutoSkip(conflict == Settings::EnumTransferConflictPolicy::Skip);
            job->setAutoRename(conflict == Settings::EnumTransferConflictPolicy::Rename);
            attachWindow(job, safeWindow);
            if (retry) {
                job->setWriteIntoExistingDirectories(true);
                RetryConflicts::install(job, transferred);
            }
            KIO::FileUndoManager::self()->recordCopyJob(job);
            if (moving) {
                LibraryMoveTracker::instance()->trackCopyJob(job);
                trackGateMoves(job);
            }
            return job;
        });
    FileOperations::operationHistory()->trackTransfer(transfer, kind, sources, destination);
    return transfer;
}
}

KJob *FileOperations::copy(const QList<QUrl> &sources, const QUrl &destination, QWidget *window)
{
    return enqueueTransfer(OperationRecord::Kind::Copy, sources, destination, window);
}

KJob *FileOperations::move(const QList<QUrl> &sources, const QUrl &destination, QWidget *window)
{
    return enqueueTransfer(OperationRecord::Kind::Move, sources, destination, window);
}

KJob *FileOperations::retry(const OperationRecord::Retry &retry, QWidget *window)
{
    switch (retry.kind) {
    case OperationRecord::Kind::Copy:
    case OperationRecord::Kind::Move:
        return enqueueTransfer(retry.kind, retry.sources, retry.destination, window, true, retry.transferred);
    case OperationRecord::Kind::Trash:
        return trash(retry.sources, window);
    case OperationRecord::Kind::Delete:
        return deletePermanently(retry.sources, window);
    case OperationRecord::Kind::Link:
        break;
    }
    return nullptr;
}

KJob *FileOperations::trash(const QList<QUrl> &urls, QWidget *window)
{
    if (urls.isEmpty() || refusedByGates(urls, QUrl(), window)) {
        return nullptr;
    }
    auto *job = new KIO::DeleteOrTrashJob(urls, KIO::AskUserActionInterface::Trash, KIO::AskUserActionInterface::DefaultConfirmation, window);
    // Only an operation the user confirmed is listed.
    QObject::connect(job, &KIO::DeleteOrTrashJob::started, operationHistory(), [job, urls] {
        operationHistory()->trackJob(job, OperationRecord::Kind::Trash, urls);
    });
    job->start();
    return job;
}

KJob *FileOperations::deletePermanently(const QList<QUrl> &urls, QWidget *window)
{
    if (urls.isEmpty() || refusedByGates(urls, QUrl(), window)) {
        return nullptr;
    }
    auto *job = new KIO::DeleteOrTrashJob(urls, KIO::AskUserActionInterface::Delete, KIO::AskUserActionInterface::DefaultConfirmation, window);
    // Only an operation the user confirmed is listed.
    QObject::connect(job, &KIO::DeleteOrTrashJob::started, operationHistory(), [job, urls] {
        operationHistory()->trackJob(job, OperationRecord::Kind::Delete, urls);
    });
    job->start();
    return job;
}

void FileOperations::rename(const KFileItemList &items, QWidget *window)
{
    if (items.isEmpty()) {
        return;
    }
    auto *dialog = new KIO::RenameFileDialog(items, window);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    LibraryMoveTracker::instance()->trackRenameDialog(dialog, items);
    trackGateRenames(dialog, items);
    dialog->show();
}

KJob *FileOperations::createSymlink(const QUrl &target, const QUrl &folder, const QString &name, bool relative, QString &error, QWidget *window)
{
    KIO::SimpleJob *job = Symlinks::create(target, folder, name, relative ? Symlinks::TargetForm::Relative : Symlinks::TargetForm::Absolute, error);
    if (job) {
        attachWindow(job, window);
    }
    return job;
}

void FileOperations::copyToClipboard(const QList<QUrl> &urls, bool cut)
{
    if (urls.isEmpty()) {
        return;
    }
    auto *mimeData = new QMimeData;
    mimeData->setUrls(urls);
    KIO::setClipboardDataCut(mimeData, cut);
    QApplication::clipboard()->setMimeData(mimeData);
}

KJob *FileOperations::paste(const QUrl &destination, QWidget *window)
{
    const QMimeData *mimeData = QApplication::clipboard()->mimeData();
    if (!mimeData || !destination.isValid()) {
        return nullptr;
    }
    bool enabled = false;
    KIO::pasteActionText(mimeData, &enabled, KFileItem(destination));
    if (!enabled) {
        return nullptr;
    }
    if (refusedByGates(mimeData->urls(), destination, window)) {
        // The refusal is reported, so callers do not report it again.
        return nullptr;
    }
    KIO::PasteJob *job = KIO::paste(mimeData, destination);
    attachWindow(job, window);
    QObject::connect(job, &KIO::PasteJob::copyJobStarted, LibraryMoveTracker::instance(), &LibraryMoveTracker::trackCopyJob);
    QObject::connect(job, &KIO::PasteJob::copyJobStarted, FolderGates::instance(), &trackGateMoves);
    QObject::connect(job, &KIO::PasteJob::copyJobStarted, operationHistory(), &OperationHistory::trackCopyJob);
    return job;
}

bool FileOperations::clipboardDataIsCut()
{
    const QMimeData *mimeData = QApplication::clipboard()->mimeData();
    return mimeData && KIO::isClipboardDataCut(mimeData);
}

QList<QUrl> FileOperations::clipboardUrls()
{
    const QMimeData *mimeData = QApplication::clipboard()->mimeData();
    return mimeData ? mimeData->urls() : QList<QUrl>();
}

QString FileOperations::pasteActionText(const KFileItem &destination, bool *enabled)
{
    const QMimeData *mimeData = QApplication::clipboard()->mimeData();
    if (!mimeData) {
        if (enabled) {
            *enabled = false;
        }
        return QString();
    }
    return KIO::pasteActionText(mimeData, enabled, destination);
}

void FileOperations::open(const KFileItem &item, QWidget *window)
{
    if (item.isNull()) {
        return;
    }
    ActivityReporting::reportUsed(item.mostLocalUrl());
    const auto action = Settings::executableAction();
    const QString path = item.localPath();
    // AppImages open as AppImageLauncher opens them (M35).
    if (!item.isDir() && AppImageLauncher::handles(path, item.mimetype())) {
        auto *launcher = new AppImageLauncher(nullptr, AppPackages::Locations::system(), window ? static_cast<QObject *>(window) : qApp);
        launcher->open(path, window);
        return;
    }
    // Entries of the password store open in Passwords rather than as encrypted files (M37).
    if (!item.isDir() && !path.isEmpty()) {
        if (const QString entry = PasswordStore::entryForFile(PasswordStore::directory(), path); !entry.isEmpty()) {
            PasswordsWindow::shared()->showEntry(entry);
            return;
        }
    }
    const bool program = !path.isEmpty() && !item.isDir() && Executables::isProgram(item.mimetype(), QFileInfo(path).isExecutable());
    if (program && (action == Settings::EnumExecutableAction::RunInTerminal || action == Settings::EnumExecutableAction::RunInTerminalKeepOpen)) {
        auto *terminal = new KTerminalLauncherJob(Executables::terminalCommand(path, action == Settings::EnumExecutableAction::RunInTerminalKeepOpen));
        terminal->setWorkingDirectory(QFileInfo(path).absolutePath());
        terminal->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, window));
        terminal->start();
        return;
    }
    auto *job = new KIO::OpenUrlJob(item.targetUrl(), item.mimetype());
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, window));
    job->setRunExecutables(action == Settings::EnumExecutableAction::Run);
    job->setShowOpenOrExecuteDialog(action == Settings::EnumExecutableAction::Ask);
    job->start();
}

KIO::DropJob *FileOperations::drop(const QDropEvent *event, const QUrl &destination, QWidget *window)
{
    return drop(event, destination, window, event->source());
}

KIO::DropJob *FileOperations::drop(const QDropEvent *event, const QUrl &destination, QWidget *window, QObject *dragSource)
{
    if (refusedByGates(event->mimeData() ? event->mimeData()->urls() : QList<QUrl>(), destination, window)) {
        return nullptr;
    }
    const auto setting = Settings::dropAction();
    const bool modifierHeld = event->modifiers() & (Qt::ControlModifier | Qt::ShiftModifier | Qt::AltModifier);
    KIO::DropJob *job = nullptr;
    if (modifierHeld || setting == Settings::EnumDropAction::Ask) {
        job = KIO::drop(event, destination);
    } else {
        const bool copy = setting == Settings::EnumDropAction::Copy;
        QDropEvent decided(event->position(), event->possibleActions(), event->mimeData(), event->buttons(), copy ? Qt::ControlModifier : Qt::ShiftModifier);
        decided.setDropAction(copy ? Qt::CopyAction : Qt::MoveAction);
        job = KIO::drop(&decided, destination);
    }
    KJobWidgets::setWindow(job, window);
    QObject::connect(job, &KIO::DropJob::copyJobStarted, LibraryMoveTracker::instance(), &LibraryMoveTracker::trackCopyJob);
    QObject::connect(job, &KIO::DropJob::copyJobStarted, FolderGates::instance(), &trackGateMoves);
    QObject::connect(job, &KIO::DropJob::copyJobStarted, operationHistory(), &OperationHistory::trackCopyJob);
    addMoveIntoNewFolderAction(job, destination, window);
    for (QObject *object = dragSource; object; object = object->parent()) {
        if (auto *view = qobject_cast<FolderView *>(object)) {
            // Only a move removes the items from the view they were dragged from.
            QObject::connect(job, &KIO::DropJob::copyJobStarted, view, [view](KIO::CopyJob *copy) {
                if (copy->operationMode() == KIO::CopyJob::Move) {
                    view->followRemoval(copy->srcUrls(), copy);
                }
            });
            break;
        }
    }
    return job;
}

KJob *FileOperations::moveIntoNewFolder(const QList<QUrl> &sources, const QUrl &destination, const QString &name, QString &error, QWidget *window)
{
    error = NewFolderDrop::nameError(name);
    if (!error.isEmpty()) {
        return nullptr;
    }
    if (!NewFolderDrop::canMoveInto(sources, destination)) {
        error = i18nc("@info", "A folder cannot be moved into a new folder inside itself.");
        return nullptr;
    }
    const QUrl folder = NewFolderDrop::folderUrl(destination, name);
    if (folder.isLocalFile()) {
        const QFileInfo existing(folder.toLocalFile());
        if (existing.exists() || existing.isSymLink()) {
            error = i18nc("@info", "An item named “%1” already exists here. Choose another name.", folder.fileName());
            return nullptr;
        }
    }
    if (refusedByGates(sources, destination, window)) {
        return nullptr;
    }
    // KIO::mkdir fails if the folder appeared meanwhile, so the items are
    // never moved into an existing folder.
    KIO::MkdirJob *job = KIO::mkdir(folder);
    attachWindow(job, window);
    KIO::FileUndoManager::self()->recordJob(KIO::FileUndoManager::Mkdir, QList<QUrl>(), folder, job);
    const QPointer<QWidget> safeWindow(window);
    QObject::connect(job, &KJob::result, qApp, [sources, folder, safeWindow](KJob *made) {
        if (!made->error()) {
            move(sources, folder, safeWindow);
        }
    });
    return job;
}

void FileOperations::askMoveIntoNewFolder(const QList<QUrl> &sources, const QUrl &destination, QWidget *window)
{
    const QPointer<QWidget> safeWindow(window);
    QString name = i18nc("@item:intext default name of a new folder", "New Folder");
    if (destination.isLocalFile() && QFileInfo::exists(QDir(destination.toLocalFile()).filePath(name))) {
        name = KFileUtils::suggestName(destination, name);
    }
    QString error;
    for (;;) {
        const QString prompt = i18ncp("@label:textbox",
                                      "Move one item into a new folder in %2. Folder name:",
                                      "Move %1 items into a new folder in %2. Folder name:",
                                      sources.size(),
                                      destination.toDisplayString(QUrl::PreferLocalFile));
        bool accepted = false;
        name = QInputDialog::getText(safeWindow,
                                     i18nc("@title:window", "Move into New Folder"),
                                     error.isEmpty() ? prompt : error + QStringLiteral("\n\n") + prompt,
                                     QLineEdit::Normal,
                                     name,
                                     &accepted);
        if (!accepted || moveIntoNewFolder(sources, destination, name, error, safeWindow) || error.isEmpty()) {
            return;
        }
    }
}

void FileOperations::openTerminal(const QUrl &folder, QWidget *window)
{
    if (FolderGates::instance()->isLocked(folder)) {
        KMessageBox::error(window, i18nc("@info", "A terminal cannot be opened in a folder that is protected with a password until it is unlocked."));
        return;
    }
    auto *job = new KTerminalLauncherJob(QString());
    job->setWorkingDirectory(folder.isLocalFile() ? folder.toLocalFile() : QString());
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, window));
    job->start();
}

void FileOperations::showProperties(const KFileItemList &items, QWidget *window)
{
    if (items.isEmpty()) {
        return;
    }
    KPropertiesDialog::showDialog(items, window, false);
}
