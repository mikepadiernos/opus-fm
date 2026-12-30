// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "operationhistory.h"

#include <QDialog>

#include <functional>

class QLabel;
class QPushButton;
class QTreeWidget;

/// Tools › Operations…: the file operations of the current session, with
/// Cancel, Details, Copy Report, Retry Failed and Clear Finished.
class OperationsDialog : public QDialog
{
    Q_OBJECT

public:
    using RetryHandler = std::function<void(const OperationRecord::Retry &retry, QWidget *window)>;

    explicit OperationsDialog(OperationHistory *history, QWidget *parent = nullptr);
    /// Replaces how Retry Failed runs an operation again; by default it uses
    /// the same file operations as the rest of the application.
    void setRetryHandler(RetryHandler handler);
    OperationRecord *selected() const;

private:
    void refresh();
    void updateButtons();
    void cancelSelected();
    void showDetails();
    void copyReport();
    void retrySelected();
    void retrySelectedAsAdministrator();

    OperationHistory *m_history;
    QTreeWidget *m_list;
    QLabel *m_status;
    QPushButton *m_cancel;
    QPushButton *m_details;
    QPushButton *m_copy;
    QPushButton *m_retry;
    QPushButton *m_retryAsAdministrator;
    QPushButton *m_clear;
    RetryHandler m_retryHandler;
};
