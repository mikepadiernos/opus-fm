// SPDX-License-Identifier: GPL-3.0-or-later

// SettingsDialog: the Appearance pages: colours, style, effects, lines, fonts, spacing, branding, motion, style sheets and theme profiles.

#include "settingsdialog.h"

#include "appearancedefaults.h"
#include "appearancestyle.h"
#include "colorschemes.h"
#include "settings.h"
#include "settingseffect.h"
#include "settingswidgets.h"
#include "startuppresentation.h"
#include "systemsettingsmodule.h"
#include "themeprofiles.h"
#include "windoweffects.h"

#include <KColorButton>
#include <KLocalizedString>
#include <KMessageWidget>

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMetaProperty>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace
{
using SettingsWidgets::bound;
using SettingsWidgets::checkBox;
using SettingsWidgets::comboBox;
using SettingsWidgets::explainUnavailable;

/// Opens a verified System Settings module and reports missing modules or launch failures.
QPushButton *systemSettingsHandoffButton(const QString &text, const QString &name, const QString &module, QWidget *parent, QLabel *status)
{
    auto *button = new QPushButton(text, parent);
    button->setObjectName(name);
    SettingsEffect::mark(button, SettingsEffect::Kind::External, SettingsEffect::systemSettings());
    QObject::connect(button, &QPushButton::clicked, button, [module, status] {
        if (!SystemSettingsModule::isInstalled(module)) {
            status->setText(i18nc("@info %1 is a System Settings module", "The System Settings module %1 is not installed.", module));
            return;
        }
        const auto launchFailed = [status](const QString &) {
            status->setText(i18nc("@info", "Could not open the System Settings module."));
        };
        if (const QString error = SystemSettingsModule::open(module, {}, status, launchFailed); !error.isEmpty()) {
            launchFailed(error);
            return;
        }
        status->setText(i18nc("@info", "Opened System Settings. Changes there affect the desktop, not only Plasma Opus."));
    });
    return button;
}

/// A label that redraws its preview when its palette or style changes.
class PreviewLabel : public QLabel
{
public:
    using QLabel::QLabel;
    std::function<void()> refresh;

protected:
    void changeEvent(QEvent *event) override
    {
        QLabel::changeEvent(event);
        if (refresh && (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange)) {
            refresh();
        }
    }
};
}

QWidget *SettingsDialog::createColorSchemePage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    form->addRow(i18nc("@label:listbox", "Colour scheme:"), bound(m_colorScheme = new ColorSchemeCombo, QStringLiteral("ColorScheme"), "scheme"));
    m_accentColor = bound(new AccentColorChooser, QStringLiteral("AccentColor"), "accent");
    m_accentColor->setScheme(m_colorScheme->scheme());
    connect(m_colorScheme, &ColorSchemeCombo::schemeChanged, m_accentColor, [this] {
        m_accentColor->setScheme(m_colorScheme->scheme());
    });
    form->addRow(i18nc("@label", "Accent colour:"), m_accentColor);
    auto *tint = comboBox(QStringLiteral("PaneTint"),
                          {i18nc("@item:inlistbox pane tint", "No tint"),
                           i18nc("@item:inlistbox pane tint", "All panes"),
                           i18nc("@item:inlistbox pane tint", "Active pane"),
                           i18nc("@item:inlistbox pane tint", "Inactive pane")});
    auto *tintColor = new KColorButton;
    tintColor->setObjectName(QStringLiteral("kcfg_PaneTintColor"));
    tintColor->setAccessibleName(i18nc("@label", "Tint colour"));
    auto *tintStrength = new QSpinBox;
    tintStrength->setObjectName(QStringLiteral("kcfg_PaneTintStrength"));
    tintStrength->setRange(1, 50);
    tintStrength->setSuffix(i18nc("@item:valuesuffix percent", "%"));
    tintStrength->setToolTip(i18nc("@info:tooltip", "The tint is weakened when needed to keep text readable."));
    const auto updateTint = [tint, tintColor, tintStrength] {
        tintColor->setEnabled(tint->currentIndex() > 0);
        tintStrength->setEnabled(tint->currentIndex() > 0);
    };
    connect(tint, &QComboBox::currentIndexChanged, page, updateTint);
    explainUnavailable(tintColor, i18nc("@info:tooltip", "Available when Tint pane background isn't No tint"));
    explainUnavailable(tintStrength, i18nc("@info:tooltip", "Available when Tint pane background isn't No tint"));
    updateTint();
    form->addRow(i18nc("@label:listbox", "Tint pane background:"), tint);
    form->addRow(i18nc("@label", "Tint colour:"), tintColor);
    form->addRow(i18nc("@label:spinbox", "Tint strength:"), tintStrength);
    auto *tintNotice = createContrastNotice(QStringLiteral("paneTintContrastNotice"), true, page);
    form->addRow(QString(), tintNotice);
    const auto updateTintNotice = [this, tint, tintColor, tintStrength, tintNotice] {
        const int requested = tintStrength->value();
        const int effective = tint->currentIndex() > 0
            ? ColorSchemes::paneTintStrength(ColorSchemes::palette(m_colorScheme->scheme()), tintColor->color(), requested)
            : requested;
        if (effective >= requested) {
            tintNotice->hide();
            return;
        }
        tintNotice->setText(effective > 0 ? i18nc("@info",
                                                  "With the selected colour scheme, this tint is weakened to %1% so that text in file lists "
                                                  "stays readable.",
                                                  effective)
                                          : i18nc("@info",
                                                  "With the selected colour scheme, this tint is not shown, because any amount of it would "
                                                  "make text in file lists hard to read."));
        tintNotice->show();
    };
    connect(tint, &QComboBox::currentIndexChanged, page, updateTintNotice);
    connect(tintColor, &KColorButton::changed, page, updateTintNotice);
    connect(tintStrength, &QSpinBox::valueChanged, page, updateTintNotice);
    connect(m_colorScheme, &ColorSchemeCombo::schemeChanged, page, updateTintNotice);
    updateTintNotice();
    layout->addLayout(form);
    auto *notice = new QLabel(i18nc("@info",
                                    "The colour scheme applies only to Plasma Opus. Plasma's global colour scheme, widget style and window "
                                    "decoration theme are not changed. Follow the Plasma colour scheme to use the desktop's colours again."),
                              page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    auto *status = new QLabel(page);
    status->setObjectName(QStringLiteral("plasmaColorSchemeStatus"));
    status->setWordWrap(true);
    layout->addWidget(systemSettingsHandoffButton(i18nc("@action:button", "Configure Plasma colour scheme…"),
                                                  QStringLiteral("configurePlasmaColorScheme"),
                                                  QStringLiteral("kcm_colors"),
                                                  page,
                                                  status),
                      0,
                      Qt::AlignLeading);
    layout->addWidget(status);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createWidgetStylePage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    auto *style = bound(new WidgetStyleCombo(page), QStringLiteral("WidgetStyle"), "widgetStyle");
    form->addRow(i18nc("@label:listbox", "Application style:"), style);
    layout->addLayout(form);

    auto *unavailable = new QLabel(page);
    unavailable->setObjectName(QStringLiteral("widgetStyleUnavailable"));
    unavailable->setWordWrap(true);
    const auto updateUnavailable = [style, unavailable] {
        const QString selected = style->widgetStyle();
        const QString message = selected.isEmpty() || AppearanceStyle::widgetStyleAvailable(selected)
            ? QString()
            : i18nc("@info %1 is an unavailable widget style",
                    "The selected style %1 is not installed. Plasma's style remains active until the Qt style plugin becomes available.",
                    selected);
        unavailable->setText(message);
        unavailable->setVisible(!message.isEmpty());
    };
    connect(style, &WidgetStyleCombo::widgetStyleChanged, page, updateUnavailable);
    updateUnavailable();
    layout->addWidget(unavailable);

    auto *note = new QLabel(i18nc("@info",
                                  "This widget style applies only to Plasma Opus. It is not included in portable theme profiles or workspace "
                                  "appearance overrides. Plasma's colour scheme, Plasma style and window decorations are system-wide settings."),
                            page);
    note->setWordWrap(true);
    layout->addWidget(note);

    auto *status = new QLabel(page);
    status->setObjectName(QStringLiteral("plasmaStyleStatus"));
    status->setWordWrap(true);
    layout->addWidget(systemSettingsHandoffButton(i18nc("@action:button", "Configure Plasma application style…"),
                                                  QStringLiteral("configurePlasmaWidgetStyle"),
                                                  QStringLiteral("kcm_style"),
                                                  page,
                                                  status),
                      0,
                      Qt::AlignLeading);
    layout->addWidget(systemSettingsHandoffButton(i18nc("@action:button", "Configure Plasma style…"),
                                                  QStringLiteral("configurePlasmaStyle"),
                                                  QStringLiteral("kcm_desktoptheme"),
                                                  page,
                                                  status),
                      0,
                      Qt::AlignLeading);
    layout->addWidget(systemSettingsHandoffButton(i18nc("@action:button", "Configure window decorations…"),
                                                  QStringLiteral("configureWindowDecorations"),
                                                  QStringLiteral("kcm_kwindecoration"),
                                                  page,
                                                  status),
                      0,
                      Qt::AlignLeading);
    layout->addWidget(status);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createCustomColorsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *notice = new QLabel(i18nc("@info",
                                    "Override palette roles of the selected colour scheme. Unchecked roles use the scheme's colour. The preview "
                                    "updates as you edit; Revert or Cancel discards changes that have not been applied."),
                              page);
    notice->setWordWrap(true);
    layout->addWidget(notice);
    auto *editor = bound(new ColorPaletteEditor, QStringLiteral("CustomColors"), "colors");
    editor->setScheme(m_colorScheme->scheme());
    editor->setAccent(m_accentColor->accent());
    connect(m_colorScheme, &ColorSchemeCombo::schemeChanged, editor, [this, editor] {
        editor->setScheme(m_colorScheme->scheme());
    });
    connect(m_accentColor, &AccentColorChooser::accentChanged, editor, [this, editor] {
        editor->setAccent(m_accentColor->accent());
    });
    layout->addWidget(editor, 1);
    return page;
}

QWidget *SettingsDialog::createEffectsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    auto *blur = checkBox(QStringLiteral("BackgroundBlur"), i18nc("@option:check", "Blur the desktop behind translucent backgrounds"));
    blur->setToolTip(i18nc("@info:tooltip", "Uses KWin's blur effect; its strength follows the Blur settings in Desktop Effects."));
    form->addRow(i18nc("@title:group", "Background:"), blur);
    const auto opacity = [](const QString &entry) {
        auto *spin = new QSpinBox;
        spin->setObjectName(QStringLiteral("kcfg_") + entry);
        spin->setRange(20, 100);
        spin->setSuffix(i18nc("@item:valuesuffix percent", "%"));
        return spin;
    };
    auto *windowOpacity = opacity(QStringLiteral("WindowOpacity"));
    auto *paneOpacity = opacity(QStringLiteral("PaneOpacity"));
    auto *panelOpacity = opacity(QStringLiteral("PanelOpacity"));
    form->addRow(i18nc("@label:spinbox", "Window opacity:"), windowOpacity);
    form->addRow(i18nc("@label:spinbox", "Pane opacity:"), paneOpacity);
    form->addRow(i18nc("@label:spinbox", "Panel opacity:"), panelOpacity);
    auto *corners = comboBox(QStringLiteral("CornerRadius"),
                             {i18nc("@item:inlistbox corner radius", "Follow widget style"),
                              i18nc("@item:inlistbox corner radius", "Square"),
                              i18nc("@item:inlistbox corner radius", "Small"),
                              i18nc("@item:inlistbox corner radius", "Medium"),
                              i18nc("@item:inlistbox corner radius", "Large"),
                              i18nc("@item:inlistbox corner radius", "Custom")});
    corners->setToolTip(
        i18nc("@info:tooltip", "Applies one radius to item highlights, cards, buttons, combo boxes, input fields, tabs, tooltips and framed panels."));
    m_cornerRadius = corners;
    auto *customCorners = new QSpinBox;
    customCorners->setObjectName(QStringLiteral("kcfg_CustomCornerRadius"));
    customCorners->setRange(0, 24);
    customCorners->setSuffix(i18nc("@item:valuesuffix logical pixels", " px"));
    customCorners->setAccessibleName(i18nc("@label:spinbox", "Custom corner radius"));
    const auto updateCorners = [corners, customCorners] {
        customCorners->setEnabled(corners->currentIndex() == Settings::EnumCornerRadius::Custom);
    };
    connect(corners, &QComboBox::currentIndexChanged, page, updateCorners);
    explainUnavailable(customCorners, i18nc("@info:tooltip", "Available when Corner radius is Custom"));
    updateCorners();
    auto *cornerRow = new QHBoxLayout;
    cornerRow->addWidget(corners);
    cornerRow->addWidget(customCorners);
    cornerRow->addStretch();
    form->addRow(i18nc("@label:listbox", "Corner radius:"), cornerRow);
    layout->addLayout(form);
    auto *explanation = new QLabel(i18nc("@info",
                                         "Only backgrounds become translucent; text, icons and selections stay opaque. Panes and panels are "
                                         "drawn over the window background, so they are never more transparent than the window."),
                                   page);
    explanation->setWordWrap(true);
    layout->addWidget(explanation);
    auto *notice = new KMessageWidget(page);
    notice->setObjectName(QStringLiteral("windowEffectsNotice"));
    notice->setMessageType(KMessageWidget::Information);
    notice->setCloseButtonVisible(false);
    notice->setWordWrap(true);
    notice->hide();
    layout->addWidget(notice);
    const auto updateNotice = [this, blur, windowOpacity, paneOpacity, panelOpacity, notice] {
        const bool translucency = windowOpacity->value() < 100 || paneOpacity->value() < 100 || panelOpacity->value() < 100;
        const QString reason = WindowEffects::unavailableReason(parentWidget(), blur->isChecked(), translucency);
        notice->setText(reason);
        notice->setVisible(!reason.isEmpty());
    };
    connect(blur, &QCheckBox::toggled, page, updateNotice);
    for (QSpinBox *spin : {windowOpacity, paneOpacity, panelOpacity}) {
        connect(spin, &QSpinBox::valueChanged, page, updateNotice);
    }
    updateNotice();
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createLinesPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    auto *dividers = comboBox(
        QStringLiteral("Dividers"),
        {i18nc("@item:inlistbox dividers", "Follow widget style"), i18nc("@item:inlistbox dividers", "Thin"), i18nc("@item:inlistbox dividers", "Hidden")});
    dividers->setToolTip(
        i18nc("@info:tooltip",
              "Applies to decorative splitter handles, panel and toolbar separators, header and grid lines, and pane, panel and dialog frames. "
              "Focus, selection and active-tab indicators remain visible."));
    form->addRow(i18nc("@label:listbox", "Dividers:"), dividers);
    auto *reveal = checkBox(QStringLiteral("RevealDividersOnHover"), i18nc("@option:check", "Show hidden dividers under the pointer"));
    form->addRow(QString(), reveal);
    const auto updateReveal = [dividers, reveal] {
        reveal->setEnabled(dividers->currentIndex() == Settings::EnumDividers::Hidden);
    };
    connect(dividers, &QComboBox::currentIndexChanged, page, updateReveal);
    explainUnavailable(reveal, i18nc("@info:tooltip", "Available when Dividers is Hidden"));
    updateReveal();
    auto *treeLines = comboBox(QStringLiteral("TreeLines"),
                               {i18nc("@item:inlistbox tree lines", "Follow widget style"),
                                i18nc("@item:inlistbox tree lines", "Hidden"),
                                i18nc("@item:inlistbox tree lines", "Solid"),
                                i18nc("@item:inlistbox tree lines", "Dotted")});
    form->addRow(i18nc("@label:listbox", "Tree lines:"), treeLines);
    auto *lineColors = comboBox(QStringLiteral("TreeLineColors"),
                                {i18nc("@item:inlistbox tree line colours", "Neutral"),
                                 i18nc("@item:inlistbox tree line colours", "Single colour"),
                                 i18nc("@item:inlistbox tree line colours", "By nesting depth"),
                                 i18nc("@item:inlistbox tree line colours", "By folder colour")});
    lineColors->setToolTip(i18nc("@info:tooltip", "Applies to solid and dotted tree lines. Folders without a colour use the neutral line colour."));
    form->addRow(i18nc("@label:listbox", "Tree line colours:"), lineColors);
    auto *lineColor = new KColorButton;
    lineColor->setObjectName(QStringLiteral("kcfg_TreeLineColor"));
    lineColor->setAccessibleName(i18nc("@label", "Tree line colour"));
    form->addRow(i18nc("@label", "Line colour:"), lineColor);
    auto *linePalette = bound(new ColorListEditor, QStringLiteral("TreeLinePalette"), "colors");
    form->addRow(i18nc("@label", "Depth colours:"), linePalette);
    auto *lineNotice = createContrastNotice(QStringLiteral("treeLineContrastNotice"), true, page);
    form->addRow(QString(), lineNotice);
    const auto updateLineColors = [this, treeLines, lineColors, lineColor, linePalette, lineNotice] {
        // Colours apply only to the lines Plasma Opus draws itself.
        const bool drawn = treeLines->currentIndex() == Settings::EnumTreeLines::Solid || treeLines->currentIndex() == Settings::EnumTreeLines::Dotted;
        lineColors->setEnabled(drawn);
        const bool single = drawn && lineColors->currentIndex() == Settings::EnumTreeLineColors::Single;
        lineColor->setEnabled(single);
        linePalette->setEnabled(drawn && lineColors->currentIndex() == Settings::EnumTreeLineColors::Depth);
        const QColor background = ColorSchemes::palette(m_colorScheme->scheme()).color(QPalette::Active, QPalette::Base);
        linePalette->setBackground(background);
        lineNotice->setText(i18nc("@info", "This line colour is darkened or lightened to stay visible against the view background."));
        lineNotice->setVisible(single && ColorSchemes::contrastRatio(lineColor->color(), background) < 3.0);
    };
    connect(treeLines, &QComboBox::currentIndexChanged, page, updateLineColors);
    connect(lineColors, &QComboBox::currentIndexChanged, page, updateLineColors);
    connect(lineColor, &KColorButton::changed, page, updateLineColors);
    connect(m_colorScheme, &ColorSchemeCombo::schemeChanged, page, updateLineColors);
    explainUnavailable(lineColors, i18nc("@info:tooltip", "Available when Tree lines is Solid or Dotted"));
    explainUnavailable(lineColor, i18nc("@info:tooltip", "Available when Tree line colours is Single colour, with solid or dotted tree lines"));
    explainUnavailable(linePalette, i18nc("@info:tooltip", "Available when Tree line colours is By nesting depth, with solid or dotted tree lines"));
    updateLineColors();
    layout->addLayout(form);
    auto *explanation = new QLabel(i18nc("@info",
                                         "Hidden splitters can still be dragged, change the pointer shape and can be moved with the Move Pane "
                                         "Divider actions. Keyboard focus, selected items and active-tab indicators remain visible. Change item "
                                         "selection and focus under Highlights, or the active-tab indicator under Tabs and Status Bars. Reset "
                                         "Pane and Panel Sizes restores their default positions."),
                                   page);
    explanation->setWordWrap(true);
    layout->addWidget(explanation);
    auto *colorNote = new QLabel(i18nc("@info",
                                       "Tree line positions show nesting; colours only supplement them. Colours that are too close to the view or "
                                       "selection background are darkened or lightened to stay visible."),
                                 page);
    colorNote->setWordWrap(true);
    layout->addWidget(colorNote);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createHighlightsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    form->addRow(i18nc("@label:listbox", "Selection:"),
                 comboBox(QStringLiteral("SelectionStyle"),
                          {i18nc("@item:inlistbox selection style", "Follow widget style"),
                           i18nc("@item:inlistbox selection style", "Filled"),
                           i18nc("@item:inlistbox selection style", "Outlined"),
                           i18nc("@item:inlistbox selection style", "Rounded"),
                           i18nc("@item:inlistbox selection style", "Accent bar")}));
    form->addRow(i18nc("@title:group", "Highlight:"), checkBox(QStringLiteral("HoverHighlight"), i18nc("@option:check", "Items under the pointer")));
    form->addRow(i18nc("@title:group", "Details view:"), checkBox(QStringLiteral("StripeDetailsRows"), i18nc("@option:check", "Alternate row backgrounds")));
    layout->addLayout(form);
    auto *note = new QLabel(i18nc("@info",
                                  "With a selection style other than the widget style's, the current item has a dashed outline, so keyboard "
                                  "focus stays visible with and without a selection. Outlined and accent bar selections keep the normal text "
                                  "colour; views whose text would not be readable on them use a filled selection instead."),
                            page);
    note->setWordWrap(true);
    layout->addWidget(note);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createFolderColorsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    form->addRow(i18nc("@label:listbox", "Show folder colours as:"),
                 comboBox(QStringLiteral("FolderColorStyle"),
                          {i18nc("@item:inlistbox folder colour style", "Coloured icons"),
                           i18nc("@item:inlistbox folder colour style", "Badges on icons"),
                           i18nc("@item:inlistbox folder colour style", "Coloured names"),
                           i18nc("@item:inlistbox folder colour style", "Hidden")}));
    layout->addLayout(form);
    layout->addWidget(checkBox(QStringLiteral("FolderIconsFollowAccent"), i18nc("@option:check", "Folder icons follow the accent colour")));
    auto *note = new QLabel(i18nc("@info",
                                  "Folder colours are set with Folder Appearance and shown in file lists, the folder tree, Places, tabs and the "
                                  "abbreviated location bar. Coloured icons use the icon theme's coloured folders where it has them and tint "
                                  "other icons. Coloured names are darkened or lightened to stay readable. Folders without a colour of "
                                  "their own follow the accent colour, also with icon themes whose folders keep their own colour."),
                            page);
    note->setWordWrap(true);
    layout->addWidget(note);
    auto *rulesLabel = new QLabel(i18nc("@label", "Rules for folders without their own colour, checked in order:"), page);
    rulesLabel->setWordWrap(true);
    layout->addWidget(rulesLabel);
    auto *rules = bound(new FolderColorRuleEditor(page), QStringLiteral("FolderColorRules"), "rules");
    rulesLabel->setBuddy(rules);
    layout->addWidget(rules, 1);
    auto *rulesNote = new QLabel(i18nc("@info",
                                       "A folder's own colour takes precedence over rules, and the first matching rule wins. Rules only change how "
                                       "folders are shown; they never change the folders or their contents."),
                                 page);
    rulesNote->setWordWrap(true);
    layout->addWidget(rulesNote);
    return page;
}

QWidget *SettingsDialog::createFontsPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    const QList<std::tuple<QString, QString, QString>> areas{
        {QStringLiteral("FileListFont"), i18nc("@label", "File lists:"), i18nc("@label", "File list font")},
        {QStringLiteral("FolderTreeFont"), i18nc("@label", "Folder tree:"), i18nc("@label", "Folder tree font")},
        {QStringLiteral("TabFont"), i18nc("@label", "Tabs:"), i18nc("@label", "Tab font")},
        {QStringLiteral("StatusBarFont"), i18nc("@label", "Status bars:"), i18nc("@label", "Status bar font")},
    };
    for (const auto &[entry, label, name] : areas) {
        form->addRow(label, bound(new FontOverrideChooser(name), entry, "fontSetting"));
    }
    layout->addLayout(form);
    auto *note = new QLabel(i18nc("@info",
                                  "Areas without a custom font follow Plasma's General font. Custom fonts are stored in points, so they "
                                  "scale with the display like Plasma's fonts. File lists include their column headers."),
                            page);
    note->setWordWrap(true);
    layout->addWidget(note);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createSpacingPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    auto *scale = new QSpinBox;
    scale->setObjectName(QStringLiteral("kcfg_SpacingScale"));
    scale->setRange(50, 200);
    scale->setSingleStep(10);
    scale->setSuffix(i18nc("@item:valuesuffix percent", "%"));
    scale->setToolTip(i18nc("@info:tooltip", "100% follows the spacing of Plasma's widget style."));
    form->addRow(i18nc("@label:spinbox", "Spacing scale:"), scale);
    layout->addLayout(form);
    auto *note = new QLabel(i18nc("@info",
                                  "Scales the padding and spacing of toolbars, tabs, panels and status bars. Bars with a Compact, Very "
                                  "compact or Custom bar density keep that spacing, and file lists keep their item density."),
                            page);
    note->setWordWrap(true);
    layout->addWidget(note);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createBarStylePage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    auto *shape = comboBox(QStringLiteral("TabShape"),
                           {i18nc("@item:inlistbox tab shape", "Follow widget style"),
                            i18nc("@item:inlistbox tab shape", "Rounded"),
                            i18nc("@item:inlistbox tab shape", "Square"),
                            i18nc("@item:inlistbox tab shape", "Flat"),
                            i18nc("@item:inlistbox tab shape", "Dark accent")});
    auto *indicator = comboBox(QStringLiteral("TabIndicator"),
                               {i18nc("@item:inlistbox active tab indicator", "Line"),
                                i18nc("@item:inlistbox active tab indicator", "Thick line"),
                                i18nc("@item:inlistbox active tab indicator", "None")});
    // Tabs that follow the widget style are drawn rounded, with the indicator,
    // when the corner radius does not follow the widget style.
    QComboBox *corners = m_cornerRadius;
    const auto updateIndicator = [shape, indicator, corners] {
        indicator->setEnabled(shape->currentIndex() != Settings::EnumTabShape::Accent
                              && (shape->currentIndex() != Settings::EnumTabShape::FollowStyle
                                  || (corners && corners->currentIndex() != Settings::EnumCornerRadius::FollowStyle)));
    };
    connect(shape, &QComboBox::currentIndexChanged, page, updateIndicator);
    explainUnavailable(indicator, i18nc("@info:tooltip", "Available for custom tab shapes, except Dark accent, and when a custom corner radius is used"));
    if (corners) {
        connect(corners, &QComboBox::currentIndexChanged, page, updateIndicator);
    }
    updateIndicator();
    form->addRow(i18nc("@label:listbox", "Tab shape:"), shape);
    form->addRow(i18nc("@label:listbox", "Active tab indicator:"), indicator);
    form->addRow(i18nc("@label:listbox", "Tab colours:"),
                 comboBox(QStringLiteral("TabColorStrength"),
                          {i18nc("@item:inlistbox tab colour strength", "Coloured text"),
                           i18nc("@item:inlistbox tab colour strength", "Light tint"),
                           i18nc("@item:inlistbox tab colour strength", "Strong fill")}));
    form->addRow(i18nc("@label:listbox", "Status bars:"),
                 comboBox(QStringLiteral("StatusBarStyle"),
                          {i18nc("@item:inlistbox status bar style", "Follow widget style"),
                           i18nc("@item:inlistbox status bar style", "Separated"),
                           i18nc("@item:inlistbox status bar style", "Shaded")}));
    layout->addLayout(form);
    auto *note = new QLabel(i18nc("@info",
                                  "Rounded tabs use the corner radius from Effects, and tabs that follow the widget style are drawn "
                                  "rounded when that corner radius does not. Dark accent tabs use a filled active background, while "
                                  "flat tabs always keep an indicator on the active tab. "
                                  "Tab colours are chosen from a tab's context menu and shown when folder-based tab colours are enabled "
                                  "in Interface settings; text on tinted and filled tabs is adjusted to stay readable."),
                            page);
    note->setWordWrap(true);
    layout->addWidget(note);
    layout->addStretch();
    return page;
}

QWidget *SettingsDialog::createBrandingPresentationPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    QCheckBox *enabled =
        checkBox(QStringLiteral("StartupPresentation"), i18nc("@option:check", "Show a brief presentation of the logo and version at startup"));
    QComboBox *variant = comboBox(QStringLiteral("LogoVariant"),
                                  {i18nc("@item:inlistbox logo variant", "Match the colour scheme"),
                                   i18nc("@item:inlistbox logo variant", "Dark text on a light card"),
                                   i18nc("@item:inlistbox logo variant", "Light text on a dark card")});
    form->addRow(i18nc("@title:group", "Startup:"), enabled);
    form->addRow(i18nc("@label:listbox", "Logo:"), variant);
    layout->addLayout(form);

    auto *preview = new PreviewLabel(page);
    preview->setObjectName(QStringLiteral("brandingPreview"));
    preview->setAlignment(Qt::AlignCenter);
    layout->addWidget(preview);

    auto *note = new QLabel(i18nc("@info",
                                  "The presentation appears over the main window after it opens and hides itself after a moment. It never "
                                  "delays or blocks startup: the window can be used while it shows, and any key, click or scroll dismisses it. "
                                  "It fades only when animations are on, and uses the colour scheme instead of the logo choice while Plasma "
                                  "asks for high contrast. The application name, icon and About dialog stay the same."),
                            page);
    note->setWordWrap(true);
    layout->addWidget(note);
    layout->addStretch();

    const auto update = [enabled, variant, preview] {
        variant->setEnabled(enabled->isChecked());
        preview->setEnabled(enabled->isChecked());
        const auto logoVariant = static_cast<Branding::LogoVariant>(std::max(variant->currentIndex(), 0));
        constexpr int PreviewWidth = 320;
        const QPixmap card =
            StartupPresentation::preview(logoVariant, preview->palette(), ColorSchemes::highContrastPreferred(), PreviewWidth, preview->devicePixelRatioF());
        preview->setPixmap(card);
        preview->setAccessibleName(i18nc("@info accessible name", "Presentation preview: %1", variant->currentText()));
    };
    connect(enabled, &QCheckBox::toggled, page, update);
    explainUnavailable(variant, i18nc("@info:tooltip", "Available when Show a brief presentation of the logo and version at startup is on"));
    connect(variant, &QComboBox::currentIndexChanged, page, update);
    preview->refresh = update;
    update();
    return page;
}

QWidget *SettingsDialog::createMotionPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QFormLayout;
    form->addRow(i18nc("@label:listbox", "Animations:"),
                 comboBox(QStringLiteral("Animations"),
                          {i18nc("@item:inlistbox animation speed", "Follow Plasma"),
                           i18nc("@item:inlistbox animation speed", "Reduced"),
                           i18nc("@item:inlistbox animation speed", "Off")}));
    form->addRow(i18nc("@title:group", "High contrast:"),
                 checkBox(QStringLiteral("SuspendEffectsInHighContrast"),
                          i18nc("@option:check", "Suspend blur, translucency, tints, custom corners and the stylesheet")));
    layout->addLayout(form);
    auto *note = new QLabel(i18nc("@info",
                                  "Follow Plasma uses the animation speed from System Settings. Reduced halves transitions such as "
                                  "places appearing and disappearing, and moves panels without animation. Off turns these transitions off. "
                                  "Animations drawn by the widget style itself, such as button hover fades, follow Plasma."),
                            page);
    note->setWordWrap(true);
    layout->addWidget(note);
    auto *contrastNote =
        new QLabel(i18nc("@info",
                         "When Plasma asks for high contrast, Plasma Opus always follows the Plasma colour scheme. With the "
                         "option above, it also makes backgrounds opaque, removes blur and pane tints, uses the widget style's "
                         "corners, shows tab colours as text only and removes the custom stylesheet, until high contrast is turned off again."),
                   page);
    contrastNote->setWordWrap(true);
    layout->addWidget(contrastNote);
    if (ColorSchemes::highContrastPreferred()) {
        auto *active = new KMessageWidget(i18nc("@info", "Plasma currently asks for high contrast."), page);
        active->setObjectName(QStringLiteral("highContrastActive"));
        active->setMessageType(KMessageWidget::Information);
        active->setCloseButtonVisible(false);
        layout->addWidget(active);
    }
    auto *resetRow = new QHBoxLayout;
    auto *reset = new QPushButton(QIcon::fromTheme(QStringLiteral("edit-reset")), i18nc("@action:button", "Reset Appearance to Defaults"), page);
    reset->setObjectName(QStringLiteral("resetAppearance"));
    reset->setToolTip(i18nc("@info:tooltip",
                            "Sets every Themes option to its default. Folder colour rules are kept. Apply or OK saves the change; "
                            "Cancel discards it."));
    connect(reset, &QPushButton::clicked, this, [this] {
        if (m_confirm(i18nc("@info",
                            "Reset every Themes option to its default? Folder colour rules and saved theme profiles are kept, "
                            "and Cancel in this dialog still discards the change."))) {
            resetAppearanceToDefaults();
        }
    });
    resetRow->addWidget(reset);
    resetRow->addStretch();
    layout->addLayout(resetRow);
    auto *resetNote = new QLabel(i18nc("@info",
                                       "You can also reset the appearance by starting Plasma Opus with --reset-appearance, for example when "
                                       "its window is hard to use. Start it with --no-workspace-appearance to ignore appearance options "
                                       "attached to workspaces for that session."),
                                 page);
    resetNote->setWordWrap(true);
    layout->addWidget(resetNote);
    layout->addStretch();
    return page;
}

void SettingsDialog::resetAppearanceToDefaults()
{
    QVariantMap values;
    const QStringList kept = AppearanceDefaults::keptEntries();
    const KConfigSkeletonItem::List items = Settings::self()->items();
    for (const KConfigSkeletonItem *item : items) {
        if (item->group() == QLatin1String(AppearanceDefaults::Group) && !kept.contains(item->name())) {
            values.insert(item->name(), item->getDefault());
        }
    }
    setAppearanceValues(values);
}

QVariantMap SettingsDialog::appearanceValues() const
{
    QVariantMap values;
    for (const QString &name : ThemeProfiles::entries(Settings::self())) {
        const auto *editor = findChild<QWidget *>(QStringLiteral("kcfg_") + name);
        if (!editor) {
            values.insert(name, Settings::self()->findItem(name)->property());
        } else if (const QByteArray property = editor->property("kcfg_property").toByteArray(); !property.isEmpty()) {
            values.insert(name, editor->property(property.constData()));
        } else if (const auto *combo = qobject_cast<const QComboBox *>(editor)) {
            values.insert(name, combo->currentIndex());
        } else if (const QMetaProperty user = editor->metaObject()->userProperty(); user.isValid()) {
            values.insert(name, user.read(editor));
        }
    }
    return values;
}

void SettingsDialog::setAppearanceValues(const QVariantMap &values)
{
    setEditorValues(values);
}

QWidget *SettingsDialog::createStyleSheetPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(checkBox(QStringLiteral("UseCustomStyleSheet"), i18nc("@option:check", "Apply a custom Qt stylesheet")));
    auto *note = new QLabel(i18nc("@info",
                                  "Qt Style Sheets are a CSS-like subset for Qt widgets, not full web CSS. The stylesheet applies to Plasma "
                                  "Opus windows and their dialogs after every other Themes option, and is refused if Qt cannot read it. "
                                  "For safety, only images built into Plasma Opus (url(:/…)) can be used, and @import and qproperty- "
                                  "are refused. If a window becomes hard to use, start Plasma Opus with --reset-appearance."),
                            page);
    note->setWordWrap(true);
    layout->addWidget(note);
    layout->addWidget(bound(new StyleSheetEditor(page), QStringLiteral("CustomStyleSheet"), "sheet"), 1);
    return page;
}

QWidget *SettingsDialog::createThemeProfilesPage()
{
    auto *manager = new ThemeProfileManager({[this] {
                                                 return appearanceValues();
                                             },
                                             [this](const QVariantMap &values) {
                                                 setAppearanceValues(values);
                                             },
                                             [this] {
                                                 resetAppearanceToDefaults();
                                             }});
    manager->setObjectName(QStringLiteral("themeProfileManager"));
    return manager;
}
