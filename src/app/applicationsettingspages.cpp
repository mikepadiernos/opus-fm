// SPDX-License-Identifier: GPL-3.0-or-later

// SettingsDialog: the Applications integration pages: terminal, editor, office, media, ebooks and fonts, packages and mail.

#include "settingsdialog.h"

#include "appimagemanager.h"
#include "apppackages.h"
#include "atuin.h"
#include "documentformats.h"
#include "editorproviders.h"
#include "favoritesmodel.h"
#include "fileencryption.h"
#include "integrationsettingshelpers.h"
#include "mailhandoff.h"
#include "mailmessage.h"
#include "mediabackend.h"
#include "officeapps.h"
#include "runnermatches.h"
#include "settings.h"
#include "settingseffect.h"
#include "settingswidgets.h"
#include "statusreader.h"
#include "terminalproviders.h"
#include "vaultsettings.h"
#include "workspacelocations.h"
#include "workspacevaultsettings.h"

#ifdef OPUSFM_HAVE_MPV
#include "mpvvideowidget.h"
#endif

#include <KApplicationTrader>
#include <KLocalizedString>
#include <KParts/PartLoader>
#include <KPluginMetaData>
#include <KSandbox>
#include <KService>
#include <KSharedConfig>
#include <KUrlRequester>

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>

namespace
{
using IntegrationSettings::actionButton;
using IntegrationSettings::buttonRow;
using IntegrationSettings::messageWidget;
using IntegrationSettings::openSettingsModule;
using IntegrationSettings::PathCheckDelay;
using IntegrationSettings::StatusGroup;
using IntegrationSettings::statusLabel;
using SettingsWidgets::bound;
using SettingsWidgets::checkBox;
using SettingsWidgets::comboBox;
using SettingsWidgets::explainUnavailable;

/// The desktop entry that opens AppImages for other applications (M35).
const QString AppImageDesktopName = QStringLiteral("org.kde.opusfilemanager.appimage");
}

QWidget *SettingsDialog::createTerminalIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("terminalIntegrationPage"));
    auto *layout = new QVBoxLayout(page);
    QGroupBox *providers = createTerminalProviderGroup();
    layout->addWidget(providers);
    layout->addWidget(createAtuinHistoryGroup(providers->findChild<QComboBox *>(QStringLiteral("kcfg_EmbeddedTerminal"))));
    layout->addStretch();
    return page;
}

QGroupBox *SettingsDialog::createTerminalProviderGroup()
{
    using TerminalProviders::Provider;
    auto *group = new StatusGroup(i18nc("@title:group", "Provider"));
    group->setObjectName(QStringLiteral("terminalProviderGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *form = new QFormLayout;
    // The choices of both settings follow the provider lists.
    QStringList separateNames;
    for (const Provider provider : TerminalProviders::separateProviders()) {
        separateNames.append(TerminalProviders::name(provider));
    }
    auto *separate = comboBox(QStringLiteral("SeparateTerminal"), separateNames);
    separate->setToolTip(i18nc("@info:tooltip", "The terminal application that Open Terminal Here opens the active folder in"));
    form->addRow(i18nc("@label:listbox", "Separate terminal:"), separate);
    QStringList embeddedNames;
    for (const Provider provider : TerminalProviders::embeddedProviders()) {
        embeddedNames.append(TerminalProviders::name(provider));
    }
    auto *embedded = comboBox(QStringLiteral("EmbeddedTerminal"), embeddedNames);
    embedded->setToolTip(i18nc("@info:tooltip", "The terminal component that new sessions in the terminal panel load"));
    form->addRow(i18nc("@label:listbox", "Embedded terminal:"), embedded);
    layout->addLayout(form);
    auto *status = statusLabel(QStringLiteral("terminalProviderStatus"));
    layout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "Open Terminal Here, on the toolbar and in the folder context menus, uses the separate terminal; "
                                  "Tools › Open Terminal With still offers every terminal. Sessions already open in the terminal "
                                  "panel keep their component. The panel's placement and folder following are under Tools › "
                                  "Embedded Terminal."));
    note->setWordWrap(true);
    layout->addWidget(note);
    auto *placement = actionButton(QStringLiteral("showEmbeddedTerminalSettings"), i18nc("@action:button", "Embedded Terminal Settings…"));
    placement->setIcon(QIcon::fromTheme(QStringLiteral("utilities-terminal")));
    placement->setToolTip(i18nc("@info:tooltip", "Show Tools › Embedded Terminal, with the panel's placement and folder following"));
    layout->addLayout(buttonRow({placement}));

    // Marks the terminals that are not installed, and reports a chosen one.
    const auto refresh = [separate, embedded, status] {
        const auto mark = [](QComboBox *combo, const QList<Provider> &providers, const std::function<QString(Provider)> &reasonOf) {
            for (int index = 0; index < providers.size() && index < combo->count(); ++index) {
                const Provider provider = providers.at(index);
                const QString reason = reasonOf(provider);
                combo->setItemText(index,
                                   reason.isEmpty()
                                       ? TerminalProviders::name(provider)
                                       : i18nc("@item:inlistbox %1 is a terminal application", "%1 (not installed)", TerminalProviders::name(provider)));
                combo->setItemIcon(index, QIcon::fromTheme(TerminalProviders::iconName(provider)));
                combo->setItemData(index, reason.isEmpty() ? QVariant() : QVariant(reason), Qt::ToolTipRole);
            }
        };
        const QList<Provider> separateProviders = TerminalProviders::separateProviders();
        const QList<Provider> embeddedProviders = TerminalProviders::embeddedProviders();
        mark(separate, separateProviders, &TerminalProviders::unavailableReason);
        mark(embedded, embeddedProviders, &TerminalProviders::partUnavailableReason);
        const Provider separateChoice = separateProviders.value(separate->currentIndex(), Provider::SystemDefault);
        const Provider embeddedChoice = embeddedProviders.value(embedded->currentIndex(), Provider::Konsole);
        QStringList lines;
        if (const QString reason = TerminalProviders::unavailableReason(separateChoice); !reason.isEmpty()) {
            lines.append(reason + QLatin1Char(' ') + i18nc("@info", "Open Terminal Here reports this instead of opening a terminal."));
        }
        if (const QString reason = TerminalProviders::partUnavailableReason(embeddedChoice); !reason.isEmpty()) {
            lines.append(reason + QLatin1Char(' ') + i18nc("@info", "The terminal panel says so instead of loading another component."));
        }
        if (lines.isEmpty()) {
            lines.append(i18nc("@info %1 and %2 are terminal applications",
                               "Open Terminal Here opens %1, and new terminal panel sessions load the %2 component.",
                               TerminalProviders::name(separateChoice),
                               TerminalProviders::name(embeddedChoice)));
        }
        status->setText(lines.join(QLatin1Char('\n')));
    };
    group->refresh = refresh;
    connect(separate, &QComboBox::currentIndexChanged, group, refresh);
    connect(embedded, &QComboBox::currentIndexChanged, group, refresh);
    refresh();
    connect(placement, &QPushButton::clicked, group, [this] {
        setCurrentPage(m_toolsPage);
        m_toolsTabs->setCurrentWidget(findChild<QWidget *>(QStringLiteral("terminalSettingsPage")));
    });
    return group;
}

QGroupBox *SettingsDialog::createAtuinHistoryGroup(QComboBox *embedded)
{
    auto *group = new StatusGroup(i18nc("@title:group", "Atuin"));
    group->setObjectName(QStringLiteral("atuinHistoryGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *enabled = checkBox(QStringLiteral("AtuinHistory"), i18nc("@option:check", "Offer Search Command History with Atuin"));
    enabled->setToolTip(i18nc("@info:tooltip", "Shows Search Command History with Atuin in the Tools menu and the terminal panel's menu"));
    layout->addWidget(enabled);
    auto *form = new QFormLayout;
    auto *session = comboBox(QStringLiteral("AtuinSession"),
                             {i18nc("@item:inlistbox", "The current session"),
                              i18nc("@item:inlistbox", "The current session, or a new one when it is busy"),
                              i18nc("@item:inlistbox", "A new session")});
    session->setToolTip(i18nc("@info:tooltip",
                              "The embedded terminal session that Atuin's search is typed into. A busy session is running a program "
                              "rather than waiting at the shell prompt."));
    form->addRow(i18nc("@label:listbox", "Search in:"), session);
    layout->addLayout(form);
    auto *status = statusLabel(QStringLiteral("atuinHistoryStatus"));
    layout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "The search runs in the embedded terminal, with the Konsole or Kwi component chosen above. Plasma "
                                  "Opus never reads Atuin's history or changes its history, sync or shell settings."));
    note->setWordWrap(true);
    layout->addWidget(note);

    explainUnavailable(session, i18nc("@info:tooltip", "Available when Offer Search Command History with Atuin is on"));
    const auto refresh = [enabled, session, status, embedded] {
        session->setEnabled(enabled->isChecked());
        if (!enabled->isChecked()) {
            status->setText(i18nc("@info", "Search Command History with Atuin is hidden."));
            return;
        }
        QStringList lines;
        if (const QString reason = Atuin::unavailableReason(); !reason.isEmpty()) {
            lines.append(reason);
        }
        const QList<TerminalProviders::Provider> providers = TerminalProviders::embeddedProviders();
        const TerminalProviders::Provider provider = providers.value(embedded ? embedded->currentIndex() : 0, TerminalProviders::Provider::Konsole);
        if (const QString reason = TerminalProviders::partUnavailableReason(provider); !reason.isEmpty()) {
            lines.append(reason);
        }
        if (lines.isEmpty()) {
            lines.append(i18nc("@info %1 is a file path", "Atuin is installed and has command history at %1.", Atuin::databasePath()));
        }
        status->setText(lines.join(QLatin1Char('\n')));
    };
    group->refresh = refresh;
    connect(enabled, &QCheckBox::toggled, group, refresh);
    if (embedded) {
        connect(embedded, &QComboBox::currentIndexChanged, group, refresh);
    }
    refresh();
    return group;
}

QWidget *SettingsDialog::createEditorIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("editorIntegrationPage"));
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(createEditorProviderGroup());
    layout->addWidget(createEditorMarkdownGroup());
    layout->addWidget(createEditorWorkspaceVaultGroup());
    layout->addWidget(createEditorPreviewGroup());
    layout->addStretch();
    return page;
}

QGroupBox *SettingsDialog::createEditorProviderGroup()
{
    using EditorProviders::Editor;
    auto *group = new StatusGroup(i18nc("@title:group", "Provider"));
    group->setObjectName(QStringLiteral("editorProviderGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *form = new QFormLayout;
    // The choices follow the built-in editor, then EditorProviders::editors().
    const QList<Editor> editors = EditorProviders::editors();
    QStringList names{i18nc("@item:inlistbox", "Built-in editor")};
    for (const Editor editor : editors) {
        names.append(EditorProviders::name(editor));
    }
    auto *provider = comboBox(QStringLiteral("TextEditorProvider"), names);
    provider->setToolTip(i18nc("@info:tooltip", "The editor that Edit opens text files in"));
    form->addRow(i18nc("@label:listbox", "Text editor:"), provider);
    auto *session =
        comboBox(QStringLiteral("TerminalEditorSession"), {i18nc("@item:inlistbox", "Embedded terminal"), i18nc("@item:inlistbox", "Separate terminal")});
    session->setToolTip(i18nc("@info:tooltip",
                              "Where Neovim, Rune, micro and nano run, from Edit and from Tools › Edit With: a session in the terminal panel, "
                              "or a window of the terminal application chosen in System Settings"));
    form->addRow(i18nc("@label:listbox", "Terminal editors run in:"), session);
    layout->addLayout(form);
    auto *status = statusLabel(QStringLiteral("editorProviderStatus"));
    layout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "Edit, with F4 or from the context menus, opens text files in this editor; office documents, images and "
                                  "audio keep their own edit tools. Tools › Edit With still offers every editor. Terminal editors open only "
                                  "local files."));
    note->setWordWrap(true);
    layout->addWidget(note);
    auto *builtIn = actionButton(QStringLiteral("showBuiltInEditorSettings"), i18nc("@action:button", "Built-in Editor Settings…"));
    builtIn->setIcon(QIcon::fromTheme(QStringLiteral("view-pim-notes")));
    builtIn->setToolTip(i18nc("@info:tooltip", "Show Editor › Editor, with the built-in editor's placement, font, drafts and Markdown mode"));
    layout->addLayout(buttonRow({builtIn}));

    // Marks the editors that are not installed, and reports the chosen one.
    const auto refresh = [this, editors, provider, session, status] {
        provider->setItemIcon(0, QIcon::fromTheme(QStringLiteral("view-pim-notes")));
        for (int index = 0; index < editors.size() && index + 1 < provider->count(); ++index) {
            const Editor editor = editors.at(index);
            const QString reason = EditorProviders::unavailableReason(editor);
            provider->setItemText(index + 1,
                                  reason.isEmpty() ? EditorProviders::name(editor)
                                                   : i18nc("@item:inlistbox %1 is a text editor", "%1 (not installed)", EditorProviders::name(editor)));
            provider->setItemIcon(index + 1, QIcon::fromTheme(EditorProviders::iconName(editor)));
            provider->setItemData(index + 1, reason.isEmpty() ? QVariant() : QVariant(reason), Qt::ToolTipRole);
        }
        const std::optional<Editor> chosen = provider->currentIndex() > 0 ? std::optional<Editor>(editors.value(provider->currentIndex() - 1)) : std::nullopt;
        const bool separate = session->currentIndex() == Settings::EnumTerminalEditorSession::Separate;
        if (!chosen) {
            status->setText(i18nc("@info", "Edit opens text files in the built-in editor."));
            return;
        }
        const QString name = EditorProviders::name(*chosen);
        if (const QString reason = EditorProviders::unavailableReason(*chosen); !reason.isEmpty()) {
            status->setText(reason + QLatin1Char(' ') + i18nc("@info", "Edit reports this instead of opening another editor."));
            return;
        }
        if (!EditorProviders::runsInTerminal(*chosen)) {
            status->setText(i18nc("@info %1 is a text editor", "Edit opens text files in %1.", name));
            return;
        }
        if (separate) {
            status->setText(i18nc("@info %1 is a text editor", "Edit opens text files with %1 in a separate terminal window.", name));
            return;
        }
        // The Terminal tab's choice, when the dialog has it, or else the saved one.
        const auto *embedded = findChild<QComboBox *>(QStringLiteral("kcfg_EmbeddedTerminal"));
        const QList<TerminalProviders::Provider> embeddedProviders = TerminalProviders::embeddedProviders();
        const TerminalProviders::Provider component =
            embeddedProviders.value(embedded ? embedded->currentIndex() : static_cast<int>(Settings::embeddedTerminal()), TerminalProviders::Provider::Konsole);
        if (const QString reason = TerminalProviders::partUnavailableReason(component); !reason.isEmpty()) {
            status->setText(reason + QLatin1Char(' ')
                            + i18nc("@info %1 is a text editor", "%1 can't open in the embedded terminal; choose a separate terminal instead.", name));
            return;
        }
        status->setText(i18nc("@info %1 is a text editor", "Edit opens text files with %1 in the embedded terminal.", name));
    };
    group->refresh = refresh;
    connect(provider, &QComboBox::currentIndexChanged, group, refresh);
    connect(session, &QComboBox::currentIndexChanged, group, refresh);
    refresh();
    connect(builtIn, &QPushButton::clicked, this, &SettingsDialog::showBuiltInEditorSettings);
    return group;
}

QGroupBox *SettingsDialog::createEditorMarkdownGroup()
{
    auto *group = new StatusGroup(i18nc("@title:group", "Markdown"));
    group->setObjectName(QStringLiteral("editorMarkdownGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *form = new QFormLayout;
    auto *vault = new KUrlRequester;
    vault->setObjectName(QStringLiteral("kcfg_EditorVaultFolder"));
    vault->setMode(KFile::Directory | KFile::ExistingOnly | KFile::LocalOnly);
    vault->setPlaceholderText(i18nc("@info:placeholder", "No vault"));
    vault->setToolTip(
        i18nc("@info:tooltip", "The local folder of Markdown notes that wiki links, backlinks and tags use; the editor's Vault menu chooses the same folder"));
    form->addRow(i18nc("@label:chooser", "Vault folder:"), vault);
    auto *dialect = comboBox(QStringLiteral("EditorMarkdownDialect"), {i18nc("@item:inlistbox", "GitHub Markdown"), i18nc("@item:inlistbox", "CommonMark")});
    dialect->setToolTip(i18nc("@info:tooltip", "The dialect that the Markdown preview renders; the editor can switch it for the open document"));
    form->addRow(i18nc("@label:listbox", "Preview dialect:"), dialect);
    layout->addLayout(form);
    layout->addWidget(checkBox(QStringLiteral("EditorMarkdownPreviewOnOpen"), i18nc("@option:check", "Show the preview when a Markdown file opens")));
    auto *wikiLinks = checkBox(QStringLiteral("EditorWikiLinks"), i18nc("@option:check", "Follow wiki links to the vault notes they name"));
    wikiLinks->setToolTip(i18nc("@info:tooltip", "When this is off, the preview shows wiki links as they are written"));
    layout->addWidget(wikiLinks);
    auto *panelLabel = new QLabel(i18nc("@label", "The vault panel lists:"));
    layout->addWidget(panelLabel);
    auto *lists = new QHBoxLayout;
    lists->addWidget(checkBox(QStringLiteral("EditorVaultBacklinks"), i18nc("@option:check", "Backlinks")));
    lists->addWidget(checkBox(QStringLiteral("EditorVaultLinks"), i18nc("@option:check", "Links")));
    lists->addWidget(checkBox(QStringLiteral("EditorVaultTags"), i18nc("@option:check", "Tags")));
    lists->addStretch();
    layout->addLayout(lists);
    auto *status = statusLabel(QStringLiteral("editorMarkdownStatus"));
    layout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "These settings apply to the built-in editor. Markdown opens in the source or visual mode chosen under "
                                  "Editor › Editor; visual editing asks before it rewrites Markdown, first keeps a draft of the source, and "
                                  "changes the file only when you save."));
    note->setWordWrap(true);
    layout->addWidget(note);
    auto *builtIn = actionButton(QStringLiteral("showMarkdownModeSettings"), i18nc("@action:button", "Markdown Mode and Drafts…"));
    builtIn->setIcon(QIcon::fromTheme(QStringLiteral("view-pim-notes")));
    builtIn->setToolTip(i18nc("@info:tooltip", "Show Editor › Editor, with the default Markdown mode and the draft settings"));
    layout->addLayout(buttonRow({builtIn}));

    // Reports whether the vault folder can be read. A folder on a slow or unreachable drive can take
    // long to answer, so it is checked off the GUI thread once typing pauses (#399).
    auto *reader = new StatusReader(group);
    reader->setDelay(PathCheckDelay);
    auto checked = std::make_shared<QString>();
    const auto refresh = [vault, status, reader, checked] {
        const QUrl url = vault->url();
        if (url.isEmpty()) {
            reader->cancel();
            checked->clear();
            status->setText(i18nc("@info", "No vault folder is chosen, so wiki links, backlinks and tags are off. A workspace can still use its own vault."));
            return;
        }
        if (!url.isLocalFile()) {
            reader->cancel();
            checked->clear();
            status->setText(i18nc("@info", "The vault folder must be a local folder."));
            return;
        }
        const QString root = QDir::cleanPath(url.toLocalFile());
        // Checking the same folder again, as showing the group does, keeps its last result meanwhile.
        if (root != *checked) {
            status->setText(i18nc("@info %1 is a folder path", "Checking the vault folder %1…", root));
        }
        reader->read(
            [root] {
                return VaultSettings::unavailableReason(root);
            },
            [status, root, checked](const QString &reason) {
                *checked = root;
                if (!reason.isEmpty()) {
                    status->setText(reason + QLatin1Char(' ') + i18nc("@info", "The editor reports this and reads the folder again when it can."));
                    return;
                }
                status->setText(i18nc("@info %1 is a folder path", "Wiki links, backlinks and tags use the Markdown notes in %1.", root));
            });
    };
    group->refresh = refresh;
    connect(vault, &KUrlRequester::textChanged, group, refresh);
    refresh();
    connect(builtIn, &QPushButton::clicked, this, &SettingsDialog::showBuiltInEditorSettings);
    return group;
}

QGroupBox *SettingsDialog::createEditorWorkspaceVaultGroup()
{
    // The main window's saved locations, which follow its Favorites and Places as they change.
    WorkspaceLocations *locations = parentWidget() ? parentWidget()->findChild<WorkspaceLocations *>(QString(), Qt::FindDirectChildrenOnly) : nullptr;
    if (!locations && m_places) {
        auto *favorites = new FavoritesModel(KSharedConfig::openConfig()->group(QStringLiteral("Favorites")), this);
        locations = new WorkspaceLocations(favorites, m_places, this);
    }
    m_workspaceVaultSettings = new WorkspaceVaultSettings(locations);
    connect(m_workspaceVaultSettings, &WorkspaceVaultSettings::changed, this, &SettingsDialog::editorChanged);
    connect(m_workspaceVaultSettings, &WorkspaceVaultSettings::manageWorkspacesRequested, this, &SettingsDialog::manageWorkspacesRequested);
    return m_workspaceVaultSettings;
}

QGroupBox *SettingsDialog::createEditorPreviewGroup()
{
    auto *group = new QGroupBox(i18nc("@title:group", "Preview Editing"));
    group->setObjectName(QStringLiteral("editorPreviewGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *offer = checkBox(QStringLiteral("PreviewEditing"), i18nc("@option:check", "Offer Edit in text previews"));
    offer->setToolTip(i18nc("@info:tooltip", "Show Edit in the preview panel, which edits the whole file in place with the built-in editor"));
    layout->addWidget(offer);
    auto *doubleClick = checkBox(QStringLiteral("PreviewEditOnDoubleClick"), i18nc("@option:check", "Start editing when the preview is double-clicked"));
    doubleClick->setToolTip(i18nc("@info:tooltip", "When this is off, double-clicking the preview selects a word"));
    layout->addWidget(doubleClick);
    auto *returnAfterSave = checkBox(QStringLiteral("PreviewReturnAfterSave"), i18nc("@option:check", "Return to the preview after saving"));
    returnAfterSave->setToolTip(i18nc("@info:tooltip", "When this is off, the file stays open for editing until Close Editor"));
    layout->addWidget(returnAfterSave);
    auto *note = new QLabel(i18nc("@info",
                                  "Editing in the preview always uses the built-in editor, with its drafts and Markdown settings, whichever editor "
                                  "is chosen above. Turning it off leaves a file already being edited open until it is closed."));
    note->setWordWrap(true);
    layout->addWidget(note);
    explainUnavailable(doubleClick, i18nc("@info:tooltip", "Available when Offer Edit in text previews is on"));
    explainUnavailable(returnAfterSave, i18nc("@info:tooltip", "Available when Offer Edit in text previews is on"));
    const auto update = [offer, doubleClick, returnAfterSave] {
        doubleClick->setEnabled(offer->isChecked());
        returnAfterSave->setEnabled(offer->isChecked());
    };
    connect(offer, &QCheckBox::toggled, group, update);
    update();
    return group;
}

void SettingsDialog::showBuiltInEditorSettings()
{
    setCurrentPage(m_editorPage);
    m_editorTabs->setCurrentWidget(findChild<QWidget *>(QStringLiteral("editorSettingsPage")));
}

QWidget *SettingsDialog::createOfficeIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("officeIntegrationPage"));
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(createOfficeEditorGroup());
    layout->addWidget(createOfficePreviewGroup());
    layout->addStretch();
    return page;
}

QGroupBox *SettingsDialog::createOfficeEditorGroup()
{
    using OfficeApps::App;
    using OfficeApps::Kind;
    auto *group = new StatusGroup(i18nc("@title:group", "Editing"));
    group->setObjectName(QStringLiteral("officeEditorGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *form = new QFormLayout;
    // The choices follow Automatic, then OfficeApps::apps().
    const QList<App> apps = OfficeApps::apps();
    QStringList names{i18nc("@item:inlistbox office application", "First installed")};
    for (const App app : apps) {
        names.append(OfficeApps::name(app));
    }
    auto *provider = comboBox(QStringLiteral("OfficeEditor"), names);
    provider->setToolTip(i18nc("@info:tooltip", "The office application that Edit opens documents, spreadsheets and presentations in"));
    form->addRow(i18nc("@label:listbox", "Office application:"), provider);
    layout->addLayout(form);
    auto *status = statusLabel(QStringLiteral("officeEditorStatus"));
    layout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "Edit, with F4 or from the context menus, opens office documents in this application, which saves them and "
                                  "converts their format itself. Open in Office Application still offers every application."));
    note->setWordWrap(true);
    layout->addWidget(note);

    const QList<Kind> kinds{Kind::Document, Kind::Spreadsheet, Kind::Presentation};
    // Whether any of the application's commands is installed; Calligra has one per kind.
    const auto installed = [kinds](App app) {
        return std::any_of(kinds.cbegin(), kinds.cend(), [app](Kind kind) {
            return !OfficeApps::findExecutable(app, kind).isEmpty();
        });
    };
    // Marks the applications that are not installed, and reports the chosen one.
    const auto refresh = [apps, kinds, installed, provider, status] {
        provider->setItemIcon(0, QIcon::fromTheme(QStringLiteral("applications-office")));
        QStringList available;
        for (int index = 0; index < apps.size() && index + 1 < provider->count(); ++index) {
            const App app = apps.at(index);
            const QString reason = OfficeApps::unavailableReason(app, kinds);
            const bool present = installed(app);
            if (present) {
                available.append(OfficeApps::name(app));
            }
            provider->setItemText(index + 1,
                                  present ? OfficeApps::name(app)
                                          : i18nc("@item:inlistbox %1 is an office application", "%1 (not installed)", OfficeApps::name(app)));
            provider->setItemIcon(index + 1, QIcon::fromTheme(OfficeApps::iconName(app)));
            provider->setItemData(index + 1, reason.isEmpty() ? QVariant() : QVariant(reason), Qt::ToolTipRole);
        }
        if (provider->currentIndex() <= 0) {
            status->setText(available.isEmpty() ? i18nc("@info", "No office application is installed, so Edit reports this for office documents.")
                                                : i18nc("@info %1 lists office applications",
                                                        "Edit opens office documents in the first installed application in this list: %1.",
                                                        available.join(QStringLiteral(", "))));
            return;
        }
        const App chosen = apps.value(provider->currentIndex() - 1);
        const QString reason = OfficeApps::unavailableReason(chosen, kinds);
        if (!installed(chosen)) {
            status->setText(reason + QLatin1Char(' ') + i18nc("@info", "Edit reports this instead of opening another application."));
            return;
        }
        status->setText(reason.isEmpty() ? i18nc("@info %1 is an office application", "Edit opens office documents in %1.", OfficeApps::name(chosen))
                                         : i18nc("@info %1 is an office application, %2 why it can't open some documents",
                                                 "Edit opens office documents in %1 where it can. %2",
                                                 OfficeApps::name(chosen),
                                                 reason));
    };
    group->refresh = refresh;
    connect(provider, &QComboBox::currentIndexChanged, group, refresh);
    refresh();
    return group;
}

QGroupBox *SettingsDialog::createOfficePreviewGroup()
{
    auto *group = new StatusGroup(i18nc("@title:group", "Previews"));
    group->setObjectName(QStringLiteral("officePreviewGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *enabled = checkBox(QStringLiteral("OfficePreviews"), i18nc("@option:check", "Preview office documents in the preview panel"));
    enabled->setToolTip(i18nc("@info:tooltip", "When this is off, the preview panel suggests Open in Office Application instead of loading a viewer"));
    layout->addWidget(enabled);
    auto *status = statusLabel(QStringLiteral("officePreviewStatus"));
    layout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "Previews use the installed document viewer part, such as Calligra's, that File Associations ranks first for "
                                  "the document's type. LibreOffice and ONLYOFFICE don't provide one."));
    note->setWordWrap(true);
    layout->addWidget(note);
    auto *associations = actionButton(QStringLiteral("openFileAssociationsSettings"), i18nc("@action:button", "File Associations…"));
    associations->setIcon(QIcon::fromTheme(QStringLiteral("preferences-desktop-filetype-association")));
    associations->setToolTip(i18nc("@info:tooltip", "Open KDE's File Associations settings, which rank the viewers for each file type"));
    layout->addLayout(buttonRow({associations}));
    auto *message = messageWidget(QStringLiteral("officePreviewMessage"));
    layout->addWidget(message);

    // Representative OpenDocument and Microsoft Office types for each kind.
    const QList<std::pair<QString, QStringList>> kinds{
        {i18nc("@item office document kind", "Text documents"),
         {QStringLiteral("application/vnd.oasis.opendocument.text"),
          QStringLiteral("application/vnd.openxmlformats-officedocument.wordprocessingml.document")}},
        {i18nc("@item office document kind", "Spreadsheets"),
         {QStringLiteral("application/vnd.oasis.opendocument.spreadsheet"),
          QStringLiteral("application/vnd.openxmlformats-officedocument.spreadsheetml.sheet")}},
        {i18nc("@item office document kind", "Presentations"),
         {QStringLiteral("application/vnd.oasis.opendocument.presentation"),
          QStringLiteral("application/vnd.openxmlformats-officedocument.presentationml.presentation")}},
    };
    // Reports the viewer part that previews each kind.
    const auto refresh = [kinds, enabled, status] {
        if (!enabled->isChecked()) {
            status->setText(i18nc("@info", "Office document previews are off, so the preview panel suggests Open in Office Application instead."));
            return;
        }
        QStringList lines;
        for (const auto &[kind, mimeTypes] : kinds) {
            QStringList viewers;
            for (const QString &mimeType : mimeTypes) {
                const QList<KPluginMetaData> parts = KParts::PartLoader::partsForMimeType(mimeType);
                if (!parts.isEmpty() && !viewers.contains(parts.first().name())) {
                    viewers.append(parts.first().name());
                }
            }
            lines.append(viewers.isEmpty()
                             ? i18nc("@info %1 is an office document kind", "%1: no viewer is installed.", kind)
                             : i18nc("@info %1 is an office document kind, %2 lists viewers", "%1: %2.", kind, viewers.join(QStringLiteral(", "))));
        }
        status->setText(lines.join(QLatin1Char('\n')));
    };
    // Looking up viewer parts scans the installed plugins, so it waits until the group is shown.
    group->refresh = refresh;
    connect(enabled, &QCheckBox::toggled, group, [group] {
        group->refreshIfShown();
    });
    connect(associations, &QPushButton::clicked, message, [message] {
        openSettingsModule(QStringLiteral("kcm_filetypes"), i18nc("@info", "KDE's File Associations settings are not installed."), message);
    });
    return group;
}

QWidget *SettingsDialog::createMediaIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("mediaIntegrationPage"));
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(createMediaBackendGroup());
    layout->addStretch();
    return page;
}

QGroupBox *SettingsDialog::createMediaBackendGroup()
{
    auto *group = new StatusGroup(i18nc("@title:group", "Playback"));
    group->setObjectName(QStringLiteral("mediaBackendGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *form = new QFormLayout;
    auto *backend = comboBox(QStringLiteral("MediaBackend"),
                             {i18nc("@item:inlistbox playback backend", "Qt Multimedia"), i18nc("@item:inlistbox playback backend", "mpv")});
    if (!MediaBackend::mpvBuilt()) {
        backend->setItemText(Settings::EnumMediaBackend::Mpv, i18nc("@item:inlistbox playback backend", "mpv (not built in)"));
        if (auto *model = qobject_cast<QStandardItemModel *>(backend->model())) {
            model->item(Settings::EnumMediaBackend::Mpv)->setEnabled(false);
            model->item(Settings::EnumMediaBackend::Mpv)->setToolTip(i18nc("@info:tooltip", "This build of Plasma Opus has no mpv support"));
        }
    }
    backend->setToolTip(i18nc("@info:tooltip", "The backend that plays audio and video in the preview panel and gallery"));
    form->addRow(i18nc("@label:listbox", "Audio and video playback:"), backend);
    layout->addLayout(form);
    auto *status = statusLabel(QStringLiteral("mediaBackendStatus"));
    layout->addWidget(status);
    auto *application = statusLabel(QStringLiteral("mpvApplicationStatus"));
    layout->addWidget(application);
    auto *note = new QLabel(i18nc("@info",
                                  "The backend button beside the playback controls changes this setting too. Open with mpv in the context "
                                  "menu opens local audio and video in the mpv application, with its own controls and configuration."));
    note->setWordWrap(true);
    layout->addWidget(note);

    const auto refresh = [backend, status, application] {
        MediaBackend::Capabilities capabilities;
        capabilities.mpvBuilt = MediaBackend::mpvBuilt();
        const auto chosen = backend->currentIndex() == Settings::EnumMediaBackend::Mpv ? MediaBackend::Kind::Mpv : MediaBackend::Kind::QtMultimedia;
#ifdef OPUSFM_HAVE_MPV
        // Creating a test context is only worth it when mpv would draw video.
        capabilities.openGl = chosen == MediaBackend::Kind::Mpv && MpvVideoWidget::openGlAvailable();
#endif
        status->setText(MediaBackend::status(chosen, capabilities));
        application->setText(QStandardPaths::findExecutable(QStringLiteral("mpv")).isEmpty()
                                 ? i18nc("@info", "The mpv application is not installed or is not in PATH, so Open with mpv reports this.")
                                 : i18nc("@info", "Open with mpv opens audio and video in the mpv application."));
    };
    group->refresh = refresh;
    connect(backend, &QComboBox::currentIndexChanged, group, refresh);
    refresh();

    // The backend button saves a new choice while the dialog may be open; show it unless it was changed here.
    auto saved = std::make_shared<int>(Settings::mediaBackend());
    connect(Settings::self(), &Settings::configChanged, backend, [this, backend, saved] {
        const int chosen = Settings::mediaBackend();
        if (backend->currentIndex() == *saved && chosen != *saved) {
            backend->setCurrentIndex(chosen);
            updateButtons();
        }
        *saved = chosen;
    });
    return group;
}

QWidget *SettingsDialog::createEbookFontIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("ebookFontIntegrationPage"));
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(createEbookPreviewGroup());
    layout->addWidget(createFontPreviewGroup());
    layout->addStretch();
    return page;
}

QGroupBox *SettingsDialog::createEbookPreviewGroup()
{
    auto *group = new StatusGroup(i18nc("@title:group", "Document Previews"));
    group->setObjectName(QStringLiteral("ebookPreviewGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *ebooks = checkBox(QStringLiteral("EbookPreviews"), i18nc("@option:check", "Preview ebooks and DjVu documents"));
    ebooks->setToolTip(i18nc("@info:tooltip", "EPUB, MOBI, FictionBook and DjVu files"));
    layout->addWidget(ebooks);
    auto *comics = checkBox(QStringLiteral("ComicPreviews"), i18nc("@option:check", "Preview comic books"));
    comics->setToolTip(i18nc("@info:tooltip", "CBZ, CBR, CB7 and CBT comic book archives"));
    layout->addWidget(comics);
    auto *help = checkBox(QStringLiteral("HelpFilePreviews"), i18nc("@option:check", "Preview help files"));
    help->setToolTip(i18nc("@info:tooltip", "Compiled HTML help (CHM) files"));
    layout->addWidget(help);
    auto *status = statusLabel(QStringLiteral("ebookPreviewStatus"));
    layout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "Previews use the installed document viewer part, such as Okular's, that File Associations ranks first for "
                                  "the file's type. When previews of a format are off, the preview panel shows a message instead, and doesn't "
                                  "download such files from remote folders."));
    note->setWordWrap(true);
    layout->addWidget(note);
    auto *associations = actionButton(QStringLiteral("openEbookFileAssociationsSettings"), i18nc("@action:button", "File Associations…"));
    associations->setIcon(QIcon::fromTheme(QStringLiteral("preferences-desktop-filetype-association")));
    associations->setToolTip(i18nc("@info:tooltip", "Open KDE's File Associations settings, which rank the viewers for each file type"));
    layout->addLayout(buttonRow({associations}));
    auto *message = messageWidget(QStringLiteral("ebookPreviewMessage"));
    layout->addWidget(message);

    struct Format {
        QString name;
        QCheckBox *enabled;
        QStringList mimeTypes;
    };
    // Representative types of each kind; the viewer part for the first is usually the one for the rest.
    const QList<Format> formats{
        {i18nc("@item document kind", "Ebooks"),
         ebooks,
         {QStringLiteral("application/epub+zip"), QStringLiteral("application/x-mobipocket-ebook"), QStringLiteral("application/x-fictionbook+xml")}},
        {i18nc("@item document kind", "DjVu documents"), ebooks, {QStringLiteral("image/vnd.djvu")}},
        {i18nc("@item document kind", "Comic books"),
         comics,
         {QStringLiteral("application/vnd.comicbook+zip"), QStringLiteral("application/vnd.comicbook-rar")}},
        {i18nc("@item document kind", "Help files"), help, {QStringLiteral("application/vnd.ms-htmlhelp")}},
    };
    // Reports the viewer part that previews each kind, or that its previews are off.
    const auto refresh = [formats, status] {
        QStringList lines;
        for (const Format &format : formats) {
            if (!format.enabled->isChecked()) {
                lines.append(i18nc("@info %1 is a document kind", "%1: previews are off.", format.name));
                continue;
            }
            QStringList viewers;
            for (const QString &mimeType : format.mimeTypes) {
                const QList<KPluginMetaData> parts = KParts::PartLoader::partsForMimeType(mimeType);
                if (!parts.isEmpty() && !viewers.contains(parts.first().name())) {
                    viewers.append(parts.first().name());
                }
            }
            lines.append(viewers.isEmpty()
                             ? i18nc("@info %1 is a document kind", "%1: no viewer is installed; install Okular to preview them.", format.name)
                             : i18nc("@info %1 is a document kind, %2 lists viewers", "%1: %2.", format.name, viewers.join(QStringLiteral(", "))));
        }
        status->setText(lines.join(QLatin1Char('\n')));
    };
    // Looking up viewer parts scans the installed plugins, so it waits until the group is shown.
    group->refresh = refresh;
    for (QCheckBox *check : {ebooks, comics, help}) {
        connect(check, &QCheckBox::toggled, group, [group] {
            group->refreshIfShown();
        });
    }
    connect(associations, &QPushButton::clicked, message, [message] {
        openSettingsModule(QStringLiteral("kcm_filetypes"), i18nc("@info", "KDE's File Associations settings are not installed."), message);
    });
    return group;
}

QGroupBox *SettingsDialog::createFontPreviewGroup()
{
    auto *group = new StatusGroup(i18nc("@title:group", "Fonts"));
    group->setObjectName(QStringLiteral("fontPreviewGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *enabled = checkBox(QStringLiteral("FontPreviews"), i18nc("@option:check", "Preview fonts in the preview panel"));
    enabled->setToolTip(i18nc("@info:tooltip", "TrueType, OpenType, Type 1, bitmap and web font files"));
    layout->addWidget(enabled);
    auto *form = new QFormLayout;
    auto *sample = bound(new QLineEdit, QStringLiteral("FontSampleText"), "text");
    sample->setPlaceholderText(DocumentFormats::defaultSampleText());
    sample->setClearButtonEnabled(true);
    sample->setToolTip(i18nc("@info:tooltip", "The text that font previews show; leave it empty for the default. Editing it in a preview changes it here."));
    form->addRow(i18nc("@label:textbox", "Sample text:"), sample);
    layout->addLayout(form);
    auto *status = statusLabel(QStringLiteral("fontPreviewStatus"));
    layout->addWidget(status);

    explainUnavailable(sample, i18nc("@info:tooltip", "Available when Preview fonts in the preview panel is on"));
    const auto refresh = [enabled, sample, status] {
        sample->setEnabled(enabled->isChecked());
        if (!enabled->isChecked()) {
            status->setText(i18nc("@info", "Font previews are off, so the preview panel shows a message for font files instead."));
            return;
        }
        const QString reason = DocumentFormats::fontInstallerUnavailableReason();
        status->setText(reason.isEmpty() ? i18nc("@info", "Install Font… in font previews installs fonts with Plasma's font installer.")
                                         : reason + QLatin1Char(' ') + i18nc("@info", "Font previews can't install fonts until it is installed."));
    };
    group->refresh = refresh;
    connect(enabled, &QCheckBox::toggled, group, refresh);
    refresh();

    // Editing the text in a font preview saves it while the dialog may be open; show it unless it was changed here.
    auto saved = std::make_shared<QString>(Settings::fontSampleText());
    connect(Settings::self(), &Settings::configChanged, sample, [sample, saved] {
        const QString text = Settings::fontSampleText();
        if (sample->text() == *saved) {
            sample->setText(text);
        }
        *saved = text;
    });
    return group;
}

QWidget *SettingsDialog::createPackagesIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("packagesIntegrationPage"));
    auto *layout = new QVBoxLayout(page);
    auto *actions = createPackageActionsGroup();
    layout->addWidget(actions);
    layout->addWidget(createAppImageIntegrationGroup(actions->findChild<QCheckBox *>(QStringLiteral("kcfg_AppImageActions"))));
    layout->addWidget(createAppImageOpeningGroup(actions->findChild<QCheckBox *>(QStringLiteral("kcfg_AppImageActions"))));
    layout->addWidget(createApplicationsPlaceGroup());
    layout->addStretch();
    return page;
}

QGroupBox *SettingsDialog::createAppImageOpeningGroup(QCheckBox *appImages)
{
    auto *group = new StatusGroup(i18nc("@title:group", "Opening AppImages"));
    group->setObjectName(QStringLiteral("appImageOpeningGroup"));
    auto *form = new QFormLayout(group);
    auto *opening =
        comboBox(QStringLiteral("AppImageOpening"),
                 {i18nc("@item:inlistbox", "Ask whether to integrate"), i18nc("@item:inlistbox", "Integrate and run"), i18nc("@item:inlistbox", "Run once")});
    form->addRow(i18nc("@label:listbox", "Opening an AppImage that isn't in the menu:"), opening);
    auto *folder = new KUrlRequester;
    folder->setObjectName(QStringLiteral("kcfg_AppImageFolder"));
    folder->setMode(KFile::Directory | KFile::LocalOnly);
    folder->setPlaceholderText(QDir::toNativeSeparators(AppImageManager::defaultFolder()));
    folder->setToolTip(i18nc("@info:tooltip", "Where integrated AppImages are kept; empty for Applications in your home folder"));
    form->addRow(i18nc("@label:chooser", "AppImages folder:"), folder);
    auto *move = checkBox(QStringLiteral("AppImageMoveOnIntegrate"), i18nc("@option:check", "Move AppImages into this folder when integrating them"));
    form->addRow(QString(), move);
    auto *makeDefault =
        new QPushButton(QIcon::fromTheme(QStringLiteral("application-x-executable")), i18nc("@action:button", "Open AppImages with Plasma Opus"), group);
    makeDefault->setObjectName(QStringLiteral("appImageMakeDefault"));
    makeDefault->setToolTip(i18nc("@info:tooltip", "Make Plasma Opus the default application for AppImages, so other applications open them this way too"));
    SettingsEffect::mark(makeDefault, SettingsEffect::Kind::External, SettingsEffect::systemSettings());
    form->addRow(QString(), makeDefault);
    auto *status = statusLabel(QStringLiteral("appImageOpeningStatus"));
    form->addRow(status);
    explainUnavailable(opening, i18nc("@info:tooltip", "Available when AppImages is on in Actions"));
    explainUnavailable(folder, i18nc("@info:tooltip", "Available when AppImages is on in Actions"));
    explainUnavailable(move, i18nc("@info:tooltip", "Available when AppImages is on in Actions"));
    explainUnavailable(makeDefault, i18nc("@info:tooltip", "Available when AppImages is on in Actions"));

    const auto refresh = [appImages, opening, folder, move, makeDefault, status] {
        const bool on = appImages->isChecked();
        for (QWidget *widget :
             {static_cast<QWidget *>(opening), static_cast<QWidget *>(folder), static_cast<QWidget *>(move), static_cast<QWidget *>(makeDefault)}) {
            widget->setEnabled(on);
        }
        const KService::Ptr service = KApplicationTrader::preferredService(QStringLiteral("application/vnd.appimage"));
        if (!on) {
            status->setText(i18nc("@info", "AppImage actions are off, so AppImages open like other programs."));
        } else if (service && service->desktopEntryName() == AppImageDesktopName) {
            status->setText(i18nc("@info", "Plasma Opus opens AppImages for every application."));
        } else if (service) {
            status->setText(i18nc("@info %1 is an application", "Plasma Opus opens AppImages in its own windows; other applications use %1.", service->name()));
        } else {
            status->setText(i18nc("@info", "Plasma Opus opens AppImages in its own windows; other applications have no default for them."));
        }
    };
    connect(makeDefault, &QPushButton::clicked, group, [status, refresh] {
        const KService::Ptr launcher = KService::serviceByDesktopName(AppImageDesktopName);
        if (!launcher) {
            status->setText(i18nc("@info", "The Plasma Opus AppImage launcher isn't installed. Install Plasma Opus, then try again."));
            return;
        }
        for (const QString &mimeType : {QStringLiteral("application/vnd.appimage"), QStringLiteral("application/x-iso9660-appimage")}) {
            KApplicationTrader::setPreferredService(mimeType, launcher);
        }
        refresh();
    });
    group->refresh = refresh;
    connect(appImages, &QCheckBox::toggled, group, refresh);
    refresh();
    return group;
}

QGroupBox *SettingsDialog::createApplicationsPlaceGroup()
{
    auto *group = new QGroupBox(i18nc("@title:group", "Applications Place"));
    group->setObjectName(QStringLiteral("applicationsPlaceGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *place = checkBox(QStringLiteral("ApplicationsPlace"), i18nc("@option:check", "Show Applications in Places"));
    layout->addWidget(place);
    auto *sources = checkBox(QStringLiteral("ApplicationsPlaceSources"), i18nc("@option:check", "Show a folder for each kind of installation"));
    sources->setToolTip(
        i18nc("@info:tooltip", "Distribution packages, AUR and other foreign packages, Flatpak, Snap, AppImages, Homebrew, Nix and your own entries"));
    layout->addWidget(sources);
    explainUnavailable(sources, i18nc("@info:tooltip", "Available when Show Applications in Places is on"));
    sources->setEnabled(place->isChecked());
    connect(place, &QCheckBox::toggled, sources, &QWidget::setEnabled);
    auto *note = new QLabel(i18nc("@info",
                                  "AUR and other foreign packages are found with pacman. Homebrew applications are listed when Homebrew installed "
                                  "menu entries."));
    note->setWordWrap(true);
    layout->addWidget(note);
    return group;
}

QGroupBox *SettingsDialog::createPackageActionsGroup()
{
    auto *group = new StatusGroup(i18nc("@title:group", "Actions"));
    group->setObjectName(QStringLiteral("packageActionsGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *appImages = checkBox(QStringLiteral("AppImageActions"), i18nc("@option:check", "AppImages"));
    appImages->setToolTip(i18nc("@info:tooltip", "Run AppImages, add them to the application menu and update them"));
    layout->addWidget(appImages);
    auto *flatpak = checkBox(QStringLiteral("FlatpakActions"), i18nc("@option:check", "Flatpak"));
    flatpak->setToolTip(i18nc("@info:tooltip",
                              "Install Flatpak bundles, references and repositories, and run, update or uninstall the application whose "
                              "installed folder is selected"));
    layout->addWidget(flatpak);
    auto *snap = checkBox(QStringLiteral("SnapActions"), i18nc("@option:check", "Snap"));
    snap->setToolTip(i18nc("@info:tooltip", "Install snap files, and run, refresh or remove the snap whose installed folder is selected"));
    layout->addWidget(snap);
    auto *status = statusLabel(QStringLiteral("packageToolsStatus"));
    layout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "Application Package… in the context menu offers actions only for the package types turned on here. "
                                  "Other packages open like any other file. Changes always ask first, and run the package tools without "
                                  "their own questions."));
    note->setWordWrap(true);
    layout->addWidget(note);

    // Reports which package tools are installed for the package types turned on.
    const auto refresh = [appImages, flatpak, snap, status] {
        const auto installed = [](const char *program) {
            return !QStandardPaths::findExecutable(QString::fromLatin1(program)).isEmpty();
        };
        QStringList lines;
        if (!appImages->isChecked()) {
            lines.append(i18nc("@info", "AppImages: actions are off."));
        } else {
            lines.append(i18nc("@info", "AppImages: Plasma Opus runs, integrates and updates them itself."));
        }
        if (!flatpak->isChecked()) {
            lines.append(i18nc("@info", "Flatpak: actions are off."));
        } else if (!installed("flatpak")) {
            lines.append(i18nc("@info", "Flatpak: flatpak is not installed, so packages can't be installed, run, updated or uninstalled."));
        } else {
            lines.append(i18nc("@info", "Flatpak: uses flatpak."));
        }
        if (!snap->isChecked()) {
            lines.append(i18nc("@info", "Snap: actions are off."));
        } else if (!installed("snap")) {
            lines.append(i18nc("@info", "Snap: snap is not installed, so snaps can't be installed, run, refreshed or removed."));
        } else {
            lines.append(i18nc("@info", "Snap: uses snap."));
        }
        if ((flatpak->isChecked() || snap->isChecked()) && !installed("plasma-discover")) {
            lines.append(i18nc("@info", "Discover is not installed, so Open in Discover is unavailable."));
        }
        status->setText(lines.join(QLatin1Char('\n')));
    };
    group->refresh = refresh;
    for (QCheckBox *check : {appImages, flatpak, snap}) {
        connect(check, &QCheckBox::toggled, group, refresh);
    }
    refresh();
    return group;
}

QGroupBox *SettingsDialog::createAppImageIntegrationGroup(QCheckBox *appImages)
{
    auto *group = new StatusGroup(i18nc("@title:group", "AppImage Menu Entries"));
    group->setObjectName(QStringLiteral("appImageIntegrationGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *integration = checkBox(QStringLiteral("AppImageMenuIntegration"), i18nc("@option:check", "Offer to add AppImages to the application menu"));
    integration->setToolTip(i18nc("@info:tooltip", "Add to Application Menu writes a menu entry that runs the AppImage where it is"));
    layout->addWidget(integration);
    auto *details = checkBox(QStringLiteral("AppImageReadDetails"), i18nc("@option:check", "Read the AppImage's own name, icon and categories"));
    details->setToolTip(i18nc("@info:tooltip",
                              "Reading them runs the AppImage's runtime to extract its desktop file and icon, and marks the AppImage "
                              "executable first. Otherwise the entry uses the file name and a generic icon."));
    layout->addWidget(details);
    auto *status = statusLabel(QStringLiteral("appImageIntegrationStatus"));
    layout->addWidget(status);

    explainUnavailable(integration, i18nc("@info:tooltip", "Available when AppImages is on in Actions"));
    explainUnavailable(details, i18nc("@info:tooltip", "Available when Offer to add AppImages to the application menu is on"));
    const auto refresh = [appImages, integration, details, status] {
        integration->setEnabled(appImages->isChecked());
        details->setEnabled(appImages->isChecked() && integration->isChecked());
        const QDir applications(AppPackages::Locations::system().applications);
        const qsizetype entries = applications.entryList({QStringLiteral("appimagekit_*.desktop")}, QDir::Files).size();
        QString text = entries == 0
            ? i18nc("@info", "No AppImages are in the application menu.")
            : i18ncp("@info", "%1 AppImage is in the application menu.", "%1 AppImages are in the application menu.", static_cast<int>(entries));
        if (entries > 0) {
            text += QLatin1Char(' ') + i18nc("@info", "Remove from Application Menu in Application Package removes an entry, even when adding them is off.");
        }
        status->setText(text);
    };
    group->refresh = refresh;
    for (QCheckBox *check : {appImages, integration}) {
        connect(check, &QCheckBox::toggled, group, refresh);
    }
    refresh();
    return group;
}

QWidget *SettingsDialog::createMailIntegrationPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("mailIntegrationPage"));
    auto *layout = new QVBoxLayout(page);
    auto *client = createMailClientGroup();
    layout->addWidget(client);
    auto *remote = createMailRemoteFilesGroup();
    layout->addWidget(remote);
    layout->addWidget(createMailPreviewGroup());
    layout->addStretch();
    // Remote files only matter while Send by Email is offered.
    auto *enabled = client->findChild<QCheckBox *>(QStringLiteral("kcfg_SendByEmail"));
    remote->setEnabled(enabled->isChecked());
    connect(enabled, &QCheckBox::toggled, remote, &QWidget::setEnabled);
    return page;
}

QGroupBox *SettingsDialog::createMailClientGroup()
{
    auto *group = new StatusGroup(i18nc("@title:group", "Client"));
    group->setObjectName(QStringLiteral("mailClientGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *enabled = checkBox(QStringLiteral("SendByEmail"), i18nc("@option:check", "Offer Send by Email for selected files"));
    enabled->setToolTip(i18nc("@info:tooltip", "Show Send by Email in the File menu and the context menus"));
    layout->addWidget(enabled);
    auto *status = statusLabel(QStringLiteral("mailClientStatus"));
    layout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "Send by Email opens a new message in the default mail client, with the selected files attached, for you to "
                                  "review and send. Plasma Opus never sends mail itself. Choose the client in Plasma's Default Applications "
                                  "settings."));
    note->setWordWrap(true);
    layout->addWidget(note);
    auto *defaults = actionButton(QStringLiteral("openDefaultApplicationsSettings"), i18nc("@action:button", "Configure Default Applications…"));
    defaults->setIcon(QIcon::fromTheme(QStringLiteral("preferences-desktop-default-applications")));
    defaults->setToolTip(i18nc("@info:tooltip", "Open Plasma's Default Applications settings, which choose the mail client"));
    layout->addLayout(buttonRow({defaults}));
    auto *message = messageWidget(QStringLiteral("mailClientMessage"));
    layout->addWidget(message);

    // Reports the mail client that Send by Email opens.
    const auto refresh = [enabled, status] {
        QString text;
        if (KSandbox::isInside()) {
            text = i18nc("@info", "The desktop portal opens new messages in the mail client chosen in Plasma's Default Applications settings.");
        } else if (const std::optional<MailHandoff::Client> client = MailHandoff::preferredClient(); !client) {
            text = i18nc("@info", "No default mail client is set, so Send by Email can only list the files for dragging into a message.");
        } else if (!client->acceptsAttachments) {
            text = i18nc("@info %1 is an application name",
                         "Default mail client: %1. It cannot receive attached files from other applications yet, so Send by Email "
                         "opens a message without them, for you to drag the files in.",
                         client->name);
        } else {
            text = i18nc("@info %1 is an application name", "Default mail client: %1.", client->name);
        }
        if (!enabled->isChecked()) {
            text += QLatin1Char(' ') + i18nc("@info", "Send by Email is off, so the File menu and context menus don't offer it.");
        }
        status->setText(text);
    };
    group->refresh = refresh;
    connect(enabled, &QCheckBox::toggled, group, refresh);
    refresh();
    connect(defaults, &QPushButton::clicked, message, [message] {
        openSettingsModule(QStringLiteral("kcm_componentchooser"), i18nc("@info", "Plasma's Default Applications settings are not installed."), message);
    });
    return group;
}

QGroupBox *SettingsDialog::createMailRemoteFilesGroup()
{
    auto *group = new StatusGroup(i18nc("@title:group", "Remote Files"));
    group->setObjectName(QStringLiteral("mailRemoteFilesGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *form = new QFormLayout;
    auto *choice = comboBox(QStringLiteral("MailRemoteFiles"),
                            {i18nc("@item:inlistbox remote files", "Ask before downloading private local copies"),
                             i18nc("@item:inlistbox remote files", "Send only local files and skip remote files")});
    choice->setToolTip(i18nc("@info:tooltip", "What Send by Email does with selected files on network locations or inside archives"));
    form->addRow(i18nc("@label:listbox", "Remote files:"), choice);
    layout->addLayout(form);
    auto *status = statusLabel(QStringLiteral("mailRemoteFilesStatus"));
    layout->addWidget(status);
    auto *note = new QLabel(i18nc("@info",
                                  "Mail clients attach only local files, so a file on a network location or inside an archive needs a local "
                                  "copy first. Plasma Opus never downloads one without asking."));
    note->setWordWrap(true);
    layout->addWidget(note);

    const auto refresh = [choice, status] {
        status->setText(choice->currentIndex() == Settings::EnumMailRemoteFiles::Skip
                            ? i18nc("@info", "Send by Email attaches only local files and lists remote files as skipped, without downloading them.")
                            : i18nc("@info",
                                    "Send by Email lists remote files and downloads private local copies only when you choose to in its "
                                    "window, each time. The copies are removed when Plasma Opus quits."));
    };
    group->refresh = refresh;
    connect(choice, &QComboBox::currentIndexChanged, group, refresh);
    refresh();
    return group;
}

QGroupBox *SettingsDialog::createMailPreviewGroup()
{
    auto *group = new StatusGroup(i18nc("@title:group", "Mail File Preview"));
    group->setObjectName(QStringLiteral("mailPreviewGroup"));
    auto *layout = new QVBoxLayout(group);
    auto *enabled = checkBox(QStringLiteral("MailPreviews"), i18nc("@option:check", "Preview mail files (.eml) in the preview panel"));
    enabled->setToolTip(i18nc("@info:tooltip", "Show a mail file's headers, text and attachments in the preview panel instead of its raw text"));
    layout->addWidget(enabled);
    auto *status = statusLabel(QStringLiteral("mailPreviewStatus"));
    layout->addWidget(status);

    const auto refresh = [enabled, status] {
        const QString size = QLocale().formattedDataSize(MailMessage::FileLimit, 0, QLocale::DataSizeIecFormat);
        status->setText(enabled->isChecked() ? i18nc("@info %1 is a file size",
                                                     "Local mail files up to %1 show their headers, text and attachments; remote content is never loaded. The "
                                                     "text is cut at Maximum text in preview panel under Preferences › Interface › Previews. Remote mail "
                                                     "files show as plain text.",
                                                     size)
                                             : i18nc("@info",
                                                     "Mail files show as plain text, like other text files, up to Maximum text in preview panel under "
                                                     "Preferences › Interface › Previews."));
    };
    group->refresh = refresh;
    connect(enabled, &QCheckBox::toggled, group, refresh);
    refresh();
    return group;
}
