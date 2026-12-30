// SPDX-License-Identifier: GPL-3.0-or-later

#include "operationsdialog.h"

#include "administratorretry.h"
#include "confirmprompt.h"
#include "fileoperations.h"

#include <KGuiItem>
#include <KLocalizedString>

#include <QClipboard>
#include <QDialogButtonBox>
#include <QGuiApplication>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
QString resultText(const OperationRecord *record)
{
    if (!record->isFinished()) {
        return {};
    }
    const auto missing = record->notTransferred().size();
    QString text;
    if (!record->errorText().isEmpty()) {
        text = record->errorText();
    } else if (missing > 0 && record->state() == OperationRecord::State::Completed) {
        text = i18ncp("@info", "One item not fully transferred", "%1 items not fully transferred", missing);
    } else if (missing > 0) {
        text = i18ncp("@info", "One item not finished", "%1 items not finished", missing);
    }
    if (record->isRetried()) {
        text = text.isEmpty() ? i18nc("@info", "Retried") : i18nc("@info %1 is a result", "%1 (retried)", text);
    }
    return text;
}

void runRetry(const OperationRecord::Retry &retry, QWidget *window)
{
    FileOperations::retry(retry, window);
}
}

OperationsDialog::OperationsDialog(OperationHistory *history, QWidget *parent)
    : QDialog(parent)
    , m_history(history)
    , m_list(new QTreeWidget(this))
    , m_status(new QLabel(this))
    , m_cancel(new QPushButton(QIcon::fromTheme(QStringLiteral("process-stop")), i18nc("@action:button", "Cancel Operation"), this))
    , m_details(new QPushButton(i18nc("@action:button", "Details…"), this))
    , m_copy(new QPushButton(QIcon::fromTheme(QStringLiteral("edit-copy")), i18nc("@action:button", "Copy Report"), this))
    , m_retry(new QPushButton(QIcon::fromTheme(QStringLiteral("view-refresh")), i18nc("@action:button", "Retry Failed"), this))
    , m_retryAsAdministrator(new QPushButton(QIcon::fromTheme(QStringLiteral("system-switch-user")), i18nc("@action:button", "Retry as Administrator"), this))
    , m_clear(new QPushButton(QIcon::fromTheme(QStringLiteral("edit-clear-history")), i18nc("@action:button", "Clear Finished"), this))
    , m_retryHandler(&runRetry)
{
    setObjectName(QStringLiteral("operationsDialog"));
    setWindowTitle(i18nc("@title:window", "Operations"));
    resize(950, 450);
    auto *layout = new QVBoxLayout(this);
    auto *description = new QLabel(i18nc("@info",
                                         "Copy, move, paste, drag-and-drop, trash and delete operations of this session. Plasma still shows their "
                                         "progress and results, and the list is not kept after Plasma Opus quits."),
                                   this);
    description->setWordWrap(true);
    layout->addWidget(description);
    m_list->setObjectName(QStringLiteral("operationsList"));
    m_list->setRootIsDecorated(false);
    m_list->setHeaderLabels({i18nc("@title:column", "Operation"),
                             i18nc("@title:column", "Status"),
                             i18nc("@title:column", "Progress"),
                             i18nc("@title:column", "Started"),
                             i18nc("@title:column", "Result")});
    m_list->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_list->header()->setSectionResizeMode(4, QHeaderView::Stretch);
    layout->addWidget(m_list);
    m_status->setObjectName(QStringLiteral("operationsStatus"));
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);
    layout->addWidget(m_status);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    m_cancel->setObjectName(QStringLiteral("operationsCancel"));
    m_details->setObjectName(QStringLiteral("operationsDetails"));
    m_copy->setObjectName(QStringLiteral("operationsCopyReport"));
    m_retry->setObjectName(QStringLiteral("operationsRetry"));
    m_clear->setObjectName(QStringLiteral("operationsClear"));
    m_retry->setToolTip(i18nc("@info:tooltip", "Run the operation again for the items that failed or were skipped and still exist"));
    m_retryAsAdministrator->setObjectName(QStringLiteral("operationsRetryAsAdministrator"));
    m_retryAsAdministrator->setToolTip(
        i18nc("@info:tooltip", "Run the operation again with administrator rights, after Plasma asks you to authenticate with your password or fingerprint"));
    for (QPushButton *button : {m_cancel, m_details, m_copy, m_retry, m_retryAsAdministrator, m_clear}) {
        buttons->addButton(button, QDialogButtonBox::ActionRole);
    }
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
    layout->addWidget(buttons);
    connect(m_history, &OperationHistory::changed, this, &OperationsDialog::refresh);
    connect(m_list, &QTreeWidget::itemSelectionChanged, this, &OperationsDialog::updateButtons);
    connect(m_list, &QTreeWidget::itemActivated, this, &OperationsDialog::showDetails);
    connect(m_cancel, &QPushButton::clicked, this, &OperationsDialog::cancelSelected);
    connect(m_details, &QPushButton::clicked, this, &OperationsDialog::showDetails);
    connect(m_copy, &QPushButton::clicked, this, &OperationsDialog::copyReport);
    connect(m_retry, &QPushButton::clicked, this, &OperationsDialog::retrySelected);
    connect(m_retryAsAdministrator, &QPushButton::clicked, this, &OperationsDialog::retrySelectedAsAdministrator);
    connect(m_clear, &QPushButton::clicked, m_history, &OperationHistory::clearFinished);
    refresh();
}

void OperationsDialog::setRetryHandler(RetryHandler handler)
{
    m_retryHandler = std::move(handler);
}

OperationRecord *OperationsDialog::selected() const
{
    const auto *item = m_list->currentItem();
    auto *record = item ? qobject_cast<OperationRecord *>(item->data(0, Qt::UserRole).value<QObject *>()) : nullptr;
    return m_history->records().contains(record) ? record : nullptr;
}

void OperationsDialog::refresh()
{
    OperationRecord *previous = selected();
    const QSignalBlocker blocker(m_list);
    m_list->clear();
    const auto records = m_history->records();
    for (OperationRecord *record : records) {
        auto *item = new QTreeWidgetItem(m_list,
                                         {record->description(),
                                          OperationRecord::stateText(record->state()),
                                          i18nc("@info:progress", "%1%", record->percent()),
                                          QLocale().toString(record->startedAt().time(), QLocale::ShortFormat),
                                          resultText(record)});
        item->setData(0, Qt::UserRole, QVariant::fromValue(static_cast<QObject *>(record)));
        item->setToolTip(0, record->description());
        item->setToolTip(3, QLocale().toString(record->startedAt(), QLocale::LongFormat));
        item->setToolTip(4, resultText(record));
        if (record == previous) {
            m_list->setCurrentItem(item);
        }
    }
    updateButtons();
}

void OperationsDialog::updateButtons()
{
    const OperationRecord *record = selected();
    m_cancel->setEnabled(record && record->canCancel());
    m_details->setEnabled(record);
    m_copy->setEnabled(record);
    m_retry->setEnabled(record && record->canRetry());
    // Only operations that failed for want of rights, and only when kio-admin is installed.
    m_retryAsAdministrator->setVisible(AdministratorRetry::shared()->isAvailable());
    m_retryAsAdministrator->setEnabled(AdministratorRetry::shared()->canRetry(record));
    const auto records = m_history->records();
    m_clear->setEnabled(std::any_of(records.cbegin(), records.cend(), [](const OperationRecord *entry) {
        return entry->isFinished();
    }));
}

void OperationsDialog::cancelSelected()
{
    OperationRecord *record = selected();
    // Stopping a KIO job doesn't roll back the items it already finished.
    if (!record
        || !ConfirmPrompt::ask(this,
                               QMessageBox::Warning,
                               i18nc("@title:window", "Stop Operation"),
                               i18nc("@info %1 describes the operation",
                                     "Stop “%1”? Items it already finished stay as they are, and moved, trashed or deleted items aren't "
                                     "restored. A partially transferred item may remain.",
                                     record->description()),
                               KGuiItem(i18nc("@action:button", "Stop Operation"), QStringLiteral("process-stop")))) {
        return;
    }
    // The prompt runs an event loop, so the operation may have finished.
    if (!m_history->records().contains(record) || !record->cancel()) {
        m_status->setText(i18nc("@info", "This operation could not be canceled."));
    }
}

void OperationsDialog::showDetails()
{
    const OperationRecord *record = selected();
    if (!record) {
        return;
    }
    auto *details = new QDialog(this);
    details->setObjectName(QStringLiteral("operationsDetailsDialog"));
    details->setAttribute(Qt::WA_DeleteOnClose);
    details->setWindowTitle(i18nc("@title:window", "Operation Details"));
    details->resize(700, 400);
    auto *layout = new QVBoxLayout(details);
    auto *text = new QPlainTextEdit(record->report(), details);
    text->setObjectName(QStringLiteral("operationsDetailsText"));
    text->setReadOnly(true);
    text->setLineWrapMode(QPlainTextEdit::NoWrap);
    layout->addWidget(text);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, details);
    auto *copy = buttons->addButton(i18nc("@action:button", "Copy Report"), QDialogButtonBox::ActionRole);
    copy->setIcon(QIcon::fromTheme(QStringLiteral("edit-copy")));
    connect(copy, &QPushButton::clicked, details, [text] {
        QGuiApplication::clipboard()->setText(text->toPlainText());
    });
    connect(buttons, &QDialogButtonBox::rejected, details, &QDialog::close);
    layout->addWidget(buttons);
    details->show();
}

void OperationsDialog::copyReport()
{
    if (const OperationRecord *record = selected()) {
        QGuiApplication::clipboard()->setText(record->report());
        m_status->setText(i18nc("@info", "The report was copied to the clipboard."));
    }
}

void OperationsDialog::retrySelected()
{
    OperationRecord *record = selected();
    if (!record || !record->canRetry()) {
        return;
    }
    const auto plan = record->retryPlan();
    qsizetype items = 0;
    QStringList missingFolders;
    for (const OperationRecord::Retry &retry : plan) {
        // KIO would copy a single item onto a missing folder's name.
        if (retry.destination.isValid() && !OperationRecord::localExists(retry.destination)) {
            missingFolders.append(retry.destination.toDisplayString(QUrl::PreferLocalFile));
            continue;
        }
        items += retry.sources.size();
        m_retryHandler(retry, parentWidget() ? parentWidget() : this);
    }
    if (items > 0) {
        record->markRetried();
    }
    if (!missingFolders.isEmpty()) {
        m_status->setText(i18ncp("@info %2 lists folders",
                                 "The destination folder no longer exists, so its items were not retried: %2",
                                 "%1 destination folders no longer exist, so their items were not retried: %2",
                                 missingFolders.size(),
                                 missingFolders.join(QStringLiteral(", "))));
    } else {
        m_status->setText(i18ncp("@info", "Retrying one item.", "Retrying %1 items.", items));
    }
}

void OperationsDialog::retrySelectedAsAdministrator()
{
    OperationRecord *record = selected();
    if (AdministratorRetry::shared()->retry(record, parentWidget() ? parentWidget() : this)) {
        const QString hint = AdministratorRetry::shared()->hint();
        m_status->setText(hint.isEmpty() ? i18nc("@info", "Retrying as an administrator.")
                                         : i18nc("@info %1 says how to authenticate", "Retrying as an administrator. %1", hint));
    }
    updateButtons();
}
