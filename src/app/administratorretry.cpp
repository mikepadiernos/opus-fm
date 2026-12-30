// SPDX-License-Identifier: GPL-3.0-or-later

#include "administratorretry.h"

#include "adminmode.h"
#include "fileoperations.h"
#include "settings.h"

#include <KLocalizedString>

#include <QApplication>
#include <QMessageBox>
#include <QPushButton>

using namespace Qt::StringLiterals;

AdministratorRetry::AdministratorRetry(OperationHistory *history, QObject *parent)
    : QObject(parent)
    , m_history(history)
    , m_runner([](const OperationRecord::Retry &retry, QWidget *window) {
        FileOperations::retry(retry, window);
    })
    , m_available(&AdminMode::isAvailable)
    , m_fingerprint(new AdminAuthentication::FingerprintReader(this))
{
    const auto records = m_history->records();
    for (const OperationRecord *record : records) {
        if (record->isFinished()) {
            m_finished.insert(record);
        }
    }
    connect(m_history, &OperationHistory::changed, this, &AdministratorRetry::historyChanged);
}

AdministratorRetry *AdministratorRetry::shared()
{
    static QPointer<AdministratorRetry> retry;
    if (!retry) {
        retry = new AdministratorRetry(FileOperations::operationHistory(), qApp);
        retry->fingerprint()->read();
    }
    return retry;
}

void AdministratorRetry::setRunner(Runner runner)
{
    m_runner = std::move(runner);
}

void AdministratorRetry::setAvailable(std::function<bool()> available)
{
    m_available = std::move(available);
}

void AdministratorRetry::setWritable(AdminAuthentication::WritableFunction writable)
{
    m_writable = std::move(writable);
}

bool AdministratorRetry::isAvailable() const
{
    return m_available && m_available();
}

AdminAuthentication::FingerprintReader *AdministratorRetry::fingerprint()
{
    return m_fingerprint;
}

QMessageBox *AdministratorRetry::prompt() const
{
    return m_prompt;
}

QString AdministratorRetry::hint() const
{
    return Settings::administratorFingerprintHint() ? AdminAuthentication::hintText(m_fingerprint->status()) : QString();
}

bool AdministratorRetry::canRetry(const OperationRecord *record) const
{
    if (!record || record->state() != OperationRecord::State::Failed || record->isRetried() || !AdminAuthentication::deniesAccess(record->errorCode())
        || !AdminAuthentication::needsAdministrator(record->kind(), record->sources(), record->destination(), m_writable) || !isAvailable()) {
        return false;
    }
    const QList<OperationRecord::Retry> plan = record->retryPlan();
    return !plan.isEmpty() && std::all_of(plan.cbegin(), plan.cend(), [](const OperationRecord::Retry &retry) {
        return AdminAuthentication::asAdministrator(retry).has_value();
    });
}

bool AdministratorRetry::retry(OperationRecord *record, QWidget *window)
{
    if (!canRetry(record)) {
        return false;
    }
    const QList<OperationRecord::Retry> plan = record->retryPlan();
    record->markRetried();
    for (const OperationRecord::Retry &retry : plan) {
        m_runner(*AdminAuthentication::asAdministrator(retry), window);
    }
    return true;
}

void AdministratorRetry::historyChanged()
{
    const auto records = m_history->records();
    for (OperationRecord *record : records) {
        if (!record->isFinished() || m_finished.contains(record)) {
            continue;
        }
        m_finished.insert(record);
        if (Settings::offerAdministratorRetry() && canRetry(record)) {
            offer(record);
        }
    }
    // Forget records the history dropped.
    m_finished.removeIf([&records](const OperationRecord *record) {
        return !records.contains(const_cast<OperationRecord *>(record));
    });
}

void AdministratorRetry::offer(OperationRecord *record)
{
    QWidget *parent = QApplication::activeWindow();
    auto *prompt = new QMessageBox(QMessageBox::Warning,
                                   i18nc("@title:window", "Access Denied"),
                                   i18nc("@info %1 is an operation, %2 an error", "%1 failed: %2", record->description(), record->errorText()),
                                   QMessageBox::Close,
                                   parent);
    prompt->setObjectName(u"administratorRetryPrompt"_s);
    prompt->setAttribute(Qt::WA_DeleteOnClose);
    prompt->setTextFormat(Qt::PlainText);
    QString question = i18nc("@info", "Try again as an administrator? Changes made as an administrator can affect the whole system.");
    if (const QString hint = this->hint(); !hint.isEmpty()) {
        question += u' ' + hint;
    }
    prompt->setInformativeText(question);
    QPushButton *retry = prompt->addButton(i18nc("@action:button", "Retry as Administrator"), QMessageBox::AcceptRole);
    retry->setObjectName(u"administratorRetryButton"_s);
    retry->setIcon(QIcon::fromTheme(u"system-switch-user"_s));
    prompt->setDefaultButton(QMessageBox::Close);
    const QPointer<OperationRecord> target(record);
    connect(prompt, &QMessageBox::buttonClicked, this, [this, retry, target, parent](QAbstractButton *button) {
        if (button == retry && target) {
            this->retry(target, parent);
        }
    });
    m_prompt = prompt;
    prompt->open();
    Q_EMIT offered(record);
}
