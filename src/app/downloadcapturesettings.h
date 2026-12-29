// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QStringList>
#include <QWidget>

class QCheckBox;
class QLineEdit;
class QListWidget;
class QPushButton;

/// Chooses download categories (M40), saved as their ids.
class DownloadCategoryChecks : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QStringList categories READ categories WRITE setCategories NOTIFY categoriesChanged USER true)

public:
    explicit DownloadCategoryChecks(QWidget *parent = nullptr);
    QStringList categories() const;
    void setCategories(const QStringList &categories);

Q_SIGNALS:
    void categoriesChanged();

private:
    QList<QCheckBox *> m_checks;
};

/// Edits a list of site names, such as example.org (M40).
class SiteListEditor : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QStringList sites READ sites WRITE setSites NOTIFY sitesChanged USER true)

public:
    explicit SiteListEditor(QWidget *parent = nullptr);
    QStringList sites() const;
    void setSites(const QStringList &sites);
    /// Adds a site unless it is already listed or isn't a site name.
    bool addSite(const QString &text);

Q_SIGNALS:
    void sitesChanged();

private:
    QLineEdit *m_input;
    QListWidget *m_list;
    QPushButton *m_add;
    QPushButton *m_remove;
};
