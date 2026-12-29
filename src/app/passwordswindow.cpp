// SPDX-License-Identifier: GPL-3.0-or-later

#include "passwordswindow.h"

#include "confirmprompt.h"
#include "fileencryption.h"
#include "passclient.h"
#include "passwordentrydialog.h"
#include "secretclipboard.h"
#include "settings.h"
#include "symbolicicon.h"
#include "totp.h"

#include <KConfigGroup>
#include <KGuiItem>
#include <KLocalizedString>
#include <KMessageWidget>
#include <KPasswordLineEdit>
#include <KSharedConfig>

#include <QAction>
#include <QCheckBox>
#include <QCloseEvent>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QSplitter>
#include <QStackedWidget>
#include <QStandardItemModel>
#include <QStatusBar>
#include <QToolBar>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace
{
constexpr QLatin1StringView windowStateGroup = "PasswordsWindow"_L1;

QString parentFolder(const QString &name)
{
    const qsizetype slash = name.lastIndexOf(u'/');
    return slash < 0 ? QString() : name.left(slash);
}

QString leafName(const QString &name)
{
    return name.mid(name.lastIndexOf(u'/') + 1);
}

QToolButton *copyButton(QAction *action, QWidget *parent)
{
    auto *button = new QToolButton(parent);
    button->setDefaultAction(action);
    button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    button->setAutoRaise(true);
    return button;
}

/// The GnuPG keys a store folder is encrypted for, from its nearest .gpg-id file.
QStringList folderKeys(const QString &directory, const QString &folder)
{
    QString current = folder;
    while (true) {
        QFile file(QDir(directory).filePath(current.isEmpty() ? u".gpg-id"_s : current + u"/.gpg-id"_s));
        if (file.open(QIODevice::ReadOnly)) {
            QStringList keys;
            const QList<QByteArray> lines = file.readAll().split('\n');
            for (const QByteArray &line : lines) {
                const QString key = QString::fromUtf8(line).section(u'#', 0, 0).trimmed();
                if (!key.isEmpty()) {
                    keys.append(key);
                }
            }
            return keys;
        }
        if (current.isEmpty()) {
            return {};
        }
        current = parentFolder(current);
    }
}
}

PasswordsWindow::PasswordsWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_client(new PassClient(PasswordStore::directory(), this))
    , m_model(new QStandardItemModel(this))
    , m_proxy(new QSortFilterProxyModel(this))
    , m_view(new QTreeView(this))
    , m_filter(new QLineEdit(this))
    , m_message(new KMessageWidget(this))
    , m_details(new QStackedWidget(this))
    , m_placeholder(new QLabel(this))
    , m_title(new QLabel(this))
    , m_password(new KPasswordLineEdit(this))
    , m_otpRow(new QWidget(this))
    , m_otp(new QLabel(this))
    , m_otpRemaining(new QLabel(this))
    , m_fields(new QWidget(this))
    , m_fieldsLayout(new QFormLayout(m_fields))
    , m_notes(new QPlainTextEdit(this))
    , m_directory(m_client->directory())
{
    setObjectName(u"passwordsWindow"_s);
    setWindowTitle(i18nc("@title:window", "Passwords"));
    setWindowIcon(QIcon::fromTheme(u"dialog-password"_s));
    resize(860, 520);

    m_add = createAction(u"add_password"_s, u"list-add"_s, i18nc("@action", "Add…"), i18nc("@info:tooltip", "Add a password to the store"));
    m_add->setShortcut(QKeySequence::New);
    connect(m_add, &QAction::triggered, this, &PasswordsWindow::addEntry);
    m_edit = createAction(u"edit_password"_s, u"document-edit"_s, i18nc("@action", "Edit…"), i18nc("@info:tooltip", "Change the selected entry"));
    connect(m_edit, &QAction::triggered, this, &PasswordsWindow::editEntry);
    m_rename = createAction(u"rename_password"_s,
                            u"edit-rename"_s,
                            i18nc("@action", "Rename or Move…"),
                            i18nc("@info:tooltip", "Rename the selected entry or folder, or move it to another folder"));
    m_rename->setShortcut(Qt::Key_F2);
    connect(m_rename, &QAction::triggered, this, [this] {
        renameOrCopy(false);
    });
    m_duplicate = createAction(u"duplicate_password"_s,
                               u"edit-copy"_s,
                               i18nc("@action", "Duplicate…"),
                               i18nc("@info:tooltip", "Copy the selected entry or folder under another name"));
    connect(m_duplicate, &QAction::triggered, this, [this] {
        renameOrCopy(true);
    });
    m_remove = createAction(u"remove_password"_s, u"edit-delete"_s, i18nc("@action", "Remove"), i18nc("@info:tooltip", "Remove the selected entry or folder"));
    m_remove->setShortcut(QKeySequence::Delete);
    connect(m_remove, &QAction::triggered, this, &PasswordsWindow::removeSelected);
    m_copyPassword = createAction(u"copy_password"_s,
                                  u"password-copy"_s,
                                  i18nc("@action", "Copy Password"),
                                  i18nc("@info:tooltip", "Copy the password; it is cleared from the clipboard after a while"));
    m_copyPassword->setShortcut(QKeySequence::Copy);
    connect(m_copyPassword, &QAction::triggered, this, &PasswordsWindow::copyPassword);
    m_copyOtp = createAction(u"copy_one_time_password"_s,
                             u"chronometer"_s,
                             i18nc("@action", "Copy One-Time Password"),
                             i18nc("@info:tooltip", "Copy the current one-time password"));
    connect(m_copyOtp, &QAction::triggered, this, &PasswordsWindow::copyOneTimePassword);
    m_pull = createAction(u"pull_passwords"_s, u"vcs-pull"_s, i18nc("@action", "Pull"), i18nc("@info:tooltip", "Get changes from the store's Git remote"));
    connect(m_pull, &QAction::triggered, this, [this] {
        runGit({u"pull"_s}, i18nc("@info:status", "Pulling changes…"), i18nc("@info:status", "Pulled the store's changes."));
    });
    m_push = createAction(u"push_passwords"_s, u"vcs-push"_s, i18nc("@action", "Push"), i18nc("@info:tooltip", "Send this store's changes to its Git remote"));
    connect(m_push, &QAction::triggered, this, [this] {
        runGit({u"push"_s}, i18nc("@info:status", "Pushing changes…"), i18nc("@info:status", "Pushed the store's changes."));
    });
    m_initialize = createAction(u"initialize_passwords"_s,
                                u"document-encrypt"_s,
                                i18nc("@action", "Initialize…"),
                                i18nc("@info:tooltip", "Choose the GnuPG keys the store, or the selected folder, is encrypted for"));
    connect(m_initialize, &QAction::triggered, this, &PasswordsWindow::initializeStore);
    QAction *reloadAction = createAction(u"reload_passwords"_s, u"view-refresh"_s, i18nc("@action", "Reload"), i18nc("@info:tooltip", "List the store again"));
    reloadAction->setShortcut(QKeySequence::Refresh);
    connect(reloadAction, &QAction::triggered, this, &PasswordsWindow::reload);

    auto *toolbar = addToolBar(i18nc("@title:window toolbar", "Passwords"));
    toolbar->setObjectName(u"passwordsToolbar"_s);
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    toolbar->addActions({m_add, m_edit, m_remove});
    toolbar->addSeparator();
    toolbar->addActions({m_copyPassword, m_copyOtp});
    toolbar->addSeparator();
    toolbar->addActions({m_pull, m_push});

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    m_message->setObjectName(u"passwordsMessage"_s);
    m_message->setWordWrap(true);
    m_message->setCloseButtonVisible(false);
    m_message->setVisible(false);
    layout->addWidget(m_message);

    auto *splitter = new QSplitter(this);
    splitter->setObjectName(u"passwordsSplitter"_s);
    auto *listPane = new QWidget(splitter);
    auto *listLayout = new QVBoxLayout(listPane);
    listLayout->setContentsMargins(0, 0, 0, 0);
    m_filter->setObjectName(u"passwordsFilter"_s);
    m_filter->setPlaceholderText(i18nc("@info:placeholder", "Filter by name…"));
    m_filter->setClearButtonEnabled(true);
    listLayout->addWidget(m_filter);
    m_proxy->setSourceModel(m_model);
    m_proxy->setFilterRole(NameRole);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setRecursiveFilteringEnabled(true);
    m_view->setObjectName(u"passwordsView"_s);
    m_view->setAccessibleName(i18nc("@label", "Password entries"));
    m_view->setModel(m_proxy);
    m_view->setHeaderHidden(true);
    m_view->setUniformRowHeights(true);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setContextMenuPolicy(Qt::ActionsContextMenu);
    m_view->addActions({m_copyPassword, m_copyOtp, m_edit, m_rename, m_duplicate, m_remove});
    listLayout->addWidget(m_view);

    m_placeholder->setObjectName(u"passwordsPlaceholder"_s);
    m_placeholder->setAlignment(Qt::AlignCenter);
    m_placeholder->setWordWrap(true);
    m_placeholder->setTextFormat(Qt::PlainText);
    m_details->addWidget(m_placeholder);

    auto *detailsPage = new QWidget(m_details);
    auto *detailsLayout = new QVBoxLayout(detailsPage);
    m_title->setObjectName(u"passwordsTitle"_s);
    m_title->setTextFormat(Qt::PlainText);
    m_title->setTextInteractionFlags(Qt::TextSelectableByMouse);
    QFont titleFont = m_title->font();
    titleFont.setBold(true);
    titleFont.setPointSizeF(titleFont.pointSizeF() * 1.2);
    m_title->setFont(titleFont);
    detailsLayout->addWidget(m_title);
    auto *form = new QFormLayout;
    auto *passwordRow = new QHBoxLayout;
    m_password->setObjectName(u"passwordsPassword"_s);
    m_password->setReadOnly(true);
    m_password->setRevealPasswordMode(KPassword::RevealMode::Always);
    passwordRow->addWidget(m_password, 1);
    passwordRow->addWidget(copyButton(m_copyPassword, detailsPage));
    form->addRow(i18nc("@label", "Password:"), passwordRow);
    auto *otpLayout = new QHBoxLayout(m_otpRow);
    otpLayout->setContentsMargins(0, 0, 0, 0);
    m_otp->setObjectName(u"passwordsOneTimePassword"_s);
    m_otp->setTextInteractionFlags(Qt::TextSelectableByMouse);
    QFont otpFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    otpFont.setPointSizeF(otpFont.pointSizeF() * 1.3);
    m_otp->setFont(otpFont);
    m_otpRemaining->setObjectName(u"passwordsOneTimePasswordRemaining"_s);
    otpLayout->addWidget(m_otp);
    otpLayout->addWidget(m_otpRemaining, 1);
    otpLayout->addWidget(copyButton(m_copyOtp, m_otpRow));
    form->addRow(i18nc("@label", "One-time password:"), m_otpRow);
    detailsLayout->addLayout(form);
    m_form = form;
    m_fields->setObjectName(u"passwordsFields"_s);
    m_fieldsLayout->setContentsMargins(0, 0, 0, 0);
    detailsLayout->addWidget(m_fields);
    m_notes->setObjectName(u"passwordsNotes"_s);
    m_notes->setReadOnly(true);
    m_notes->setAccessibleName(i18nc("@label", "Notes"));
    m_notes->setPlaceholderText(i18nc("@info:placeholder", "No notes"));
    detailsLayout->addWidget(m_notes, 1);
    m_details->addWidget(detailsPage);
    splitter->addWidget(listPane);
    splitter->addWidget(m_details);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({300, 560});
    layout->addWidget(splitter, 1);
    setCentralWidget(central);

    m_otpTimer.setInterval(std::chrono::seconds(1));
    connect(&m_otpTimer, &QTimer::timeout, this, &PasswordsWindow::updateOneTimePassword);
    connect(m_filter, &QLineEdit::textChanged, this, [this](const QString &text) {
        m_proxy->setFilterFixedString(text.trimmed());
        if (!text.trimmed().isEmpty()) {
            m_view->expandAll();
        }
    });
    connect(m_view->selectionModel(), &QItemSelectionModel::currentChanged, this, &PasswordsWindow::currentChanged);
    connect(m_view, &QTreeView::activated, this, [this] {
        if (!currentIsFolder() && m_entry) {
            copyPassword();
        }
    });
    connect(m_client, &PassClient::storeChanged, this, &PasswordsWindow::reload);
    connect(SecretClipboard::instance(), &SecretClipboard::cleared, this, [this] {
        statusBar()->showMessage(i18nc("@info:status", "Cleared the copied secret from the clipboard."), 4000);
    });
    // Preferences › Tools › Passwords can choose another store.
    connect(Settings::self(), &Settings::configChanged, this, [this] {
        if (PasswordStore::directory() != m_directory) {
            m_directory = PasswordStore::directory();
            m_client->setDirectory(m_directory);
            clearDetails();
            reload();
        }
    });

    const KConfigGroup state = KSharedConfig::openStateConfig()->group(windowStateGroup);
    if (const QByteArray geometry = QByteArray::fromBase64(state.readEntry("Geometry", QByteArray())); !geometry.isEmpty()) {
        restoreGeometry(geometry);
    }
    if (const QByteArray sizes = QByteArray::fromBase64(state.readEntry("Splitter", QByteArray())); !sizes.isEmpty()) {
        splitter->restoreState(sizes);
    }
    reload();
    clearDetails();
}

PasswordsWindow::~PasswordsWindow() = default;

PasswordsWindow *PasswordsWindow::shared()
{
    static QPointer<PasswordsWindow> window;
    if (!window) {
        window = new PasswordsWindow;
        window->setAttribute(Qt::WA_DeleteOnClose, false);
    }
    return window;
}

PassClient *PasswordsWindow::client() const
{
    return m_client;
}

QString PasswordsWindow::storeDirectory() const
{
    return m_directory;
}

void PasswordsWindow::present()
{
    setWindowState(windowState() & ~Qt::WindowMinimized);
    show();
    raise();
    activateWindow();
}

void PasswordsWindow::showEntry(const QString &name)
{
    present();
    if (!itemFor(name)) {
        reload();
    }
    m_filter->clear();
    selectName(name);
}

void PasswordsWindow::showFolder(const QString &name)
{
    showEntry(name);
    if (const QModelIndex index = m_view->currentIndex(); index.isValid()) {
        m_view->expand(index);
    }
}

QAction *PasswordsWindow::createAction(const QString &name, const QString &icon, const QString &text, const QString &toolTip)
{
    auto *action = new QAction(SymbolicIcon::fromTheme(icon), text, this);
    action->setObjectName(name);
    action->setToolTip(toolTip);
    action->setShortcutContext(Qt::WindowShortcut);
    QWidget::addAction(action);
    return action;
}

void PasswordsWindow::reload()
{
    const QString selected = currentName();
    QStringList expanded;
    const std::function<void(const QModelIndex &)> visit = [&](const QModelIndex &parent) {
        for (int row = 0; row < m_proxy->rowCount(parent); ++row) {
            const QModelIndex index = m_proxy->index(row, 0, parent);
            if (m_view->isExpanded(index)) {
                expanded.append(index.data(NameRole).toString());
            }
            visit(index);
        }
    };
    visit(QModelIndex());
    {
        const QSignalBlocker blocker(m_view->selectionModel());
        m_model->clear();
        QHash<QString, QStandardItem *> folders;
        const auto parentItem = [this, &folders](const QString &name) {
            const QString folder = parentFolder(name);
            return folder.isEmpty() ? m_model->invisibleRootItem() : folders.value(folder, m_model->invisibleRootItem());
        };
        const QStringList folderNames = PasswordStore::folders(m_directory);
        for (const QString &folder : folderNames) {
            auto *item = new QStandardItem(SymbolicIcon::fromTheme(u"folder"_s), leafName(folder));
            item->setData(folder, NameRole);
            item->setData(true, IsFolderRole);
            parentItem(folder)->appendRow(item);
            folders.insert(folder, item);
        }
        const QStringList entries = PasswordStore::entries(m_directory);
        for (const QString &entry : entries) {
            auto *item = new QStandardItem(SymbolicIcon::fromTheme(u"dialog-password"_s), leafName(entry));
            item->setData(entry, NameRole);
            item->setData(false, IsFolderRole);
            item->setToolTip(entry);
            parentItem(entry)->appendRow(item);
        }
    }
    for (const QString &name : std::as_const(expanded)) {
        if (QStandardItem *item = itemFor(name)) {
            m_view->expand(m_proxy->mapFromSource(item->index()));
        }
    }
    if (!m_filter->text().trimmed().isEmpty()) {
        m_view->expandAll();
    }
    updateStoreMessage();
    if (!selected.isEmpty() && itemFor(selected)) {
        const bool keepShown = selected == m_shownName && m_entry;
        const QSignalBlocker blocker(m_view->selectionModel());
        selectName(selected);
        if (!keepShown) {
            currentChanged();
        }
    } else {
        currentChanged();
    }
    updateActions();
}

QStandardItem *PasswordsWindow::itemFor(const QString &name) const
{
    const QModelIndexList found = m_model->match(m_model->index(0, 0), NameRole, name, 1, Qt::MatchExactly | Qt::MatchRecursive);
    return found.isEmpty() ? nullptr : m_model->itemFromIndex(found.first());
}

void PasswordsWindow::selectName(const QString &name)
{
    QStandardItem *item = itemFor(name);
    if (!item) {
        return;
    }
    const QModelIndex index = m_proxy->mapFromSource(item->index());
    for (QModelIndex parent = index.parent(); parent.isValid(); parent = parent.parent()) {
        m_view->expand(parent);
    }
    m_view->setCurrentIndex(index);
    m_view->scrollTo(index);
}

QString PasswordsWindow::currentName() const
{
    return m_view->currentIndex().data(NameRole).toString();
}

bool PasswordsWindow::currentIsFolder() const
{
    return m_view->currentIndex().data(IsFolderRole).toBool();
}

std::optional<PasswordStore::Entry> PasswordsWindow::shownEntry() const
{
    return m_entry;
}

void PasswordsWindow::updateStoreMessage()
{
    m_message->clearActions();
    if (!m_client->isAvailable()) {
        m_message->setMessageType(KMessageWidget::Error);
        m_message->setText(i18nc("@info", "pass isn't installed. Install the pass package to manage the password store."));
        m_message->animatedShow();
    } else if (!PasswordStore::isInitialized(m_directory)) {
        m_message->setMessageType(KMessageWidget::Information);
        m_message->setText(xi18nc("@info",
                                  "There's no password store in <filename>%1</filename> yet. Initialize it for your GnuPG key to add passwords, "
                                  "or choose another store folder in Preferences › Tools › Passwords.",
                                  m_directory));
        m_message->addAction(m_initialize);
        m_message->animatedShow();
    } else {
        m_message->animatedHide();
    }
}

void PasswordsWindow::updateActions()
{
    const bool ready = m_client->isAvailable() && PasswordStore::isInitialized(m_directory);
    const QString name = currentName();
    const bool entry = !name.isEmpty() && !currentIsFolder();
    const bool shown = entry && m_entry && m_shownName == name;
    m_add->setEnabled(ready);
    m_edit->setEnabled(ready && shown);
    m_rename->setEnabled(ready && !name.isEmpty());
    m_duplicate->setEnabled(ready && !name.isEmpty());
    m_remove->setEnabled(ready && !name.isEmpty());
    m_copyPassword->setEnabled(shown);
    m_copyOtp->setEnabled(shown && Totp::parseUri(m_entry->otpUri).has_value());
    const bool git = ready && m_client->hasGit();
    m_pull->setVisible(git);
    m_push->setVisible(git);
    m_initialize->setEnabled(m_client->isAvailable());
}

void PasswordsWindow::currentChanged()
{
    const QString name = currentName();
    if (name == m_shownName && m_entry) {
        return;
    }
    clearDetails();
    if (name.isEmpty()) {
        m_placeholder->setText(PasswordStore::entries(m_directory).isEmpty() ? i18nc("@info", "The store has no passwords yet.")
                                                                             : i18nc("@info", "Select an entry to show its password."));
    } else if (currentIsFolder()) {
        m_placeholder->setText(i18nc("@info %1 is a folder", "“%1” is a folder. Select an entry in it to show its password.", name));
    } else {
        decrypt(name);
    }
    updateActions();
}

void PasswordsWindow::decrypt(const QString &name)
{
    m_decrypting = name;
    m_placeholder->setText(i18nc("@info %1 is an entry", "Decrypting “%1”…", name));
    m_client->show(name, [this, name](const PassClient::Result &result) {
        if (m_decrypting != name) {
            return;
        }
        m_decrypting.clear();
        if (!result.ok()) {
            m_placeholder->setText(i18nc("@info %1 is an entry, %2 an error", "“%1” couldn't be decrypted: %2", name, result.error));
            updateActions();
            Q_EMIT entryShown(name, false);
            return;
        }
        m_entry = PasswordStore::parse(QString::fromUtf8(result.output));
        m_shownName = name;
        showDetails();
        updateActions();
        Q_EMIT entryShown(name, true);
    });
}

void PasswordsWindow::showDetails()
{
    if (!m_entry) {
        return;
    }
    m_title->setText(m_shownName);
    m_password->setPassword(m_entry->password);
    m_password->setEchoMode(Settings::passwordsRevealed() ? QLineEdit::Normal : QLineEdit::Password);
    while (m_fieldsLayout->rowCount() > 0) {
        m_fieldsLayout->removeRow(0);
    }
    for (const PasswordStore::Field &field : std::as_const(m_entry->fields)) {
        auto *row = new QWidget(m_fields);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        auto *value = new QLineEdit(field.value, row);
        value->setReadOnly(true);
        value->setAccessibleName(field.name);
        rowLayout->addWidget(value, 1);
        auto *copy = new QToolButton(row);
        copy->setIcon(SymbolicIcon::fromTheme(u"edit-copy"_s));
        copy->setAutoRaise(true);
        copy->setToolTip(i18nc("@info:tooltip %1 is a field name", "Copy %1", field.name));
        copy->setAccessibleName(copy->toolTip());
        const QString fieldName = field.name;
        connect(copy, &QToolButton::clicked, this, [this, fieldName] {
            copyField(fieldName);
        });
        rowLayout->addWidget(copy);
        m_fieldsLayout->addRow(i18nc("@label %1 is a field name", "%1:", field.name), row);
    }
    m_fields->setVisible(!m_entry->fields.isEmpty());
    m_notes->setPlainText(m_entry->notes);
    const bool otp = Totp::parseUri(m_entry->otpUri).has_value();
    m_form->setRowVisible(m_otpRow, otp);
    if (otp) {
        updateOneTimePassword();
        m_otpTimer.start();
    }
    m_details->setCurrentIndex(1);
}

void PasswordsWindow::clearDetails()
{
    m_entry.reset();
    m_shownName.clear();
    m_decrypting.clear();
    m_otpTimer.stop();
    m_title->clear();
    m_password->setPassword(QString());
    m_otp->clear();
    m_otpRemaining->clear();
    m_notes->clear();
    while (m_fieldsLayout->rowCount() > 0) {
        m_fieldsLayout->removeRow(0);
    }
    m_details->setCurrentIndex(0);
}

void PasswordsWindow::updateOneTimePassword()
{
    const std::optional<Totp::Parameters> parameters = m_entry ? Totp::parseUri(m_entry->otpUri) : std::nullopt;
    if (!parameters) {
        m_otpTimer.stop();
        return;
    }
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    m_otp->setText(Totp::code(*parameters, now));
    const int remaining = Totp::secondsRemaining(*parameters, now);
    m_otpRemaining->setText(i18ncp("@info", "Changes in %1 second", "Changes in %1 seconds", remaining));
}

void PasswordsWindow::copyPassword()
{
    if (!m_entry) {
        return;
    }
    const int seconds = Settings::passwordClipboardSeconds();
    SecretClipboard::instance()->copy(m_entry->password, seconds);
    statusBar()->showMessage(i18ncp("@info:status",
                                    "Copied the password of “%2”. It is cleared from the clipboard in %1 second.",
                                    "Copied the password of “%2”. It is cleared from the clipboard in %1 seconds.",
                                    seconds,
                                    m_shownName),
                             seconds * 1000);
}

void PasswordsWindow::copyField(const QString &name)
{
    if (!m_entry) {
        return;
    }
    for (const PasswordStore::Field &field : std::as_const(m_entry->fields)) {
        if (field.name == name) {
            const int seconds = Settings::passwordClipboardSeconds();
            SecretClipboard::instance()->copy(field.value, seconds);
            statusBar()->showMessage(i18ncp("@info:status",
                                            "Copied %2. It is cleared from the clipboard in %1 second.",
                                            "Copied %2. It is cleared from the clipboard in %1 seconds.",
                                            seconds,
                                            name),
                                     seconds * 1000);
            return;
        }
    }
}

void PasswordsWindow::copyOneTimePassword()
{
    const std::optional<Totp::Parameters> parameters = m_entry ? Totp::parseUri(m_entry->otpUri) : std::nullopt;
    if (!parameters) {
        return;
    }
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    const int seconds = std::min(Settings::passwordClipboardSeconds(), Totp::secondsRemaining(*parameters, now) + parameters->period);
    SecretClipboard::instance()->copy(Totp::code(*parameters, now), seconds);
    statusBar()->showMessage(i18nc("@info:status", "Copied the one-time password."), seconds * 1000);
}

void PasswordsWindow::reportCommand(bool ok, const QString &message)
{
    if (ok) {
        statusBar()->showMessage(message, 8000);
    } else {
        statusBar()->clearMessage();
        m_message->clearActions();
        m_message->setMessageType(KMessageWidget::Error);
        m_message->setText(message);
        m_message->setCloseButtonVisible(true);
        m_message->animatedShow();
    }
    Q_EMIT commandFinished(ok, message);
}

void PasswordsWindow::saveEntry(const QString &name, const QString &text, bool overwrite)
{
    m_client->insert(name, text, overwrite, [this, name](const PassClient::Result &result) {
        if (result.ok()) {
            clearDetails();
            selectName(name);
            currentChanged();
        }
        reportCommand(result.ok(),
                      result.ok() ? i18nc("@info:status %1 is an entry", "Saved “%1”.", name)
                                  : i18nc("@info %1 is an entry, %2 an error", "“%1” couldn't be saved: %2", name, result.error));
    });
}

void PasswordsWindow::moveEntry(const QString &from, const QString &to, bool keep, bool overwrite)
{
    const auto done = [this, from, to, keep](const PassClient::Result &result) {
        if (result.ok()) {
            selectName(to);
        }
        QString message;
        if (result.ok()) {
            message = keep ? i18nc("@info:status", "Copied “%1” to “%2”.", from, to) : i18nc("@info:status", "Renamed “%1” to “%2”.", from, to);
        } else {
            message = keep ? i18nc("@info %1 and %2 are entries, %3 an error", "“%1” couldn't be copied to “%2”: %3", from, to, result.error)
                           : i18nc("@info %1 and %2 are entries, %3 an error", "“%1” couldn't be renamed to “%2”: %3", from, to, result.error);
        }
        reportCommand(result.ok(), message);
    };
    if (keep) {
        m_client->copy(from, to, overwrite, done);
    } else {
        m_client->move(from, to, overwrite, done);
    }
}

void PasswordsWindow::removeEntry(const QString &name, bool folder)
{
    m_client->remove(name, folder, [this, name](const PassClient::Result &result) {
        reportCommand(result.ok(),
                      result.ok() ? i18nc("@info:status %1 is an entry", "Removed “%1”.", name)
                                  : i18nc("@info %1 is an entry, %2 an error", "“%1” couldn't be removed: %2", name, result.error));
    });
}

void PasswordsWindow::addEntry()
{
    const QString name = currentName();
    const QString folder = currentIsFolder() ? name : parentFolder(name);
    auto *dialog = new PasswordEntryDialog(folder.isEmpty() ? QString() : folder + u'/', {}, PasswordStore::entries(m_directory), false, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &QDialog::accepted, this, [this, dialog] {
        saveEntry(dialog->name(), dialog->text(), false);
    });
    dialog->open();
}

void PasswordsWindow::editEntry()
{
    if (!m_entry || m_shownName.isEmpty()) {
        return;
    }
    auto *dialog = new PasswordEntryDialog(m_shownName, *m_entry, PasswordStore::entries(m_directory), true, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &QDialog::accepted, this, [this, dialog] {
        saveEntry(dialog->name(), dialog->text(), true);
    });
    dialog->open();
}

void PasswordsWindow::renameOrCopy(bool keep)
{
    const QString from = currentName();
    if (from.isEmpty()) {
        return;
    }
    const bool folder = currentIsFolder();
    bool ok = false;
    const QString to =
        PasswordStore::normalizedName(QInputDialog::getText(this,
                                                            keep ? i18nc("@title:window", "Duplicate") : i18nc("@title:window", "Rename or Move"),
                                                            i18nc("@label:textbox", "New name, with folders separated by slashes:"),
                                                            QLineEdit::Normal,
                                                            from,
                                                            &ok));
    if (!ok || to.isEmpty() || to == from) {
        return;
    }
    if (!PasswordStore::isValidName(to)) {
        reportCommand(false, i18nc("@info", "Names can't be empty between slashes, start with a dot or a dash, or contain control characters."));
        return;
    }
    if (folder && (to.startsWith(from + u'/'))) {
        reportCommand(false, i18nc("@info", "A folder can't be moved into itself."));
        return;
    }
    const bool exists = folder ? PasswordStore::folders(m_directory).contains(to) : PasswordStore::entries(m_directory).contains(to);
    if (exists && folder) {
        // pass would move the folder into the existing one rather than replace it.
        reportCommand(false, i18nc("@info %1 is a folder", "A folder named “%1” already exists. Choose another name.", to));
        return;
    }
    if (exists
        && !ConfirmPrompt::ask(this,
                               QMessageBox::Warning,
                               i18nc("@title:window", "Replace"),
                               i18nc("@info", "“%1” already exists. Replace it with “%2”?", to, from),
                               KGuiItem(i18nc("@action:button", "Replace"), u"document-replace"_s))) {
        return;
    }
    moveEntry(from, to, keep, exists);
}

void PasswordsWindow::removeSelected()
{
    const QString name = currentName();
    if (name.isEmpty()) {
        return;
    }
    const bool folder = currentIsFolder();
    QString text;
    if (folder) {
        const QStringList all = PasswordStore::entries(m_directory);
        const qsizetype count = std::count_if(all.cbegin(), all.cend(), [&name](const QString &entry) {
            return entry.startsWith(name + u'/');
        });
        text = i18ncp("@info",
                      "Remove the folder “%2” and the %1 entry in it? Its passwords are lost unless the store is kept in Git.",
                      "Remove the folder “%2” and the %1 entries in it? Their passwords are lost unless the store is kept in Git.",
                      int(count),
                      name);
    } else {
        text = i18nc("@info", "Remove “%1”? Its password is lost unless the store is kept in Git.", name);
    }
    if (ConfirmPrompt::ask(this,
                           QMessageBox::Warning,
                           i18nc("@title:window", "Remove Password"),
                           text,
                           KGuiItem(i18nc("@action:button", "Remove"), u"edit-delete"_s))) {
        clearDetails();
        removeEntry(name, folder);
    }
}

void PasswordsWindow::initializeStore()
{
    const QString folder = currentIsFolder() ? currentName() : QString();
    statusBar()->showMessage(i18nc("@info:status", "Reading GnuPG keys…"));
    m_client->encryptionKeys([this, folder](const QList<FileEncryption::Key> &keys, const QString &error) {
        statusBar()->clearMessage();
        if (keys.isEmpty()) {
            reportCommand(false,
                          error.isEmpty() ? i18nc("@info", "There's no GnuPG key that can encrypt. Create one in Kleopatra or with gpg --full-generate-key.")
                                          : error);
            return;
        }
        auto *dialog = new QDialog(this);
        dialog->setObjectName(u"passwordsInitializeDialog"_s);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle(i18nc("@title:window", "Initialize Password Store"));
        auto *layout = new QVBoxLayout(dialog);
        auto *label = new QLabel(i18nc("@label", "Encrypt the passwords for these keys:"), dialog);
        layout->addWidget(label);
        auto *list = new QListWidget(dialog);
        list->setObjectName(u"passwordsInitializeKeys"_s);
        const QStringList current = folderKeys(m_directory, folder);
        for (const FileEncryption::Key &key : keys) {
            auto *item = new QListWidgetItem(FileEncryption::keyText(key), list);
            item->setData(Qt::UserRole, key.fingerprint);
            const bool chosen = std::any_of(current.cbegin(), current.cend(), [&key](const QString &id) {
                return key.fingerprint.endsWith(id, Qt::CaseInsensitive) || key.userIds.contains(id);
            });
            item->setCheckState(chosen ? Qt::Checked : Qt::Unchecked);
        }
        label->setBuddy(list);
        layout->addWidget(list);
        auto *onlyFolder = new QCheckBox(i18nc("@option:check %1 is a folder", "Only for the folder “%1”", folder), dialog);
        onlyFolder->setObjectName(u"passwordsInitializeFolder"_s);
        onlyFolder->setVisible(!folder.isEmpty());
        onlyFolder->setChecked(!folder.isEmpty());
        layout->addWidget(onlyFolder);
        auto *note = new QLabel(i18nc("@info", "Existing passwords are encrypted again for the chosen keys."), dialog);
        note->setWordWrap(true);
        layout->addWidget(note);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, dialog);
        buttons->button(QDialogButtonBox::Ok)->setText(i18nc("@action:button", "Initialize"));
        layout->addWidget(buttons);
        const auto validate = [list, buttons] {
            bool any = false;
            for (int row = 0; row < list->count(); ++row) {
                any = any || list->item(row)->checkState() == Qt::Checked;
            }
            buttons->button(QDialogButtonBox::Ok)->setEnabled(any);
        };
        connect(list, &QListWidget::itemChanged, dialog, validate);
        validate();
        connect(buttons, &QDialogButtonBox::accepted, dialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
        connect(dialog, &QDialog::accepted, this, [this, list, onlyFolder, folder] {
            QStringList chosen;
            for (int row = 0; row < list->count(); ++row) {
                if (list->item(row)->checkState() == Qt::Checked) {
                    chosen.append(list->item(row)->data(Qt::UserRole).toString());
                }
            }
            const QString target = onlyFolder->isChecked() ? folder : QString();
            statusBar()->showMessage(i18nc("@info:status", "Initializing the password store…"));
            m_client->init(chosen, target, [this](const PassClient::Result &result) {
                reportCommand(result.ok(),
                              result.ok() ? i18nc("@info:status", "Initialized the password store.")
                                          : i18nc("@info %1 is an error", "The password store couldn't be initialized: %1", result.error));
            });
        });
        dialog->open();
    });
}

void PasswordsWindow::runGit(const QStringList &arguments, const QString &doing, const QString &done)
{
    statusBar()->showMessage(doing);
    m_pull->setEnabled(false);
    m_push->setEnabled(false);
    m_client->git(arguments, [this, done](const PassClient::Result &result) {
        m_pull->setEnabled(true);
        m_push->setEnabled(true);
        reportCommand(result.ok(), result.ok() ? done : i18nc("@info %1 is an error", "Git reported a problem: %1", result.error));
    });
}

void PasswordsWindow::closeEvent(QCloseEvent *event)
{
    // Decrypted passwords stay in memory only while they are shown.
    {
        const QSignalBlocker blocker(m_view->selectionModel());
        m_view->setCurrentIndex(QModelIndex());
    }
    clearDetails();
    KConfigGroup state = KSharedConfig::openStateConfig()->group(windowStateGroup);
    state.writeEntry("Geometry", saveGeometry().toBase64());
    if (auto *splitter = findChild<QSplitter *>(u"passwordsSplitter"_s)) {
        state.writeEntry("Splitter", splitter->saveState().toBase64());
    }
    state.syncNow();
    event->accept();
}
