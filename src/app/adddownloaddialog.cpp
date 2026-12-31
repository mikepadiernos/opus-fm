// SPDX-License-Identifier: GPL-3.0-or-later

#include "adddownloaddialog.h"

#include "downloadsettings.h"
#include "streamdownloadjob.h"

#include <KIO/StoredTransferJob>
#include <KLocalizedString>
#include <KUrlRequester>

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <memory>

using namespace Qt::StringLiterals;

namespace
{
/// Pages larger than this are not searched for links.
constexpr qulonglong maximumPageSize = 8 * 1024 * 1024;

QString kindText(const DownloadLinks::Link &link)
{
    switch (link.kind) {
    case DownloadLinks::Kind::Magnet:
        return i18nc("@item:intable download type", "Magnet link");
    case DownloadLinks::Kind::Stream:
        return i18nc("@item:intable download type", "Stream");
    case DownloadLinks::Kind::File:
        break;
    }
    return i18nc("@item:intable download type", "File");
}

QUrl firstPage(const QString &text)
{
    const QList<DownloadLinks::Link> links = DownloadLinks::parse(text);
    for (const DownloadLinks::Link &link : links) {
        if (link.url.scheme() == "http"_L1 || link.url.scheme() == "https"_L1) {
            return link.url;
        }
    }
    return {};
}
}

AddDownloadDialog::AddDownloadDialog(const QString &text, const QUrl &folder, bool categoryFolders, QWidget *parent)
    : QDialog(parent)
    , m_text(new QPlainTextEdit(this))
    , m_list(new QTreeWidget(this))
    , m_findLinks(new QPushButton(QIcon::fromTheme(u"edit-find"_s), i18nc("@action:button", "Find Links on Page"), this))
    , m_folder(new KUrlRequester(folder, this))
    , m_categoryFolders(new QCheckBox(i18nc("@option:check", "Sort into category folders"), this))
    , m_typeFolders(new QCheckBox(i18nc("@option:check", "Save each file type in its own folder"), this))
    , m_start(new QCheckBox(i18nc("@option:check", "Start downloading now"), this))
    , m_status(new QLabel(this))
{
    setObjectName(u"addDownloadDialog"_s);
    setWindowTitle(i18nc("@title:window", "Add Downloads"));
    resize(760, 540);
    auto *layout = new QVBoxLayout(this);

    auto *addressLabel = new QLabel(i18nc("@label:textbox", "&Addresses:"), this);
    addressLabel->setBuddy(m_text);
    layout->addWidget(addressLabel);
    m_text->setObjectName(u"addDownloadText"_s);
    m_text->setTabChangesFocus(true);
    m_text->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_text->setPlaceholderText(i18nc("@info:placeholder",
                                     "One address per line: HTTP, HTTPS, FTP, SFTP or WebDAV links, magnet links or info hashes, Thunder, FlashGet or "
                                     "QQDL links, HLS or DASH streams, curl, wget, aria2c or axel commands, or JSON"));
    m_text->setPlainText(text);
    layout->addWidget(m_text, 1);

    auto *listRow = new QHBoxLayout;
    auto *listLabel = new QLabel(i18nc("@label", "&Downloads:"), this);
    listLabel->setBuddy(m_list);
    listRow->addWidget(listLabel);
    listRow->addStretch();
    m_findLinks->setObjectName(u"addDownloadFindLinks"_s);
    m_findLinks->setToolTip(i18nc("@info:tooltip", "Read the first web page address and list the files and media it links to"));
    listRow->addWidget(m_findLinks);
    layout->addLayout(listRow);
    m_list->setObjectName(u"addDownloadList"_s);
    m_list->setRootIsDecorated(false);
    m_list->setHeaderLabels({i18nc("@title:column", "Name"), i18nc("@title:column", "Type"), i18nc("@title:column", "Address")});
    m_list->header()->setSectionResizeMode(2, QHeaderView::Stretch);
    layout->addWidget(m_list, 2);

    auto *form = new QFormLayout;
    m_folder->setObjectName(u"addDownloadFolder"_s);
    m_folder->setMode(KFile::Directory);
    m_folder->setAcceptMode(QFileDialog::AcceptSave);
    m_folder->setAccessibleName(i18nc("@label", "Save in"));
    auto *folderLabel = new QLabel(i18nc("@label:chooser", "&Save in:"), this);
    folderLabel->setBuddy(m_folder);
    form->addRow(folderLabel, m_folder);
    m_categoryFolders->setObjectName(u"addDownloadCategoryFolders"_s);
    m_categoryFolders->setChecked(categoryFolders);
    m_categoryFolders->setToolTip(i18nc("@info:tooltip", "Save videos, music, documents and other types in subfolders of a local folder"));
    form->addRow(QString(), m_categoryFolders);
    m_typeFolders->setObjectName(u"addDownloadTypeFolders"_s);
    m_typeFolders->setToolTip(
        i18nc("@info:tooltip", "Save each file type in the folder chosen under Preferences › Tools › Downloads; other types go to the folder above"));
    form->addRow(QString(), m_typeFolders);
    connect(m_typeFolders, &QCheckBox::toggled, this, &AddDownloadDialog::updateState);
    m_start->setObjectName(u"addDownloadStart"_s);
    m_start->setChecked(true);
    form->addRow(QString(), m_start);
    layout->addLayout(form);

    m_status->setObjectName(u"addDownloadStatus"_s);
    m_status->setWordWrap(true);
    m_status->setTextFormat(Qt::PlainText);
    layout->addWidget(m_status);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    m_accept = buttons->button(QDialogButtonBox::Ok);
    m_accept->setText(i18nc("@action:button", "Download"));
    m_accept->setIcon(QIcon::fromTheme(u"download"_s));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    m_parseTimer.setSingleShot(true);
    m_parseTimer.setInterval(std::chrono::milliseconds(250));
    connect(&m_parseTimer, &QTimer::timeout, this, &AddDownloadDialog::parse);
    connect(m_text, &QPlainTextEdit::textChanged, &m_parseTimer, qOverload<>(&QTimer::start));
    connect(m_list, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem *item) {
        const int row = m_list->indexOfTopLevelItem(item);
        if (row >= 0 && row < m_links.size()) {
            if (item->checkState(0) == Qt::Checked) {
                m_unchecked.remove(m_links.at(row).url);
            } else {
                m_unchecked.insert(m_links.at(row).url);
            }
        }
        updateState();
    });
    connect(m_folder, &KUrlRequester::textChanged, this, &AddDownloadDialog::updateState);
    connect(m_findLinks, &QPushButton::clicked, this, &AddDownloadDialog::findLinksOnPage);
    parse();
    m_text->setFocus();
}

AddDownloadDialog::~AddDownloadDialog()
{
    if (m_pageJob) {
        m_pageJob->kill();
    }
}

void AddDownloadDialog::parse()
{
    m_parseTimer.stop();
    m_showingPage = false;
    showLinks(DownloadLinks::parse(m_text->toPlainText()), false);
}

void AddDownloadDialog::showLinks(const QList<DownloadLinks::Link> &links, bool preselectFiles)
{
    m_links = links;
    if (preselectFiles) {
        m_unchecked.clear();
    }
    const QSignalBlocker blocker(m_list);
    m_list->clear();
    for (const DownloadLinks::Link &link : links) {
        const QString name = DownloadLinks::fileNameFor(link);
        auto *item = new QTreeWidgetItem(m_list, {name, kindText(link), link.url.toDisplayString(QUrl::RemovePassword)});
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        const DownloadCategories::Category category =
            link.kind == DownloadLinks::Kind::Magnet ? DownloadCategories::Category::Torrent : DownloadCategories::categoryFor(name);
        item->setIcon(0, QIcon::fromTheme(DownloadCategories::iconName(category)));
        if (preselectFiles && !DownloadLinks::looksLikeFile(link.url)) {
            m_unchecked.insert(link.url);
        }
        item->setCheckState(0, m_unchecked.contains(link.url) ? Qt::Unchecked : Qt::Checked);
        if (!link.headers.isEmpty()) {
            QStringList names;
            for (const DownloadLinks::Header &header : link.headers) {
                names.append(header.name);
            }
            // Values such as cookies are kept out of tooltips.
            item->setToolTip(1, i18nc("@info:tooltip %1 lists header names", "Requested with these headers: %1", names.join(u", "_s)));
        }
    }
    m_list->resizeColumnToContents(0);
    m_list->resizeColumnToContents(1);
    updateState();
}

void AddDownloadDialog::findLinksOnPage()
{
    const QUrl page = firstPage(m_text->toPlainText());
    if (!page.isValid() || m_pageJob) {
        return;
    }
    KIO::StoredTransferJob *job = KIO::storedGet(page, KIO::NoReload, KIO::HideProgressInfo);
    job->setUiDelegate(nullptr);
    for (const DownloadLinks::Link &link : std::as_const(m_links)) {
        if (link.url == page) {
            DownloadManager::addRequestMetaData(job, link.headers);
        }
    }
    m_pageJob = job;
    m_status->setText(i18nc("@info:status %1 is a web address", "Looking for links on %1…", page.toDisplayString(QUrl::RemovePassword)));
    auto tooLarge = std::make_shared<bool>(false);
    connect(job, &KJob::totalAmountChanged, this, [job, tooLarge](KJob *, KJob::Unit unit, qulonglong amount) {
        if (unit == KJob::Bytes && amount > maximumPageSize && !*tooLarge) {
            *tooLarge = true;
            job->kill(KJob::EmitResult);
        }
    });
    connect(job, &KJob::result, this, [this, job, page, tooLarge] {
        m_pageJob = nullptr;
        if (*tooLarge || job->error()) {
            updateState();
            m_status->setText(*tooLarge ? i18nc("@info", "The page is too large to search for links.") : job->errorString());
            return;
        }
        const QUrl finalUrl = job->url().isValid() ? job->url() : page;
        const QList<DownloadLinks::Link> found = DownloadLinks::extractFromHtml(QString::fromUtf8(job->data()), finalUrl);
        if (found.isEmpty()) {
            updateState();
            m_status->setText(i18nc("@info:status", "No downloadable links were found on the page."));
            return;
        }
        m_showingPage = true;
        showLinks(found, true);
    });
    updateState();
}

void AddDownloadDialog::updateState()
{
    int checked = 0;
    int magnets = 0;
    int streams = 0;
    for (int row = 0; row < m_list->topLevelItemCount() && row < m_links.size(); ++row) {
        if (m_list->topLevelItem(row)->checkState(0) != Qt::Checked) {
            continue;
        }
        ++checked;
        magnets += m_links.at(row).kind == DownloadLinks::Kind::Magnet;
        streams += m_links.at(row).kind == DownloadLinks::Kind::Stream;
    }
    const QUrl target = folder();
    const bool validFolder = target.isValid() && !target.isEmpty();
    const bool remoteStreams = streams > 0 && validFolder && !target.isLocalFile();
    m_accept->setEnabled(checked > 0 && validFolder && !remoteStreams);
    m_findLinks->setEnabled(!m_pageJob && firstPage(m_text->toPlainText()).isValid());
    m_categoryFolders->setEnabled((!validFolder || target.isLocalFile()) && !m_typeFolders->isChecked());

    QStringList notes;
    if (m_links.isEmpty()) {
        if (!m_text->toPlainText().trimmed().isEmpty()) {
            notes.append(i18nc("@info:status", "No supported addresses were found."));
        }
    } else {
        if (m_showingPage) {
            notes.append(i18ncp("@info:status", "Found %1 link on the page.", "Found %1 links on the page.", m_links.size()));
        }
        notes.append(i18ncp("@info:status", "%1 download selected.", "%1 downloads selected.", checked));
    }
    if (magnets > 0) {
        notes.append(i18nc("@info:status", "Magnet links open in your BitTorrent client."));
    }
    if (streams > 0 && StreamDownloadJob::findProgram().isEmpty()) {
        notes.append(i18nc("@info:status", "Streams need yt-dlp, which isn't installed."));
    }
    if (remoteStreams) {
        notes.append(i18nc("@info:status", "Streams can only be saved in local folders."));
    }
    if (!validFolder) {
        notes.append(i18nc("@info:status", "Choose a folder to save in."));
    }
    m_status->setText(notes.join(u' '));
}

QList<DownloadLinks::Link> AddDownloadDialog::links() const
{
    QList<DownloadLinks::Link> checked;
    for (int row = 0; row < m_list->topLevelItemCount() && row < m_links.size(); ++row) {
        if (m_list->topLevelItem(row)->checkState(0) == Qt::Checked) {
            checked.append(m_links.at(row));
        }
    }
    return checked;
}

QUrl AddDownloadDialog::folder() const
{
    return m_folder->url();
}

DownloadManager::Options AddDownloadDialog::options() const
{
    DownloadManager::Options options{.categoryFolders = m_categoryFolders->isChecked() && m_categoryFolders->isEnabled(), .start = m_start->isChecked()};
    if (m_typeFolders->isChecked()) {
        options.typeFolders = DownloadSettings::current().folders;
    }
    return options;
}

void AddDownloadDialog::setTypeFolders(bool on)
{
    m_typeFolders->setChecked(on);
    updateState();
}
