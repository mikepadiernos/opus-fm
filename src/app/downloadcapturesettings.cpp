// SPDX-License-Identifier: GPL-3.0-or-later

// Preferences › Tools › Downloads › Browsers and Clipboard (M40).

#include "downloadcapturesettings.h"

#include "browserintegration.h"
#include "downloadcapture.h"
#include "downloadcategories.h"
#include "settingsdialog.h"
#include "settingseffect.h"
#include "settingswidgets.h"
#include "symbolicicon.h"

#include <KLocalizedString>

#include <QCheckBox>
#include <QDesktopServices>
#include <QDir>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QUrl>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;
using SettingsWidgets::bound;
using SettingsWidgets::checkBox;
using SettingsWidgets::explainUnavailable;

DownloadCategoryChecks::DownloadCategoryChecks(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QGridLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    const QList<DownloadCategories::Category> categories = DownloadCategories::all();
    for (const DownloadCategories::Category category : categories) {
        auto *check = new QCheckBox(DownloadCategories::name(category), this);
        check->setObjectName(u"downloadCategory_"_s + DownloadCategories::id(category));
        check->setProperty("categoryId", DownloadCategories::id(category));
        connect(check, &QCheckBox::toggled, this, &DownloadCategoryChecks::categoriesChanged);
        layout->addWidget(check, int(m_checks.size()) / 4, int(m_checks.size()) % 4);
        m_checks.append(check);
    }
}

QStringList DownloadCategoryChecks::categories() const
{
    QStringList ids;
    for (const QCheckBox *check : m_checks) {
        if (check->isChecked()) {
            ids.append(check->property("categoryId").toString());
        }
    }
    return ids;
}

void DownloadCategoryChecks::setCategories(const QStringList &categories)
{
    if (categories == this->categories()) {
        return;
    }
    for (QCheckBox *check : std::as_const(m_checks)) {
        const QSignalBlocker blocker(check);
        check->setChecked(categories.contains(check->property("categoryId").toString()));
    }
    Q_EMIT categoriesChanged();
}

SiteListEditor::SiteListEditor(QWidget *parent)
    : QWidget(parent)
    , m_input(new QLineEdit(this))
    , m_list(new QListWidget(this))
    , m_add(new QPushButton(SymbolicIcon::fromTheme(u"list-add"_s), i18nc("@action:button", "Add"), this))
    , m_remove(new QPushButton(SymbolicIcon::fromTheme(u"list-remove"_s), i18nc("@action:button", "Remove"), this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    auto *row = new QHBoxLayout;
    m_input->setObjectName(u"siteListInput"_s);
    m_input->setPlaceholderText(i18nc("@info:placeholder", "example.org"));
    m_input->setAccessibleName(i18nc("@label:textbox", "Site"));
    m_input->setToolTip(i18nc("@info:tooltip", "A site also covers its subdomains, and downloads linked from its pages stay in the browser too."));
    m_add->setObjectName(u"siteListAdd"_s);
    m_remove->setObjectName(u"siteListRemove"_s);
    row->addWidget(m_input, 1);
    row->addWidget(m_add);
    row->addWidget(m_remove);
    layout->addLayout(row);
    m_list->setObjectName(u"siteList"_s);
    m_list->setAccessibleName(i18nc("@label", "Sites"));
    m_list->setMaximumHeight(m_list->fontMetrics().height() * 6);
    layout->addWidget(m_list);
    const auto update = [this] {
        m_add->setEnabled(!DownloadCapture::normalizedSite(m_input->text()).isEmpty());
        m_remove->setEnabled(!m_list->selectedItems().isEmpty());
    };
    connect(m_input, &QLineEdit::textChanged, this, update);
    connect(m_list, &QListWidget::itemSelectionChanged, this, update);
    const auto add = [this] {
        if (addSite(m_input->text())) {
            m_input->clear();
        }
    };
    connect(m_add, &QPushButton::clicked, this, add);
    connect(m_input, &QLineEdit::returnPressed, this, add);
    connect(m_remove, &QPushButton::clicked, this, [this] {
        qDeleteAll(m_list->selectedItems());
        Q_EMIT sitesChanged();
    });
    update();
}

QStringList SiteListEditor::sites() const
{
    QStringList sites;
    for (int row = 0; row < m_list->count(); ++row) {
        sites.append(m_list->item(row)->text());
    }
    return sites;
}

void SiteListEditor::setSites(const QStringList &sites)
{
    if (sites == this->sites()) {
        return;
    }
    m_list->clear();
    m_list->addItems(sites);
    Q_EMIT sitesChanged();
}

bool SiteListEditor::addSite(const QString &text)
{
    const QString site = DownloadCapture::normalizedSite(text);
    if (site.isEmpty() || sites().contains(site)) {
        return false;
    }
    m_list->addItem(site);
    Q_EMIT sitesChanged();
    return true;
}

QGroupBox *SettingsDialog::createBrowserCaptureGroup()
{
    auto *group = new QGroupBox(i18nc("@title:group", "Browsers"));
    group->setObjectName(u"browserCaptureGroup"_s);
    auto *form = new QFormLayout(group);
    auto *takeover = checkBox(u"BrowserTakeover"_s, i18nc("@option:check", "Take over downloads from browsers with the Plasma Opus extension"));
    form->addRow(QString(), takeover);
    auto *categories = bound(new DownloadCategoryChecks, u"BrowserCategories"_s, "categories");
    form->addRow(i18nc("@label", "Take over:"), categories);
    auto *minimum = new QSpinBox;
    minimum->setObjectName(u"kcfg_BrowserMinimumSize"_s);
    minimum->setRange(0, 102400);
    minimum->setSuffix(i18nc("@item:valuesuffix", " MiB"));
    minimum->setSpecialValueText(i18nc("@item:valuesuffix minimum size of 0", "Any size"));
    form->addRow(i18nc("@label:spinbox", "Smallest download:"), minimum);
    auto *sites = bound(new SiteListEditor, u"BrowserExcludedSites"_s, "sites");
    form->addRow(i18nc("@label", "Leave to the browser:"), sites);
    const QString needsTakeover = i18nc("@info:tooltip", "Available when taking over downloads from browsers is on");
    for (QWidget *dependent : {static_cast<QWidget *>(categories), static_cast<QWidget *>(minimum), static_cast<QWidget *>(sites)}) {
        explainUnavailable(dependent, needsTakeover);
        dependent->setEnabled(takeover->isChecked());
        connect(takeover, &QCheckBox::toggled, dependent, &QWidget::setEnabled);
    }

    auto *status = new QLabel;
    status->setObjectName(u"browserIntegrationStatus"_s);
    status->setWordWrap(true);
    status->setTextFormat(Qt::PlainText);
    form->addRow(status);
    auto *buttons = new QHBoxLayout;
    auto *install = new QPushButton(SymbolicIcon::fromTheme(u"run-install"_s), i18nc("@action:button", "Install Browser Integration"));
    install->setObjectName(u"browserIntegrationInstall"_s);
    install->setToolTip(i18nc("@info:tooltip", "Let Firefox, Chrome, Chromium, Brave, Vivaldi and Edge reach Plasma Opus through its extension"));
    SettingsEffect::mark(install, SettingsEffect::Kind::Immediate);
    auto *remove = new QPushButton(SymbolicIcon::fromTheme(u"edit-delete"_s), i18nc("@action:button", "Remove"));
    remove->setObjectName(u"browserIntegrationRemove"_s);
    remove->setToolTip(i18nc("@info:tooltip", "Stop browsers from reaching Plasma Opus"));
    SettingsEffect::mark(remove, SettingsEffect::Kind::Immediate);
    auto *extension = new QPushButton(SymbolicIcon::fromTheme(u"folder-open"_s), i18nc("@action:button", "Open Extension Folder"));
    extension->setObjectName(u"browserIntegrationExtension"_s);
    extension->setToolTip(i18nc("@info:tooltip", "Show the extension to load in your browser, with instructions in its README"));
    SettingsEffect::mark(extension, SettingsEffect::Kind::External, i18nc("@info:tooltip", "the file manager"));
    buttons->addWidget(install);
    buttons->addWidget(remove);
    buttons->addWidget(extension);
    buttons->addStretch();
    form->addRow(buttons);

    const auto refresh = [status, remove, extension] {
        const QString home = QDir::homePath();
        const QString host = BrowserIntegration::hostPath();
        QStringList installed;
        const QList<BrowserIntegration::Browser> browsers = BrowserIntegration::detected(home);
        for (const BrowserIntegration::Browser &browser : browsers) {
            if (BrowserIntegration::isInstalled(browser, home, host)) {
                installed.append(browser.name);
            }
        }
        remove->setEnabled(!installed.isEmpty());
        extension->setEnabled(!BrowserIntegration::extensionFolder().isEmpty());
        if (host.isEmpty()) {
            status->setText(i18nc("@info", "The browser host program isn't installed, so browsers can't reach Plasma Opus."));
        } else if (installed.isEmpty()) {
            status->setText(i18nc("@info", "Browsers can't reach Plasma Opus yet. Install the browser integration, then load the extension in your browser."));
        } else {
            status->setText(i18nc("@info %1 is a list of browsers",
                                  "%1 can reach Plasma Opus. Load the extension in each browser to use it.",
                                  installed.join(i18nc("@info list separator", ", "))));
        }
    };
    connect(install, &QPushButton::clicked, group, [status, refresh] {
        const QString error = BrowserIntegration::install(QDir::homePath(), BrowserIntegration::hostPath());
        refresh();
        if (!error.isEmpty()) {
            status->setText(error);
        }
    });
    connect(remove, &QPushButton::clicked, group, [status, refresh] {
        const QString error = BrowserIntegration::uninstall(QDir::homePath());
        refresh();
        if (!error.isEmpty()) {
            status->setText(error);
        }
    });
    connect(extension, &QPushButton::clicked, group, [] {
        QDesktopServices::openUrl(QUrl::fromLocalFile(BrowserIntegration::extensionFolder()));
    });
    refresh();
    return group;
}

QGroupBox *SettingsDialog::createClipboardCaptureGroup()
{
    auto *group = new QGroupBox(i18nc("@title:group", "Clipboard"));
    group->setObjectName(u"clipboardCaptureGroup"_s);
    auto *layout = new QVBoxLayout(group);
    auto *capture = checkBox(u"ClipboardCapture"_s, i18nc("@option:check", "Offer download links copied in other applications"));
    layout->addWidget(capture);
    const QString needsCapture = i18nc("@info:tooltip", "Available when offering copied download links is on");
    for (QCheckBox *kind : {checkBox(u"ClipboardFiles"_s, i18nc("@option:check", "Addresses of files")),
                            checkBox(u"ClipboardMagnets"_s, i18nc("@option:check", "Magnet links")),
                            checkBox(u"ClipboardStreams"_s, i18nc("@option:check", "HLS and DASH streams")),
                            checkBox(u"ClipboardStart"_s, i18nc("@option:check", "Start downloading them at once instead of asking"))}) {
        kind->setContentsMargins(style()->pixelMetric(QStyle::PM_IndicatorWidth), 0, 0, 0);
        explainUnavailable(kind, needsCapture);
        kind->setEnabled(capture->isChecked());
        connect(capture, &QCheckBox::toggled, kind, &QWidget::setEnabled);
        layout->addWidget(kind);
    }
    return group;
}
