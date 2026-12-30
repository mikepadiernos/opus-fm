// SPDX-License-Identifier: GPL-3.0-or-later

// SettingsDialog: the Tagging pages and their libraries.

#include "settingsdialog.h"

#include "embeddedmetadatasettings.h"
#include "libraryarchive.h"
#include "libraryconfirmations.h"
#include "libraryregistry.h"
#include "settings.h"
#include "settingseffect.h"
#include "settingswidgets.h"
#include "tagfieldmanagerwidget.h"
#include "taggingsettings.h"
#include "taglibrary.h"

#include <KEditListWidget>
#include <KLocalizedString>
#include <KMessageBox>
#include <KUrlRequester>

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace
{
using SettingsWidgets::bound;
using SettingsWidgets::checkBox;
using SettingsWidgets::comboBox;
using SettingsWidgets::explainUnavailable;
using SettingsWidgets::folderRequester;
}

QWidget *SettingsDialog::createTaggingPrivacyPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("taggingPrivacyPage"));
    auto *layout = new QVBoxLayout(page);
    auto *explanation = new QLabel(
        i18nc("@info",
              "A library's metadata holds its tag names, aliases, shorthand, colours and groups; its field definitions and values; the paths of "
              "indexed items relative to the library folder, with their size, modification time and file system identity numbers; and which items "
              "have which tags. The list of library folders is kept in Plasma Opus's configuration, and the copy of a library's metadata made before "
              "each restore is kept in the backup folder. Nothing is sent over the network. Files themselves are only changed when you write "
              "embedded metadata."),
        page);
    explanation->setObjectName(QStringLiteral("taggingPrivacyExplanation"));
    explanation->setWordWrap(true);
    layout->addWidget(explanation);

    auto *form = new QFormLayout;
    QComboBox *storage = comboBox(QStringLiteral("NewLibraryStorage"),
                                  {i18nc("@item:inlistbox library metadata location", "In the library folder"),
                                   i18nc("@item:inlistbox library metadata location", "Privately, in Plasma Opus's data folder")});
    storage->setToolTip(i18nc("@info:tooltip",
                              "Private storage writes nothing to the library folder, which suits shared drives and read-only folders. An existing "
                              "library document is always used where it is."));
    form->addRow(i18nc("@label:listbox", "Store metadata of new libraries:"), storage);

    KUrlRequester *backups = folderRequester(QStringLiteral("LibraryBackupFolder"));
    backups->setPlaceholderText(LibraryArchive::backupDirectory());
    backups->setToolTip(i18nc("@info:tooltip", "Where a copy of a library's metadata is kept before a restore replaces it"));
    form->addRow(i18nc("@label:chooser", "Backup folder:"), backups);

    auto *limit = new QSpinBox;
    limit->setObjectName(QStringLiteral("kcfg_LibraryBackupLimit"));
    limit->setRange(0, 1000);
    limit->setSpecialValueText(i18nc("@item:inrange keep all backups", "All"));
    limit->setSuffix(i18nc("@item:valuesuffix", " backups per library"));
    limit->setToolTip(i18nc("@info:tooltip", "After a restore, the oldest backups of that library beyond this number are deleted"));
    form->addRow(i18nc("@label:spinbox", "Keep at most:"), limit);
    layout->addLayout(form);

    layout->addWidget(
        checkBox(QStringLiteral("AllowEmbeddedMetadataWrites"), i18nc("@option:check", "Allow writing library values into files' embedded metadata")));
    auto *consent = new QLabel(i18nc("@info", "Plasma Opus always previews the changes and asks before changing a file."), page);
    consent->setObjectName(QStringLiteral("taggingPrivacyWriteNote"));
    consent->setWordWrap(true);
    layout->addWidget(consent);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createTaggingLibrariesPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("taggingLibrariesPage"));
    auto *layout = new QVBoxLayout(page);

    auto *libraries = new QGroupBox(i18nc("@title:group", "Libraries"), page);
    auto *librariesLayout = new QVBoxLayout(libraries);
    m_libraries = new QTreeWidget(libraries);
    m_libraries->setObjectName(QStringLiteral("taggingLibraries"));
    m_libraries->setHeaderLabels({i18nc("@title:column", "Folder"), i18nc("@title:column", "Metadata"), i18nc("@title:column", "State")});
    m_libraries->setRootIsDecorated(false);
    m_libraries->setUniformRowHeights(true);
    m_libraries->setSelectionMode(QAbstractItemView::SingleSelection);
    m_libraries->setMinimumHeight(140);
    m_libraries->header()->setStretchLastSection(false);
    m_libraries->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_libraries->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_libraries->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    librariesLayout->addWidget(m_libraries);

    auto *buttons = new QHBoxLayout;
    auto *add = new QPushButton(QIcon::fromTheme(QStringLiteral("list-add")), i18nc("@action:button", "Add Library…"), libraries);
    add->setObjectName(QStringLiteral("taggingAddLibrary"));
    SettingsEffect::mark(add, SettingsEffect::Kind::Immediate);
    add->setToolTip(i18nc("@info:tooltip", "Index a local folder as a tag library without moving or changing its files"));
    m_removeLibrary = new QPushButton(QIcon::fromTheme(QStringLiteral("list-remove")), i18nc("@action:button", "Remove…"), libraries);
    m_removeLibrary->setObjectName(QStringLiteral("taggingRemoveLibrary"));
    SettingsEffect::mark(m_removeLibrary, SettingsEffect::Kind::Immediate);
    m_removeLibrary->setToolTip(i18nc("@info:tooltip", "Stop using the selected folder as a library; its metadata is kept and no files are deleted"));
    m_moveLibraryDocument = new QPushButton(libraries);
    m_moveLibraryDocument->setObjectName(QStringLiteral("taggingMoveLibraryMetadata"));
    SettingsEffect::mark(m_moveLibraryDocument, SettingsEffect::Kind::Immediate);
    buttons->addWidget(add);
    buttons->addWidget(m_removeLibrary);
    buttons->addWidget(m_moveLibraryDocument);
    buttons->addStretch();
    librariesLayout->addLayout(buttons);

    auto *note = new QLabel(i18nc("@info",
                                  "Adding, removing and moving libraries takes effect immediately, even if you cancel Preferences. Removing a library "
                                  "keeps its metadata, and no files are deleted."),
                            libraries);
    note->setObjectName(QStringLiteral("taggingLibrariesNote"));
    note->setWordWrap(true);
    librariesLayout->addWidget(note);
    layout->addWidget(libraries);

    connect(add, &QPushButton::clicked, this, &SettingsDialog::addLibrary);
    connect(m_removeLibrary, &QPushButton::clicked, this, &SettingsDialog::removeLibrary);
    connect(m_moveLibraryDocument, &QPushButton::clicked, this, &SettingsDialog::moveLibraryDocument);
    connect(m_libraries, &QTreeWidget::itemSelectionChanged, this, &SettingsDialog::updateLibraryButtons);

    auto *indexing = new QGroupBox(i18nc("@title:group", "Indexing"), page);
    auto *indexingForm = new QFormLayout(indexing);
    auto *exclusions = bound(new KEditListWidget(indexing), QStringLiteral("LibraryExclusions"), "items");
    exclusions->setButtons(KEditListWidget::Add | KEditListWidget::Remove);
    exclusions->setToolTip(i18nc("@info:tooltip", "Items that library refreshes don't index or look inside"));
    indexingForm->addRow(i18nc("@label", "Exclude:"), exclusions);
    auto *exclusionHelp = new QLabel(i18nc("@info",
                                           "One wildcard pattern per entry, where * matches any characters and ? one character; case matters. A "
                                           "pattern without / matches names at any depth, such as node_modules, *.tmp or .git. A pattern with / "
                                           "matches the path below the library folder, such as Archive/Old or Exports/*. Excluded items that are "
                                           "already indexed keep their tags and are not marked missing."),
                                     indexing);
    exclusionHelp->setObjectName(QStringLiteral("taggingExclusionsHelp"));
    exclusionHelp->setWordWrap(true);
    indexingForm->addRow({}, exclusionHelp);
    indexingForm->addRow({}, checkBox(QStringLiteral("IndexHiddenItems"), i18nc("@option:check", "Index hidden files and folders")));

    auto *limit = new QSpinBox(indexing);
    limit->setObjectName(QStringLiteral("kcfg_LibraryScanLimit"));
    limit->setRange(0, 10000000);
    limit->setSingleStep(1000);
    limit->setSpecialValueText(i18nc("@item:inrange no limit", "No limit"));
    limit->setSuffix(i18nc("@item:valuesuffix", " items"));
    limit->setToolTip(i18nc("@info:tooltip", "A refresh that reaches this number stops without marking any entry missing"));
    indexingForm->addRow(i18nc("@label:spinbox", "Index at most:"), limit);

    auto *depth = new QSpinBox(indexing);
    depth->setObjectName(QStringLiteral("kcfg_LibraryScanDepth"));
    depth->setRange(0, 1000);
    depth->setSpecialValueText(i18nc("@item:inrange no limit", "No limit"));
    depth->setSuffix(i18nc("@item:valuesuffix", " levels"));
    depth->setToolTip(i18nc("@info:tooltip", "How many folder levels below the library folder are indexed; 1 indexes only its direct contents"));
    indexingForm->addRow(i18nc("@label:spinbox", "Folder depth:"), depth);
    layout->addWidget(indexing);

    auto *automatic = new QGroupBox(i18nc("@title:group", "Automatic Refresh"), page);
    auto *automaticForm = new QFormLayout(automatic);
    QComboBox *when = comboBox(QStringLiteral("AutomaticLibraryRefresh"),
                               {i18nc("@item:inlistbox refresh libraries automatically", "Never"),
                                i18nc("@item:inlistbox refresh libraries automatically", "When Plasma Opus starts"),
                                i18nc("@item:inlistbox refresh libraries automatically", "When a folder in the library is opened")});
    when->setToolTip(i18nc("@info:tooltip", "Automatic refreshes run quietly in the background and report changes in the status bar"));
    automaticForm->addRow(i18nc("@label:listbox", "Refresh libraries automatically:"), when);
    auto *interval = new QSpinBox(automatic);
    interval->setObjectName(QStringLiteral("kcfg_LibraryRefreshInterval"));
    interval->setRange(1, 10080);
    interval->setSuffix(i18nc("@item:valuesuffix", " minutes"));
    interval->setToolTip(i18nc("@info:tooltip", "A library refreshed more recently than this, also by a quick restart, is not refreshed again automatically"));
    automaticForm->addRow(i18nc("@label:spinbox", "At most once every:"), interval);
    const auto updateInterval = [when, interval] {
        interval->setEnabled(when->currentIndex() != Settings::EnumAutomaticLibraryRefresh::Never);
    };
    connect(when, &QComboBox::currentIndexChanged, interval, updateInterval);
    explainUnavailable(interval, i18nc("@info:tooltip", "Available when Refresh libraries automatically isn't Never"));
    updateInterval();
    layout->addWidget(automatic);
    layout->addStretch();

    reloadLibraries();

    auto *scroll = new QScrollArea;
    scroll->setObjectName(QStringLiteral("taggingLibrariesScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setWidget(page);
    return scroll;
}

QWidget *SettingsDialog::createTaggingTagsPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("taggingTagsPage"));
    auto *layout = new QVBoxLayout(page);

    auto *panel = new QGroupBox(i18nc("@title:group", "Tag Panel"), page);
    auto *panelForm = new QFormLayout(panel);
    QComboBox *placement = comboBox(QStringLiteral("TagPanelPlacement"),
                                    {i18nc("@item:inlistbox tag panel placement", "On the right"),
                                     i18nc("@item:inlistbox tag panel placement", "Below the panes"),
                                     i18nc("@item:inlistbox tag panel placement", "On the left")});
    placement->setToolTip(i18nc("@info:tooltip", "The tag panel's own placement menu and dragging the panel also change this"));
    panelForm->addRow(i18nc("@label:listbox", "Show the tag panel:"), placement);
    layout->addWidget(panel);

    auto *colors = new QGroupBox(i18nc("@title:group", "Colours"), page);
    auto *colorsLayout = new QVBoxLayout(colors);
    QCheckBox *showColors = checkBox(QStringLiteral("ShowTagColors"), i18nc("@option:check", "Show tag and group colours"));
    showColors->setToolTip(i18nc("@info:tooltip", "When unchecked, tags and groups show a plain tag icon; their colours are kept"));
    colorsLayout->addWidget(showColors);
    auto *defaultColor = bound(new TagColorChooser(colors), QStringLiteral("DefaultTagColor"), "color");
    defaultColor->setToolTip(i18nc("@info:tooltip", "The colour of tags created in the tag panel, the tag manager and metadata imports"));
    colorsLayout->addWidget(defaultColor);
    layout->addWidget(colors);

    auto *information = new QGroupBox(i18nc("@title:group", "Information Panel"), page);
    auto *informationLayout = new QVBoxLayout(information);
    QCheckBox *showTags = checkBox(QStringLiteral("ShowTagsInInformationPanel"), i18nc("@option:check", "Show the tags of the selected item"));
    informationLayout->addWidget(showTags);
    QCheckBox *showInherited = checkBox(QStringLiteral("ShowInheritedTags"), i18nc("@option:check", "List tags inherited from parent tags"));
    showInherited->setToolTip(i18nc("@info:tooltip",
                                    "Inherited tags follow the item's own tags, marked as inherited. When unchecked, they are listed in the "
                                    "tooltip of the tags."));
    informationLayout->addWidget(showInherited);
    connect(showTags, &QCheckBox::toggled, showInherited, &QWidget::setEnabled);
    showInherited->setEnabled(showTags->isChecked());
    explainUnavailable(showInherited, i18nc("@info:tooltip", "Available when Show the tags of the selected item is on"));
    layout->addWidget(information);

    auto *searching = new QGroupBox(i18nc("@title:group", "Searching"), page);
    auto *searchingLayout = new QVBoxLayout(searching);
    searchingLayout->addWidget(checkBox(QStringLiteral("TagMatchesChildTags"), i18nc("@option:check", "Match child tags in tag: searches")));
    auto *searchingHelp = new QLabel(i18nc("@info",
                                           "When checked, tag:Animals also finds items tagged only with a child tag of Animals, such as Cats. "
                                           "tag=Animals always finds only items tagged Animals. This applies to searches and selection queries."),
                                     searching);
    searchingHelp->setObjectName(QStringLiteral("taggingChildTagsHelp"));
    searchingHelp->setWordWrap(true);
    searchingLayout->addWidget(searchingHelp);
    layout->addWidget(searching);
    layout->addStretch();

    auto *scroll = new QScrollArea;
    scroll->setObjectName(QStringLiteral("taggingTagsScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setWidget(page);
    return scroll;
}

QWidget *SettingsDialog::createTaggingSearchPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("taggingSearchPage"));
    auto *layout = new QVBoxLayout(page);

    auto *scope = new QGroupBox(i18nc("@title:group", "Scope"), page);
    auto *scopeForm = new QFormLayout(scope);
    QComboBox *where = comboBox(
        QStringLiteral("TagSearchScope"),
        {i18nc("@item:inlistbox where tag searches start", "The current folder"), i18nc("@item:inlistbox where tag searches start", "The whole library")});
    where->setToolTip(i18nc("@info:tooltip", "Where a search of the current folder starts when its query has tag criteria"));
    scopeForm->addRow(i18nc("@label:listbox", "Search tags in:"), where);
    auto *scopeHelp = new QLabel(i18nc("@info",
                                       "With the whole library, a search of the current folder whose query has tag:, tag= or tagged: criteria "
                                       "starts in the folder of the library that contains the current folder, and its status says so. Search "
                                       "folders, workspace searches and Select by Query are not affected."),
                                 scope);
    scopeHelp->setObjectName(QStringLiteral("taggingSearchScopeHelp"));
    scopeHelp->setWordWrap(true);
    scopeForm->addRow({}, scopeHelp);
    layout->addWidget(scope);

    auto *matching = new QGroupBox(i18nc("@title:group", "Matching"), page);
    auto *matchingLayout = new QVBoxLayout(matching);
    QCheckBox *aliases = checkBox(QStringLiteral("TagMatchAliases"), i18nc("@option:check", "Match tag aliases and shorthands"));
    aliases->setToolTip(i18nc("@info:tooltip", "When unchecked, tag:Kitty only finds items with a tag named Kitty, not with a tag that has Kitty as an alias"));
    matchingLayout->addWidget(aliases);
    QCheckBox *outside =
        checkBox(QStringLiteral("UntaggedIncludesOutsideLibraries"), i18nc("@option:check", "Include items outside libraries in tagged:no searches"));
    outside->setToolTip(i18nc("@info:tooltip", "tagged:yes and tag: criteria never match items outside libraries"));
    matchingLayout->addWidget(outside);
    auto *matchingHelp = new QLabel(i18nc("@info",
                                          "Matching applies to searches and Select by Query. Searches already running keep the settings they "
                                          "started with."),
                                    matching);
    matchingHelp->setObjectName(QStringLiteral("taggingSearchMatchingHelp"));
    matchingHelp->setWordWrap(true);
    matchingLayout->addWidget(matchingHelp);
    layout->addWidget(matching);
    layout->addStretch();

    auto *scroll = new QScrollArea;
    scroll->setObjectName(QStringLiteral("taggingSearchScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setWidget(page);
    return scroll;
}

QWidget *SettingsDialog::createTaggingFieldsPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("taggingFieldsPage"));
    auto *layout = new QVBoxLayout(page);

    auto *libraryFields = new QGroupBox(i18nc("@title:group", "Library Fields"), page);
    auto *libraryLayout = new QVBoxLayout(libraryFields);
    auto *pickerForm = new QFormLayout;
    m_fieldLibrary = new QComboBox(libraryFields);
    m_fieldLibrary->setObjectName(QStringLiteral("taggingFieldLibrary"));
    m_fieldLibrary->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_fieldLibrary->setMinimumContentsLength(30);
    pickerForm->addRow(i18nc("@label:listbox", "Library:"), m_fieldLibrary);
    libraryLayout->addLayout(pickerForm);
    m_noFieldLibraries =
        new QLabel(i18nc("@info", "There are no libraries yet. Add one in the Libraries tab or with Tags › Create Library from Folder."), libraryFields);
    m_noFieldLibraries->setObjectName(QStringLiteral("taggingNoFieldLibraries"));
    m_noFieldLibraries->setWordWrap(true);
    libraryLayout->addWidget(m_noFieldLibraries);
    m_fieldManager = new TagFieldManagerWidget(libraryFields);
    m_fieldManager->setObjectName(QStringLiteral("taggingFieldManager"));
    m_fieldManager->setMinimumHeight(200);
    libraryLayout->addWidget(m_fieldManager, 1);
    auto *note = new QLabel(i18nc("@info",
                                  "Changes to a library's fields are saved to its metadata immediately, even if you cancel Preferences. Deleting a "
                                  "field removes its values from every item; no files are changed."),
                            libraryFields);
    note->setObjectName(QStringLiteral("taggingFieldsNote"));
    note->setWordWrap(true);
    libraryLayout->addWidget(note);
    layout->addWidget(libraryFields, 1);

    connect(m_fieldLibrary, &QComboBox::currentIndexChanged, this, [this] {
        m_fieldManager->setLibrary(m_fieldLibrary->currentData().toString());
    });
    connect(m_fieldManager, &TagFieldManagerWidget::libraryChanged, this, &SettingsDialog::libraryChanged);
    connect(m_fieldManager, &TagFieldManagerWidget::libraryChanged, this, &SettingsDialog::reloadEmbeddedMetadataFields);

    auto *newLibraries = new QGroupBox(i18nc("@title:group", "Fields for New Libraries"), page);
    auto *newLayout = new QVBoxLayout(newLibraries);
    auto *templates = bound(new FieldTemplateEditor(newLibraries), QStringLiteral("NewLibraryFields"), "templates");
    m_fieldTemplates = templates;
    connect(templates, &FieldTemplateEditor::templatesChanged, this, &SettingsDialog::reloadEmbeddedMetadataFields);
    templates->setMinimumHeight(140);
    newLayout->addWidget(templates);
    auto *templatesHelp = new QLabel(i18nc("@info",
                                           "A library created from now on starts with these fields, in this order. Existing libraries, and "
                                           "library metadata that is adopted when a folder is added again, aren't changed."),
                                     newLibraries);
    templatesHelp->setObjectName(QStringLiteral("taggingFieldTemplatesHelp"));
    templatesHelp->setWordWrap(true);
    newLayout->addWidget(templatesHelp);
    layout->addWidget(newLibraries);

    reloadFieldLibraries();

    auto *scroll = new QScrollArea;
    scroll->setObjectName(QStringLiteral("taggingFieldsScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setWidget(page);
    return scroll;
}

QWidget *SettingsDialog::createTaggingEmbeddedMetadataPage()
{
    auto *page = new QWidget;
    page->setObjectName(QStringLiteral("taggingEmbeddedMetadataPage"));
    auto *layout = new QVBoxLayout(page);

    auto *read = new QGroupBox(i18nc("@title:group", "Properties to Read"), page);
    auto *readLayout = new QVBoxLayout(read);
    auto *keys = bound(new EmbeddedMetadataKeyList(read), QStringLiteral("DisabledEmbeddedMetadataKeys"), "disabledKeys");
    readLayout->addWidget(keys);
    auto *readHelp = new QLabel(i18nc("@info",
                                      "EXIF properties are read from images and audio tags such as ID3 from audio files. Unchecked properties "
                                      "aren't read or shown: metadata: search criteria and Select by Query ignore them, the preview panel and "
                                      "gallery don't show them, and importing doesn't offer them. Files are never changed."),
                                read);
    readHelp->setObjectName(QStringLiteral("taggingEmbeddedMetadataReadHelp"));
    readHelp->setWordWrap(true);
    readLayout->addWidget(readHelp);
    layout->addWidget(read);

    auto *import = new QGroupBox(i18nc("@title:group", "Importing into Libraries"), page);
    auto *importLayout = new QVBoxLayout(import);
    m_metadataMappings = bound(new EmbeddedMetadataMappingTable(import), QStringLiteral("EmbeddedMetadataMappings"), "mappings");
    importLayout->addWidget(m_metadataMappings);
    auto *mappingHelp = new QLabel(i18nc("@info",
                                         "Tags › Import Embedded Metadata starts with these choices and saves the ones you import with. A "
                                         "field is found by name in each library, ignoring case; libraries without a suitable field of that "
                                         "name skip the property. Date fields only take dates. The fields offered are those of your libraries "
                                         "and of new libraries."),
                                   import);
    mappingHelp->setObjectName(QStringLiteral("taggingEmbeddedMetadataMappingHelp"));
    mappingHelp->setWordWrap(true);
    importLayout->addWidget(mappingHelp);
    auto *importForm = new QFormLayout;
    QComboBox *conflicts = comboBox(QStringLiteral("EmbeddedMetadataConflicts"),
                                    {i18nc("@item:inlistbox embedded metadata conflicts", "Keep existing values"),
                                     i18nc("@item:inlistbox embedded metadata conflicts", "Replace existing values")});
    conflicts->setToolTip(i18nc("@info:tooltip", "What happens when a field already has a different value; the import dialog can change it each time"));
    importForm->addRow(i18nc("@label:listbox", "Different field values:"), conflicts);
    importLayout->addLayout(importForm);
    QCheckBox *onRefresh =
        checkBox(QStringLiteral("ImportEmbeddedMetadataOnRefresh"), i18nc("@option:check", "Import the metadata of new items when a library is refreshed"));
    onRefresh->setToolTip(i18nc("@info:tooltip", "Manual and automatic refreshes import the files they add, without a preview"));
    importLayout->addWidget(onRefresh);
    auto *refreshHint = new QLabel(i18nc("@info", "Choose how at least one property is imported to import on refresh."), import);
    refreshHint->setObjectName(QStringLiteral("taggingEmbeddedMetadataRefreshHint"));
    refreshHint->setWordWrap(true);
    importLayout->addWidget(refreshHint);
    layout->addWidget(import);
    layout->addStretch();

    explainUnavailable(onRefresh, i18nc("@info:tooltip", "Available when at least one property is imported"));
    const auto update = [keys, mappings = m_metadataMappings, onRefresh, refreshHint] {
        mappings->setVisibleKeys(keys->enabledKeys());
        const bool mapped = mappings->hasVisibleMappings();
        onRefresh->setEnabled(mapped);
        refreshHint->setHidden(mapped);
    };
    connect(keys, &EmbeddedMetadataKeyList::disabledKeysChanged, this, update);
    connect(m_metadataMappings, &EmbeddedMetadataMappingTable::mappingsChanged, this, update);
    update();
    reloadEmbeddedMetadataFields();

    auto *scroll = new QScrollArea;
    scroll->setObjectName(QStringLiteral("taggingEmbeddedMetadataScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setWidget(page);
    return scroll;
}

void SettingsDialog::reloadEmbeddedMetadataFields()
{
    if (!m_metadataMappings) {
        return;
    }
    QList<TagLibrary::Field> fields;
    for (const QString &root : LibraryRegistry::roots()) {
        const TagLibrary::Library library = TagLibrary::Library::load(root);
        fields.append(library.fields());
    }
    if (m_fieldTemplates) {
        fields.append(TagLibrary::parseFieldTemplates(m_fieldTemplates->templates()));
    }
    m_metadataMappings->setFields(fields);
}

void SettingsDialog::reloadFieldLibraries()
{
    if (!m_fieldLibrary) {
        return;
    }
    const QString current = m_fieldLibrary->currentData().toString();
    const QStringList roots = LibraryRegistry::roots();
    {
        const QSignalBlocker blocker(m_fieldLibrary);
        m_fieldLibrary->clear();
        for (const QString &root : roots) {
            m_fieldLibrary->addItem(QIcon::fromTheme(QStringLiteral("folder")), root, root);
            m_fieldLibrary->setItemData(m_fieldLibrary->count() - 1, root, Qt::ToolTipRole);
        }
        m_fieldLibrary->setCurrentIndex(std::max(0, int(m_fieldLibrary->findData(current))));
    }
    m_fieldLibrary->setEnabled(!roots.isEmpty());
    m_noFieldLibraries->setVisible(roots.isEmpty());
    m_fieldManager->setVisible(!roots.isEmpty());
    m_fieldManager->setLibrary(m_fieldLibrary->currentData().toString());
}

void SettingsDialog::reloadLibraries(const QString &select)
{
    if (!m_libraries) {
        return;
    }
    const QString selected = select.isEmpty() ? selectedLibrary() : select;
    m_libraries->clear();
    QTreeWidgetItem *current = nullptr;
    for (const QString &root : LibraryRegistry::roots()) {
        bool readOnly = false;
        QString state = TagLibrary::checkLocation(root, &readOnly);
        if (state.isEmpty()) {
            QString error;
            const TagLibrary::Library library = TagLibrary::Library::load(root, &error);
            if (library.isNull()) {
                state = error;
            } else if (readOnly || library.isReadOnly()) {
                state = i18nc("@item library state", "Read-only");
            } else {
                state = i18nc("@item library state", "Ready");
            }
        }
        auto *item = new QTreeWidgetItem(
            m_libraries,
            {root,
             TagLibrary::isPrivate(root) ? i18nc("@item library metadata location", "Private") : i18nc("@item library metadata location", "Library folder"),
             state});
        item->setData(0, Qt::UserRole, root);
        item->setIcon(0, QIcon::fromTheme(QStringLiteral("folder")));
        item->setToolTip(0, root);
        item->setToolTip(1, TagLibrary::documentPath(root));
        item->setToolTip(2, state);
        if (root == selected) {
            current = item;
        }
    }
    if (current) {
        m_libraries->setCurrentItem(current);
    }
    updateLibraryButtons();
    reloadFieldLibraries();
    reloadEmbeddedMetadataFields();
}

QString SettingsDialog::selectedLibrary() const
{
    const QList<QTreeWidgetItem *> items = m_libraries ? m_libraries->selectedItems() : QList<QTreeWidgetItem *>();
    return items.isEmpty() ? QString() : items.constFirst()->data(0, Qt::UserRole).toString();
}

void SettingsDialog::updateLibraryButtons()
{
    const QString root = selectedLibrary();
    m_removeLibrary->setEnabled(!root.isEmpty());
    const bool makePrivate = root.isEmpty() || !TagLibrary::isPrivate(root);
    m_moveLibraryDocument->setText(makePrivate ? i18nc("@action:button", "Keep Metadata Privately")
                                               : i18nc("@action:button", "Keep Metadata in Library Folder"));
    m_moveLibraryDocument->setIcon(QIcon::fromTheme(makePrivate ? QStringLiteral("security-high") : QStringLiteral("folder")));
    m_moveLibraryDocument->setToolTip(makePrivate ? i18nc("@info:tooltip", "Move the selected library's metadata to Plasma Opus's data folder")
                                                  : i18nc("@info:tooltip", "Move the selected library's metadata into the library folder"));
    m_moveLibraryDocument->setEnabled(!root.isEmpty());
}

void SettingsDialog::addLibrary()
{
    const QString folder = m_chooseLibraryFolder ? m_chooseLibraryFolder() : QString();
    if (folder.isEmpty()) {
        return;
    }
    const QString root = QDir::cleanPath(folder);
    if (LibraryRegistry::contains(root)) {
        reloadLibraries(root);
        return;
    }
    // The Privacy and Fields tabs' choices apply here even before they are saved, as the user sees them.
    TagLibrary::Storage preferred = TaggingSettings::newLibraryStorage();
    if (const auto *storage = findChild<QComboBox *>(QStringLiteral("kcfg_NewLibraryStorage"))) {
        preferred =
            storage->currentIndex() == Settings::EnumNewLibraryStorage::PrivateFolder ? TagLibrary::Storage::PrivateFolder : TagLibrary::Storage::LibraryFolder;
    }
    const TagLibrary::Storage storage = LibraryRegistry::storageFor(root, preferred);
    QList<TagLibrary::Field> fields = TaggingSettings::newLibraryFields();
    if (const auto *templates = findChild<FieldTemplateEditor *>(QStringLiteral("kcfg_NewLibraryFields"))) {
        fields = TagLibrary::parseFieldTemplates(templates->templates());
    }
    const LibraryConfirmations::Confirmation confirmation = LibraryConfirmations::create(root, storage, preferred);
    if (!m_confirmLibrary(confirmation)) {
        return;
    }
    if (const QString error = LibraryRegistry::create(root, storage, fields); !error.isEmpty()) {
        KMessageBox::error(this, error, confirmation.title);
        return;
    }
    reloadLibraries(root);
    Q_EMIT libraryChanged(root);
    Q_EMIT libraryAdded(root);
}

void SettingsDialog::removeLibrary()
{
    const QString root = selectedLibrary();
    if (root.isEmpty() || !m_confirmLibrary(LibraryConfirmations::remove(root))) {
        return;
    }
    LibraryRegistry::remove(root);
    reloadLibraries();
    Q_EMIT libraryChanged(root);
}

void SettingsDialog::moveLibraryDocument()
{
    const QString root = selectedLibrary();
    if (root.isEmpty()) {
        return;
    }
    const TagLibrary::Storage target = TagLibrary::isPrivate(root) ? TagLibrary::Storage::LibraryFolder : TagLibrary::Storage::PrivateFolder;
    const LibraryConfirmations::Confirmation confirmation = LibraryConfirmations::moveDocument(root, target);
    if (!m_confirmLibrary(confirmation)) {
        return;
    }
    if (const QString error = TagLibrary::moveDocument(root, target); !error.isEmpty()) {
        KMessageBox::error(this, error, confirmation.title);
    }
    reloadLibraries(root);
    Q_EMIT libraryChanged(root);
}
