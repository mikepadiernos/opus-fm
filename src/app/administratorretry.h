// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "adminauthentication.h"
#include "operationhistory.h"

#include <QObject>
#include <QPointer>
#include <QSet>

#include <functional>

class QMessageBox;
class QWidget;

/**
 * Retry as Administrator (M41): when a copy, move, deletion or new folder in
 * a local folder fails because access is denied, offers to run it again
 * through kio-admin's admin: worker, which Polkit authorizes. The offer says
 * whether Plasma will accept a fingerprint, as read from fprintd.
 */
class AdministratorRetry : public QObject
{
    Q_OBJECT

public:
    using Runner = std::function<void(const OperationRecord::Retry &retry, QWidget *window)>;

    explicit AdministratorRetry(OperationHistory *history, QObject *parent = nullptr);

    /// The instance that follows the application's file operations, created on first use.
    static AdministratorRetry *shared();

    /// Replaces how retries run, for tests; by default they run as other file operations.
    void setRunner(Runner runner);
    /// Replaces whether kio-admin is installed, for tests.
    void setAvailable(std::function<bool()> available);
    /// Replaces how folders are checked for write access, for tests.
    void setWritable(AdminAuthentication::WritableFunction writable);
    bool isAvailable() const;

    /// Whether @p record failed for want of rights and can run again as an administrator.
    bool canRetry(const OperationRecord *record) const;
    /// Runs the parts of @p record that didn't finish again as an administrator.
    bool retry(OperationRecord *record, QWidget *window = nullptr);

    AdminAuthentication::FingerprintReader *fingerprint();
    /// How Plasma will ask to authenticate, or an empty string when the hint is turned off (M42).
    QString hint() const;
    /// The offer shown last, while it is open.
    QMessageBox *prompt() const;

Q_SIGNALS:
    /// Retrying @p record as an administrator was offered.
    void offered(OperationRecord *record);

private:
    void historyChanged();
    void offer(OperationRecord *record);

    OperationHistory *m_history;
    Runner m_runner;
    std::function<bool()> m_available;
    AdminAuthentication::WritableFunction m_writable;
    AdminAuthentication::FingerprintReader *m_fingerprint;
    QSet<const OperationRecord *> m_finished;
    QPointer<QMessageBox> m_prompt;
};
