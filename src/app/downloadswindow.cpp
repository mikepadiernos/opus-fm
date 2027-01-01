// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadswindow.h"

#include "adddownloaddialog.h"
#include "confirmprompt.h"
#include "downloaddetailspanel.h"
#include "downloadsettings.h"
#include "downloadsmodel.h"
#include "fileoperations.h"
#include "settings.h"
#include "symbolicicon.h"

#include <KConfigGroup>
#include <KFileItem>
#include <KGuiItem>
#include <KIO/Global>
#include <KIO/JobUiDelegateFactory>
#include <KIO/OpenFileManagerWindowJob>
#include <KIO/OpenUrlJob>
#include <KLocalizedString>
#include <KSharedConfig>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPainter>
#include <QSignalBlocker>
#include <QSortFilterProxyModel>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QStyledItemDelegate>
#include <QToolBar>
#include <QTreeView>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;
using State = DownloadManager::State;

namespace
{
constexpr QLatin1StringView windowStateGroup = "DownloadsWindow"_L1;

/// Draws the progress column as a progress bar.
class ProgressDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const int percent = index.data(DownloadsModel::PercentRole).toInt();
        if (percent < 0) {
            QStyledItemDelegate::paint(painter, option, index);
            return;
        }
        QStyleOptionViewItem background = option;
        initStyleOption(&background, index);
        background.text.clear();
        const QWidget *widget = option.widget;
        QStyle *style = widget ? widget->style() : QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem, &background, painter, widget);
        QStyleOptionProgressBar bar;
        bar.rect = option.rect.adjusted(2, 3, -2, -3);
        bar.minimum = 0;
        bar.maximum = 100;
        bar.progress = percent;
        bar.text = index.data(Qt::DisplayRole).toString();
        bar.textVisible = true;
        bar.state = option.state | QStyle::State_Horizontal;
        bar.direction = option.direction;
        bar.palette = option.palette;
        bar.fontMetrics = option.fontMetrics;
        style->drawControl(QStyle::CE_ProgressBar, &bar, painter, widget);
    }
};

/// Filters the list by category and by text in the name or address.
class DownloadsFilter : public QSortFilterProxyModel
{
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;

    void setCategory(const QString &category)
    {
        beginFilterChange();
        m_category = category;
        endFilterChange(QSortFilterProxyModel::Direction::Rows);
    }

    void setText(const QString &text)
    {
        beginFilterChange();
        m_text = text.trimmed();
        endFilterChange(QSortFilterProxyModel::Direction::Rows);
    }

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override
    {
        const QAbstractItemModel *model = sourceModel();
        if (!m_category.isEmpty() && model->index(sourceRow, 0, sourceParent).data(DownloadsModel::CategoryRole).toString() != m_category) {
            return false;
        }
        if (m_text.isEmpty()) {
            return true;
        }
        return model->index(sourceRow, DownloadsModel::NameColumn, sourceParent).data().toString().contains(m_text, Qt::CaseInsensitive)
            || model->index(sourceRow, DownloadsModel::AddressColumn, sourceParent).data().toString().contains(m_text, Qt::CaseInsensitive);
    }

private:
    QString m_category;
    QString m_text;
};

bool otherMainWindowVisible(const QWidget *self)
{
    const auto windows = QApplication::topLevelWidgets();
    return std::any_of(windows.cbegin(), windows.cend(), [self](const QWidget *window) {
        return window != self && window->isVisible() && qobject_cast<const QMainWindow *>(window);
    });
}
}

DownloadsWindow::DownloadsWindow(DownloadManager *manager, QWidget *parent)
    : QMainWindow(parent)
    , m_manager(manager)
    , m_model(new DownloadsModel(manager, this))
    , m_proxy(new DownloadsFilter(this))
    , m_view(new QTreeView(this))
    , m_category(new QComboBox(this))
    , m_filter(new QLineEdit(this))
    , m_concurrency(new QSpinBox(this))
    , m_status(new QLabel(this))
{
    setObjectName(u"downloadsWindow"_s);
    setWindowTitle(i18nc("@title:window", "Downloads"));
    setAcceptDrops(true);
    resize(980, 480);

    QAction *add = createAction(u"add_download"_s,
                                u"list-add"_s,
                                i18nc("@action", "Add Download…"),
                                i18nc("@info:tooltip", "Download addresses, magnet links, streams or the files linked from a web page"));
    add->setShortcut(QKeySequence::New);
    connect(add, &QAction::triggered, this, [this] {
        showAndAdd(clipboardLinks());
    });
    QAction *resume = createAction(u"resume_download"_s,
                                   u"media-playback-start"_s,
                                   i18nc("@action", "Resume"),
                                   i18nc("@info:tooltip", "Resume or retry the selected downloads"));
    connect(resume, &QAction::triggered, this, [this] {
        const auto downloads = selectedDownloads();
        for (const auto &download : downloads) {
            m_manager->resume(download.id);
        }
    });
    QAction *pause = createAction(u"pause_download"_s,
                                  u"media-playback-pause"_s,
                                  i18nc("@action", "Pause"),
                                  i18nc("@info:tooltip", "Pause the selected downloads; they continue from where they stopped"));
    connect(pause, &QAction::triggered, this, [this] {
        const auto downloads = selectedDownloads();
        for (const auto &download : downloads) {
            m_manager->pause(download.id);
        }
    });
    QAction *remove =
        createAction(u"remove_download"_s, u"list-remove"_s, i18nc("@action", "Remove"), i18nc("@info:tooltip", "Remove the selected downloads from the list"));
    remove->setShortcut(QKeySequence::Delete);
    connect(remove, &QAction::triggered, this, &DownloadsWindow::removeSelected);
    QAction *open =
        createAction(u"open_download"_s, u"document-open"_s, i18nc("@action", "Open"), i18nc("@info:tooltip", "Open the selected downloaded files"));
    connect(open, &QAction::triggered, this, &DownloadsWindow::openSelected);
    QAction *reveal = createAction(u"reveal_download"_s,
                                   u"folder-open"_s,
                                   i18nc("@action", "Open Containing Folder"),
                                   i18nc("@info:tooltip", "Show the selected download in its folder"));
    connect(reveal, &QAction::triggered, this, &DownloadsWindow::revealSelected);
    QAction *changeAddress = createAction(u"change_download_address"_s,
                                          u"document-edit"_s,
                                          i18nc("@action", "Change Address…"),
                                          i18nc("@info:tooltip", "Replace an expired address and continue the download"));
    connect(changeAddress, &QAction::triggered, this, &DownloadsWindow::changeAddress);
    QAction *copy =
        createAction(u"copy_download_address"_s, u"edit-copy"_s, i18nc("@action", "Copy Address"), i18nc("@info:tooltip", "Copy the selected addresses"));
    connect(copy, &QAction::triggered, this, &DownloadsWindow::copyAddresses);
    QAction *resumeAll = createAction(u"resume_all_downloads"_s,
                                      u"media-seek-forward"_s,
                                      i18nc("@action", "Resume All"),
                                      i18nc("@info:tooltip", "Resume every paused download"));
    connect(resumeAll, &QAction::triggered, m_manager, &DownloadManager::resumeAll);
    QAction *pauseAll =
        createAction(u"pause_all_downloads"_s, u"media-playback-stop"_s, i18nc("@action", "Pause All"), i18nc("@info:tooltip", "Pause every running download"));
    connect(pauseAll, &QAction::triggered, m_manager, &DownloadManager::pauseAll);
    QAction *clear = createAction(u"clear_completed_downloads"_s,
                                  u"edit-clear-history"_s,
                                  i18nc("@action", "Clear Completed"),
                                  i18nc("@info:tooltip", "Remove completed downloads from the list; their files are kept"));
    connect(clear, &QAction::triggered, m_manager, &DownloadManager::clearCompleted);
    QAction *details = createAction(u"toggle_download_details"_s,
                                    u"documentinfo"_s,
                                    i18nc("@action", "Details"),
                                    i18nc("@info:tooltip", "Show the selected download's status, download information and local file"));
    details->setCheckable(true);
    connect(details, &QAction::toggled, this, [](bool shown) {
        if (Settings::downloadDetailsVisible() != shown) {
            Settings::setDownloadDetailsVisible(shown);
            Settings::self()->save();
        }
    });
    QAction *dropZone = createAction(u"toggle_download_drop_zone"_s,
                                     u"window-keep-above"_s,
                                     i18nc("@action", "Drop Zone"),
                                     i18nc("@info:tooltip", "Show a small toolbar above other windows that downloads links dragged onto it"));
    dropZone->setCheckable(true);
    connect(dropZone, &QAction::toggled, this, [](bool shown) {
        if (Settings::downloadDropZone() != shown) {
            Settings::setDownloadDropZone(shown);
            Settings::self()->save();
        }
    });

    m_toolbar = addToolBar(i18nc("@title:window toolbar", "Downloads"));
    auto *toolbar = m_toolbar;
    toolbar->setObjectName(u"downloadsToolbar"_s);
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    toolbar->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(toolbar, &QToolBar::customContextMenuRequested, this, &DownloadsWindow::showToolbarMenu);
    toolbar->addAction(add);
    toolbar->addSeparator();
    toolbar->addActions({resume, pause, remove});
    toolbar->addSeparator();
    toolbar->addActions({open, reveal});
    toolbar->addSeparator();
    toolbar->addActions({resumeAll, pauseAll, clear});
    toolbar->addSeparator();
    toolbar->addActions({details, dropZone});

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    auto *filters = new QHBoxLayout;
    m_category->setObjectName(u"downloadsCategory"_s);
    m_category->setAccessibleName(i18nc("@label:listbox", "Category"));
    m_category->addItem(QIcon::fromTheme(u"view-list-details"_s), i18nc("@item:inlistbox", "All Categories"), QString());
    for (const DownloadCategories::Category category : DownloadCategories::all()) {
        m_category->addItem(QIcon::fromTheme(DownloadCategories::iconName(category)), DownloadCategories::name(category), DownloadCategories::id(category));
    }
    filters->addWidget(m_category);
    m_filter->setObjectName(u"downloadsFilter"_s);
    m_filter->setPlaceholderText(i18nc("@info:placeholder", "Filter by name or address…"));
    m_filter->setClearButtonEnabled(true);
    filters->addWidget(m_filter, 1);
    auto *concurrencyLabel = new QLabel(i18nc("@label:spinbox", "S&imultaneous downloads:"), this);
    concurrencyLabel->setBuddy(m_concurrency);
    m_concurrency->setObjectName(u"downloadsConcurrency"_s);
    m_concurrency->setRange(1, DownloadSettings::maximumConcurrency);
    m_concurrency->setValue(m_manager->concurrency() > 0 ? m_manager->concurrency() : DownloadSettings::defaultConcurrency);
    filters->addWidget(concurrencyLabel);
    filters->addWidget(m_concurrency);
    layout->addLayout(filters);

    m_proxy->setSourceModel(m_model);
    m_proxy->setSortRole(DownloadsModel::SortRole);
    m_view->setObjectName(u"downloadsView"_s);
    m_view->setAccessibleName(i18nc("@label", "Downloads"));
    m_view->setModel(m_proxy);
    m_view->setRootIsDecorated(false);
    m_view->setUniformRowHeights(true);
    m_view->setAlternatingRowColors(true);
    m_view->setSortingEnabled(true);
    m_view->sortByColumn(DownloadsModel::AddedColumn, Qt::AscendingOrder);
    m_view->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setContextMenuPolicy(Qt::CustomContextMenu);
    m_view->setItemDelegateForColumn(DownloadsModel::ProgressColumn, new ProgressDelegate(m_view));
    m_view->header()->setStretchLastSection(false);
    m_view->header()->setSectionResizeMode(DownloadsModel::NameColumn, QHeaderView::Stretch);
    m_view->setColumnWidth(DownloadsModel::StatusColumn, 200);
    m_view->setColumnWidth(DownloadsModel::ProgressColumn, 130);
    m_view->setColumnWidth(DownloadsModel::AddressColumn, 220);
    m_details = new DownloadDetailsPanel(m_manager, this);
    m_splitter = new QSplitter(Qt::Horizontal, this);
    m_splitter->setObjectName(u"downloadsSplitter"_s);
    m_splitter->setChildrenCollapsible(false);
    m_splitter->addWidget(m_view);
    m_splitter->addWidget(m_details);
    m_splitter->setStretchFactor(0, 3);
    m_splitter->setStretchFactor(1, 1);
    layout->addWidget(m_splitter);
    setCentralWidget(central);

    m_status->setObjectName(u"downloadsStatus"_s);
    m_status->setTextFormat(Qt::PlainText);
    statusBar()->addWidget(m_status, 1);

    connect(m_category, &QComboBox::currentIndexChanged, this, [this] {
        static_cast<DownloadsFilter *>(m_proxy)->setCategory(m_category->currentData().toString());
    });
    connect(m_filter, &QLineEdit::textChanged, this, [this](const QString &text) {
        static_cast<DownloadsFilter *>(m_proxy)->setText(text);
    });
    connect(m_concurrency, &QSpinBox::valueChanged, this, [this](int value) {
        m_manager->setConcurrency(value);
        DownloadSettings::Values values = DownloadSettings::current();
        values.concurrency = value;
        DownloadSettings::apply(values);
    });
    // Preferences › Tools › Downloads changes the same setting.
    connect(Settings::self(), &Settings::configChanged, this, [this] {
        const int concurrency = DownloadSettings::current().concurrency;
        const QSignalBlocker blocker(m_concurrency);
        m_concurrency->setValue(concurrency);
        m_manager->setConcurrency(concurrency);
        applyViewSettings();
    });
    connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged, this, &DownloadsWindow::updateActions);
    connect(m_view->selectionModel(), &QItemSelectionModel::currentRowChanged, this, [this](const QModelIndex &current) {
        m_details->setDownload(current.isValid() ? m_model->download(m_proxy->mapToSource(current).row()).id : QString());
    });
    connect(m_view, &QTreeView::activated, this, [this](const QModelIndex &index) {
        const DownloadManager::Download download = m_model->download(m_proxy->mapToSource(index).row());
        if (download.state == State::Completed) {
            openSelected();
        } else if (download.state == State::Paused || download.state == State::Failed) {
            m_manager->resume(download.id);
        }
    });
    connect(m_view, &QTreeView::customContextMenuRequested, this, [this, open, reveal, resume, pause, changeAddress, copy, remove](const QPoint &position) {
        if (!m_view->indexAt(position).isValid()) {
            return;
        }
        QMenu menu(this);
        menu.addActions({open, reveal});
        menu.addSeparator();
        menu.addActions({resume, pause, changeAddress, copy});
        menu.addSeparator();
        menu.addAction(remove);
        menu.exec(m_view->viewport()->mapToGlobal(position));
    });
    m_refresh.setSingleShot(true);
    m_refresh.setInterval(std::chrono::milliseconds(150));
    connect(&m_refresh, &QTimer::timeout, this, [this] {
        updateActions();
        updateStatus();
    });
    for (const auto signal : {&DownloadManager::added, &DownloadManager::removed, &DownloadManager::changed}) {
        connect(m_manager, signal, &m_refresh, qOverload<>(&QTimer::start));
    }
    connect(m_manager, &DownloadManager::finished, this, [this](const QString &id) {
        const DownloadManager::Download download = m_manager->download(id);
        if (download.state == State::Completed) {
            statusBar()->showMessage(i18nc("@info:status %1 is a file name", "Downloaded “%1”.", download.fileName), 8000);
        } else if (download.state == State::Failed) {
            statusBar()->showMessage(i18nc("@info:status %1 is a file name, %2 an error", "“%1” failed: %2", download.fileName, download.error), 8000);
        }
    });

    const KConfigGroup state = KSharedConfig::openStateConfig()->group(windowStateGroup);
    if (const QByteArray geometry = QByteArray::fromBase64(state.readEntry("Geometry", QByteArray())); !geometry.isEmpty()) {
        restoreGeometry(geometry);
    }
    if (const QByteArray header = QByteArray::fromBase64(state.readEntry("Header", QByteArray())); !header.isEmpty()) {
        m_view->header()->restoreState(header);
    }
    if (const QByteArray splitter = QByteArray::fromBase64(state.readEntry("Splitter", QByteArray())); !splitter.isEmpty()) {
        m_splitter->restoreState(splitter);
    }
    applyViewSettings();
    updateActions();
    updateStatus();
}

DownloadsWindow::~DownloadsWindow() = default;

DownloadManager *DownloadsWindow::sharedManager()
{
    static QPointer<DownloadManager> manager;
    if (!manager) {
        manager = new DownloadManager(KSharedConfig::openStateConfig(), qApp);
        manager->setConcurrency(DownloadSettings::current().concurrency);
        QObject::connect(Settings::self(), &Settings::configChanged, manager, [manager = manager.data()] {
            manager->setConcurrency(DownloadSettings::current().concurrency);
        });
        QObject::connect(qApp, &QCoreApplication::aboutToQuit, manager, &DownloadManager::save);
    }
    return manager;
}

DownloadsWindow *DownloadsWindow::shared()
{
    static QPointer<DownloadsWindow> window;
    if (!window) {
        window = new DownloadsWindow(sharedManager());
    }
    return window;
}

QString DownloadsWindow::clipboardLinks()
{
    const QString text = QGuiApplication::clipboard()->text();
    return text.size() <= 1024 * 1024 && !DownloadLinks::parse(text).isEmpty() ? text : QString();
}

int DownloadsWindow::startDownloads(DownloadManager *manager, const QString &text)
{
    if (!manager || text.size() > 1024 * 1024) {
        return 0;
    }
    const DownloadSettings::Values settings = DownloadSettings::current();
    const QUrl folder = DownloadSettings::folder(settings);
    const DownloadManager::Options options = DownloadSettings::addOptions(settings);
    int added = 0;
    const QList<DownloadLinks::Link> links = DownloadLinks::parse(text);
    for (const DownloadLinks::Link &link : links) {
        // Streams need a local folder, as Add Downloads says.
        if (link.kind == DownloadLinks::Kind::Stream && !folder.isLocalFile() && !options.typeFolders) {
            continue;
        }
        added += !manager->add(link, folder, options).isEmpty();
    }
    return added;
}

DownloadManager *DownloadsWindow::manager() const
{
    return m_manager;
}

void DownloadsWindow::setRevealHandler(RevealHandler handler)
{
    m_reveal = std::move(handler);
}

void DownloadsWindow::present()
{
    setWindowState(windowState() & ~Qt::WindowMinimized);
    show();
    raise();
    activateWindow();
}

AddDownloadDialog *DownloadsWindow::showAndAdd(const QString &text, const QUrl &folder)
{
    present();
    const DownloadSettings::Values settings = DownloadSettings::current();
    auto *dialog =
        new AddDownloadDialog(text, folder.isValid() && !folder.isEmpty() ? folder : DownloadSettings::folder(settings), settings.categoryFolders, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setTypeFolders(settings.typeFolders);
    connect(dialog, &QDialog::accepted, this, [this, dialog] {
        const DownloadManager::Options options = dialog->options();
        const QList<DownloadLinks::Link> links = dialog->links();
        int added = 0;
        for (const DownloadLinks::Link &link : links) {
            added += !m_manager->add(link, dialog->folder(), options).isEmpty();
        }
        statusBar()->showMessage(i18ncp("@info:status", "Added %1 download.", "Added %1 downloads.", added), 5000);
        DownloadSettings::Values values = DownloadSettings::current();
        values.typeFolders = options.typeFolders.has_value();
        if (dialog->folder().isLocalFile() && !options.typeFolders) {
            values.categoryFolders = options.categoryFolders;
        }
        DownloadSettings::apply(values);
    });
    dialog->open();
    return dialog;
}

QAction *DownloadsWindow::createAction(const QString &name, const QString &icon, const QString &text, const QString &toolTip)
{
    auto *action = new QAction(SymbolicIcon::fromTheme(icon), text, this);
    action->setObjectName(name);
    action->setToolTip(toolTip);
    QWidget::addAction(action);
    return action;
}

QList<DownloadManager::Download> DownloadsWindow::selectedDownloads() const
{
    QList<DownloadManager::Download> downloads;
    const auto rows = m_view->selectionModel()->selectedRows();
    for (const QModelIndex &index : rows) {
        const DownloadManager::Download download = m_model->download(m_proxy->mapToSource(index).row());
        if (!download.id.isEmpty()) {
            downloads.append(download);
        }
    }
    return downloads;
}

void DownloadsWindow::updateActions()
{
    const auto selected = selectedDownloads();
    const auto any = [&selected](auto predicate) {
        return std::any_of(selected.cbegin(), selected.cend(), predicate);
    };
    const auto enable = [this](const QString &name, bool enabled) {
        if (auto *action = findChild<QAction *>(name, Qt::FindDirectChildrenOnly)) {
            action->setEnabled(enabled);
        }
    };
    const auto isMagnet = [](const DownloadManager::Download &download) {
        return download.link.kind == DownloadLinks::Kind::Magnet;
    };
    enable(u"resume_download"_s, any([&isMagnet](const DownloadManager::Download &download) {
               return download.state == State::Paused || download.state == State::Failed || (isMagnet(download) && download.state == State::HandedOff);
           }));
    enable(u"pause_download"_s, any([&isMagnet](const DownloadManager::Download &download) {
               return download.isActive() && !isMagnet(download);
           }));
    enable(u"remove_download"_s, !selected.isEmpty());
    enable(u"open_download"_s, any([](const DownloadManager::Download &download) {
               return download.state == State::Completed;
           }));
    enable(u"reveal_download"_s, selected.size() == 1 && !isMagnet(selected.first()));
    enable(u"change_download_address"_s, selected.size() == 1 && selected.first().state != State::Completed);
    enable(u"copy_download_address"_s, !selected.isEmpty());
    const auto all = m_manager->downloads();
    const auto anyInList = [&all](auto predicate) {
        return std::any_of(all.cbegin(), all.cend(), predicate);
    };
    enable(u"resume_all_downloads"_s, anyInList([](const DownloadManager::Download &download) {
               return download.state == State::Paused;
           }));
    enable(u"pause_all_downloads"_s, anyInList([](const DownloadManager::Download &download) {
               return download.isActive();
           }));
    enable(u"clear_completed_downloads"_s, anyInList([](const DownloadManager::Download &download) {
               return download.state == State::Completed || download.state == State::HandedOff;
           }));
}

void DownloadsWindow::updateStatus()
{
    int running = 0;
    int queued = 0;
    int paused = 0;
    int failed = 0;
    unsigned long speed = 0;
    const auto all = m_manager->downloads();
    for (const DownloadManager::Download &download : all) {
        running += download.state == State::Running;
        queued += download.state == State::Queued;
        paused += download.state == State::Paused;
        failed += download.state == State::Failed;
        speed += download.state == State::Running ? download.speed : 0;
    }
    if (all.isEmpty()) {
        m_status->setText(i18nc("@info:status", "No downloads. Use Add Download, or drop links on this window."));
        return;
    }
    QStringList parts;
    parts.append(i18ncp("@info:status", "%1 downloading", "%1 downloading", running));
    if (queued > 0) {
        parts.append(i18ncp("@info:status", "%1 queued", "%1 queued", queued));
    }
    if (paused > 0) {
        parts.append(i18ncp("@info:status", "%1 paused", "%1 paused", paused));
    }
    if (failed > 0) {
        parts.append(i18ncp("@info:status", "%1 failed", "%1 failed", failed));
    }
    if (speed > 0) {
        parts.append(i18nc("@info:status transfer speed", "%1/s", KIO::convertSize(speed)));
    }
    m_status->setText(parts.join(i18nc("@info:status separator", ", ")));
}

void DownloadsWindow::openSelected()
{
    const auto downloads = selectedDownloads();
    for (const DownloadManager::Download &download : downloads) {
        if (download.state != State::Completed) {
            continue;
        }
        // The file manager's opening, so AppImages open as AppImageLauncher opens them (M35).
        FileOperations::open(KFileItem(download.destination()), this);
    }
}

void DownloadsWindow::revealSelected()
{
    const auto downloads = selectedDownloads();
    if (downloads.size() != 1) {
        return;
    }
    const DownloadManager::Download &download = downloads.first();
    const QList<QUrl> items = download.state == State::Completed ? QList<QUrl>{download.destination()} : QList<QUrl>();
    if (m_reveal) {
        m_reveal(download.folder, items);
    } else if (!items.isEmpty()) {
        KIO::highlightInFileManager(items);
    } else {
        auto *job = new KIO::OpenUrlJob(download.folder, u"inode/directory"_s);
        job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, this));
        job->start();
    }
}

void DownloadsWindow::changeAddress()
{
    const auto downloads = selectedDownloads();
    if (downloads.size() != 1) {
        return;
    }
    const DownloadManager::Download download = downloads.first();
    bool ok = false;
    const QString text = QInputDialog::getText(this,
                                               i18nc("@title:window", "Change Address"),
                                               i18nc("@label:textbox %1 is a file name", "New address for “%1”:", download.fileName),
                                               QLineEdit::Normal,
                                               download.link.url.toDisplayString(QUrl::RemovePassword),
                                               &ok);
    if (!ok || text.trimmed().isEmpty()) {
        return;
    }
    const QList<DownloadLinks::Link> links = DownloadLinks::parse(text);
    if (links.isEmpty() || !m_manager->changeAddress(download.id, links.first().url)) {
        QMessageBox::warning(this,
                             i18nc("@title:window", "Change Address"),
                             i18nc("@info", "The address could not be used for this download. Enter a link of the same kind, such as another HTTP address."));
    }
}

void DownloadsWindow::copyAddresses()
{
    QStringList addresses;
    const auto downloads = selectedDownloads();
    for (const DownloadManager::Download &download : downloads) {
        addresses.append(download.link.url.toString(QUrl::RemovePassword | QUrl::FullyEncoded));
    }
    if (!addresses.isEmpty()) {
        QGuiApplication::clipboard()->setText(addresses.join(u'\n'));
    }
}

void DownloadsWindow::removeSelected()
{
    const auto downloads = selectedDownloads();
    if (downloads.isEmpty()) {
        return;
    }
    const auto unfinished = std::count_if(downloads.cbegin(), downloads.cend(), [](const DownloadManager::Download &download) {
        return download.state != State::Completed && download.state != State::HandedOff && download.link.kind == DownloadLinks::Kind::File;
    });
    if (unfinished > 0
        && !ConfirmPrompt::ask(this,
                               QMessageBox::Warning,
                               i18nc("@title:window", "Remove Downloads"),
                               i18ncp("@info",
                                      "Remove %1 unfinished download from the list and delete its partially downloaded file? Completed files are kept.",
                                      "Remove %1 unfinished downloads from the list and delete their partially downloaded files? Completed files are kept.",
                                      int(unfinished)),
                               KGuiItem(i18nc("@action:button", "Remove"), u"list-remove"_s))) {
        return;
    }
    for (const DownloadManager::Download &download : downloads) {
        m_manager->remove(download.id, true);
    }
}

void DownloadsWindow::saveState()
{
    KConfigGroup state = KSharedConfig::openStateConfig()->group(windowStateGroup);
    state.writeEntry("Geometry", saveGeometry().toBase64());
    state.writeEntry("Header", m_view->header()->saveState().toBase64());
    state.writeEntry("Splitter", m_splitter->saveState().toBase64());
    state.syncNow();
}

void DownloadsWindow::applyViewSettings()
{
    m_toolbar->setToolButtonStyle(Settings::downloadToolbarLabels() ? Qt::ToolButtonTextBesideIcon : Qt::ToolButtonIconOnly);
    const bool details = Settings::downloadDetailsVisible();
    m_details->setVisible(details);
    if (QAction *toggle = findChild<QAction *>(u"toggle_download_details"_s, Qt::FindDirectChildrenOnly)) {
        const QSignalBlocker blocker(toggle);
        toggle->setChecked(details);
    }
    if (QAction *toggle = findChild<QAction *>(u"toggle_download_drop_zone"_s, Qt::FindDirectChildrenOnly)) {
        const QSignalBlocker blocker(toggle);
        toggle->setChecked(Settings::downloadDropZone());
    }
}

void DownloadsWindow::showToolbarMenu(const QPoint &position)
{
    QMenu menu(this);
    QAction *labels = menu.addAction(i18nc("@action:inmenu", "Show Text Labels"));
    labels->setObjectName(u"downloadsToolbarLabels"_s);
    labels->setCheckable(true);
    labels->setChecked(Settings::downloadToolbarLabels());
    connect(labels, &QAction::toggled, this, [](bool shown) {
        Settings::setDownloadToolbarLabels(shown);
        Settings::self()->save();
    });
    menu.exec(m_toolbar->mapToGlobal(position));
}

void DownloadsWindow::closeEvent(QCloseEvent *event)
{
    const int active = m_manager->activeCount();
    if (active > 0 && !otherMainWindowVisible(this)) {
        // Closing the last window quits, which would interrupt the downloads.
        if (!ConfirmPrompt::ask(this,
                                QMessageBox::Warning,
                                i18nc("@title:window", "Stop Downloads"),
                                i18ncp("@info",
                                       "%1 download is still running. Stop it now? It continues from where it stopped when you resume it.",
                                       "%1 downloads are still running. Stop them now? They continue from where they stopped when you resume them.",
                                       active),
                                KGuiItem(i18nc("@action:button", "Stop Downloads"), u"process-stop"_s))) {
            event->ignore();
            return;
        }
        m_manager->pauseAll();
    }
    saveState();
    event->accept();
}

void DownloadsWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls() || event->mimeData()->hasText()) {
        event->acceptProposedAction();
    }
}

void DownloadsWindow::dropEvent(QDropEvent *event)
{
    const QString text = DownloadLinks::textFromMimeData(event->mimeData());
    event->acceptProposedAction();
    showAndAdd(text);
}
