// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "downloadcategories.h"

#include <QMap>
#include <QStringList>
#include <QUrl>
#include <QWidget>

class KUrlRequester;
class QLineEdit;
class QPushButton;
class QTreeWidget;

/// Chooses a folder for each download category (M44), saved as category=address entries.
class DownloadTypeFolderEditor : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QStringList folders READ folders WRITE setFolders NOTIFY foldersChanged USER true)

public:
    explicit DownloadTypeFolderEditor(QWidget *parent = nullptr);
    QStringList folders() const;
    void setFolders(const QStringList &entries);
    /// The field for @p category, for tests.
    KUrlRequester *requester(DownloadCategories::Category category) const;

Q_SIGNALS:
    void foldersChanged();

private:
    QMap<DownloadCategories::Category, KUrlRequester *> m_requesters;
};

/// Edits the rules that choose a folder by MIME type or file name pattern (M44), saved as pattern=address entries.
class DownloadTypeRuleEditor : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QStringList rules READ rules WRITE setRules NOTIFY rulesChanged USER true)

public:
    explicit DownloadTypeRuleEditor(QWidget *parent = nullptr);
    QStringList rules() const;
    void setRules(const QStringList &entries);
    /// Adds a rule at the end unless the pattern or folder isn't usable or the pattern is already listed.
    bool addRule(const QString &pattern, const QUrl &folder);

Q_SIGNALS:
    void rulesChanged();

private:
    void updateButtons();
    void moveCurrent(int offset);

    QTreeWidget *m_list;
    QLineEdit *m_pattern;
    KUrlRequester *m_folder;
    QPushButton *m_add;
    QPushButton *m_remove;
    QPushButton *m_up;
    QPushButton *m_down;
};
