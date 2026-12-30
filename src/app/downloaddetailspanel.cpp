// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloaddetailspanel.h"

#include "downloaddetails.h"
#include "downloadmanager.h"
#include "uiconventions.h"

#include <KLocalizedString>

#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMimeDatabase>
#include <QProgressBar>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

namespace
{
QList<std::pair<QString, QString>> pairs(const QList<DownloadDetails::Row> &rows)
{
    QList<std::pair<QString, QString>> result;
    result.reserve(rows.size());
    for (const DownloadDetails::Row &row : rows) {
        result.append({row.label, row.value});
    }
    return result;
}

QLabel *valueLabel()
{
    auto *label = new QLabel;
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    label->setFocusPolicy(Qt::TabFocus);
    return label;
}
}

DownloadDetailsPanel::DownloadDetailsPanel(DownloadManager *manager, QWidget *parent)
    : QWidget(parent)
    , m_manager(manager)
    , m_icon(new QLabel(this))
    , m_name(new QLabel(this))
    , m_summary(new QLabel(this))
    , m_progress(new QProgressBar(this))
    , m_empty(new QLabel(i18nc("@info", "Select a download to see its details."), this))
    , m_scroll(new QScrollArea(this))
    , m_content(new QWidget)
    , m_downloadForm(new QFormLayout)
    , m_fileForm(new QFormLayout)
{
    setObjectName(u"downloadDetails"_s);
    setAccessibleName(i18nc("@label", "Download details"));
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(UiConventions::panelMargins());
    m_empty->setObjectName(u"downloadDetailsEmpty"_s);
    m_empty->setWordWrap(true);
    m_empty->setAlignment(Qt::AlignCenter);
    outer->addWidget(m_empty);

    m_scroll->setObjectName(u"downloadDetailsScroll"_s);
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setWidget(m_content);
    outer->addWidget(m_scroll, 1);

    auto *column = new QVBoxLayout(m_content);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(UiConventions::LargeSpacing);
    auto *header = new QHBoxLayout;
    header->setSpacing(UiConventions::LargeSpacing);
    m_icon->setObjectName(u"downloadDetailsIcon"_s);
    header->addWidget(m_icon, 0, Qt::AlignTop);
    auto *titles = new QVBoxLayout;
    titles->setSpacing(UiConventions::SmallSpacing);
    m_name->setObjectName(u"downloadDetailsName"_s);
    m_name->setWordWrap(true);
    m_name->setTextFormat(Qt::PlainText);
    m_name->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    UiConventions::makeHeading(m_name);
    titles->addWidget(m_name);
    m_summary->setObjectName(u"downloadDetailsSummary"_s);
    m_summary->setWordWrap(true);
    m_summary->setTextFormat(Qt::PlainText);
    titles->addWidget(m_summary);
    header->addLayout(titles, 1);
    column->addLayout(header);
    m_progress->setObjectName(u"downloadDetailsProgress"_s);
    m_progress->setAccessibleName(i18nc("@label", "Download progress"));
    m_progress->setRange(0, 100);
    column->addWidget(m_progress);

    auto *download = new QGroupBox(i18nc("@title:group", "Download"), m_content);
    download->setObjectName(u"downloadDetailsDownload"_s);
    download->setLayout(m_downloadForm);
    column->addWidget(download);
    auto *file = new QGroupBox(i18nc("@title:group", "Local File"), m_content);
    file->setObjectName(u"downloadDetailsFile"_s);
    file->setLayout(m_fileForm);
    column->addWidget(file);
    column->addStretch();

    if (m_manager) {
        connect(m_manager, &DownloadManager::changed, this, [this](const QString &id) {
            if (id == m_id) {
                refresh();
            }
        });
        connect(m_manager, &DownloadManager::finished, this, [this](const QString &id) {
            if (id == m_id) {
                refresh();
            }
        });
        connect(m_manager, &DownloadManager::removed, this, [this](const QString &id) {
            if (id == m_id) {
                setDownload({});
            }
        });
    }
    setDownload({});
}

void DownloadDetailsPanel::setDownload(const QString &id)
{
    m_id = id;
    refresh();
}

QString DownloadDetailsPanel::download() const
{
    return m_id;
}

void DownloadDetailsPanel::refresh()
{
    const DownloadManager::Download download = m_manager && !m_id.isEmpty() ? m_manager->download(m_id) : DownloadManager::Download();
    const bool shown = !download.id.isEmpty();
    m_empty->setVisible(!shown);
    m_scroll->setVisible(shown);
    if (!shown) {
        m_id.clear();
        return;
    }
    const QString iconName = download.link.kind == DownloadLinks::Kind::Magnet
        ? u"application-x-bittorrent"_s
        : QMimeDatabase().mimeTypeForFile(download.fileName, QMimeDatabase::MatchExtension).iconName();
    const int iconSize = style()->pixelMetric(QStyle::PM_LargeIconSize);
    m_icon->setPixmap(QIcon::fromTheme(iconName, QIcon::fromTheme(DownloadCategories::iconName(download.category))).pixmap(iconSize));
    m_name->setText(download.fileName);
    m_summary->setText(DownloadDetails::summary(download));
    const int percent = DownloadDetails::percent(download);
    if (percent < 0 && download.state == DownloadManager::State::Running) {
        m_progress->setRange(0, 0);
    } else {
        m_progress->setRange(0, 100);
        m_progress->setValue(qMax(0, percent));
    }
    m_progress->setVisible(download.link.kind != DownloadLinks::Kind::Magnet);
    fill(m_downloadForm, pairs(DownloadDetails::downloadRows(download)));
    fill(m_fileForm, pairs(DownloadDetails::fileRows(download)));
}

void DownloadDetailsPanel::fill(QFormLayout *form, const QList<std::pair<QString, QString>> &rows)
{
    // Rows are reused while their count stays the same, so the focus and a selection stay put.
    if (form->rowCount() != rows.size()) {
        while (form->rowCount() > 0) {
            form->removeRow(0);
        }
        for (qsizetype i = 0; i < rows.size(); ++i) {
            auto *value = valueLabel();
            auto *label = new QLabel;
            label->setBuddy(value);
            form->addRow(label, value);
        }
    }
    for (int row = 0; row < rows.size(); ++row) {
        auto *label = qobject_cast<QLabel *>(form->itemAt(row, QFormLayout::LabelRole)->widget());
        auto *value = qobject_cast<QLabel *>(form->itemAt(row, QFormLayout::FieldRole)->widget());
        label->setText(rows.at(row).first);
        value->setText(rows.at(row).second);
        value->setAccessibleName(rows.at(row).first.chopped(rows.at(row).first.endsWith(u':') ? 1 : 0));
    }
}
