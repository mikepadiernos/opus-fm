// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsscopenotes.h"
#include "settingshelp.h"
#include "settingsscope.h"
#include "tooltipnote.h"

#include <KCoreConfigSkeleton>
#include <KLocalizedString>
#include <KMessageWidget>

#include <QBoxLayout>
#include <QFormLayout>
#include <QHash>
#include <QList>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTabWidget>

namespace
{
const char *const ScopeNote = "settingsScope";
const char *const ActiveNote = "settingsScopeActive";
const char *const ImpactNote = "settingsImpact";
const char *const HelpNote = "settingsHelp";

QString noticeName()
{
    return QStringLiteral("workspaceOverrideNotice");
}

QWidget *control(QWidget *root, const QString &entry)
{
    return root->findChild<QWidget *>(QStringLiteral("kcfg_") + entry);
}

/// The tab of a tab widget that holds @p widget, nearest first; null outside tabs.
QWidget *tabOf(QWidget *widget, const QWidget *root)
{
    for (QWidget *page = widget; page && page != root; page = page->parentWidget()) {
        const auto *stack = qobject_cast<const QStackedWidget *>(page->parentWidget());
        if (stack && qobject_cast<const QTabWidget *>(stack->parentWidget())) {
            return page;
        }
    }
    return nullptr;
}

/// Puts @p notice above everything else on @p tab; false when its layout can't hold it.
bool insertAtTop(QWidget *tab, QWidget *notice)
{
    if (auto *scroll = qobject_cast<QScrollArea *>(tab); scroll && scroll->widget()) {
        tab = scroll->widget();
    }
    if (auto *box = qobject_cast<QBoxLayout *>(tab->layout())) {
        box->insertWidget(0, notice);
        return true;
    }
    if (auto *form = qobject_cast<QFormLayout *>(tab->layout())) {
        form->insertRow(0, notice);
        return true;
    }
    return false;
}
}

namespace SettingsScopeNotes
{
void explainHelp(QWidget *root, const KCoreConfigSkeleton *settings)
{
    const QHash<QString, QString> help = SettingsHelp::help(settings);
    for (auto it = help.cbegin(); it != help.cend(); ++it) {
        if (QWidget *widget = control(root, it.key())) {
            widget->setProperty(HelpNote, it.key());
            TooltipNote::set(widget, QLatin1String(HelpNote), it.value());
        }
    }
}

void explain(QWidget *root, const KCoreConfigSkeleton *settings)
{
    const QHash<QString, QList<SettingsScope::Source>> sources = SettingsScope::sources(settings);
    for (auto it = sources.cbegin(); it != sources.cend(); ++it) {
        if (QWidget *widget = control(root, it.key())) {
            widget->setProperty(ScopeNote, it.key());
            TooltipNote::set(widget, QLatin1String(ScopeNote), SettingsScope::explain(it.value()));
        }
    }
}

void explainImpact(QWidget *root, const KCoreConfigSkeleton *settings)
{
    const QHash<QString, SettingsImpact::Impact> impacts = SettingsImpact::impacts(settings);
    for (auto it = impacts.cbegin(); it != impacts.cend(); ++it) {
        if (QWidget *widget = control(root, it.key())) {
            noteImpact(widget, it.value());
        }
    }
}

void noteImpact(QWidget *widget, SettingsImpact::Impact impact)
{
    widget->setProperty(ImpactNote, int(impact));
    TooltipNote::set(widget, QLatin1String(ImpactNote), SettingsImpact::describe(impact));
}

void showActive(QWidget *root, const QVariantMap &layer, const QString &workspace)
{
    const auto marked = root->findChildren<QWidget *>();
    for (QWidget *widget : marked) {
        if (widget->property(ActiveNote).toBool()) {
            widget->setProperty(ActiveNote, QVariant());
            TooltipNote::set(widget, QLatin1String(ActiveNote), QString());
        }
    }
    const auto notices = root->findChildren<KMessageWidget *>(noticeName());
    for (KMessageWidget *notice : notices) {
        delete notice;
    }
    if (layer.isEmpty()) {
        return;
    }

    const QString note = workspace.isEmpty()
        ? i18nc("@info:tooltip",
                "The active workspace overrides this now. This shows the saved default, which applies without the workspace; the window uses the "
                "workspace's value.")
        : i18nc("@info:tooltip %1 is a workspace name",
                "%1, the active workspace, overrides this now. This shows the saved default, which applies without the workspace; the window "
                "uses the workspace's value.",
                workspace);
    QList<QWidget *> tabs;
    QHash<QWidget *, int> overridden;
    for (auto it = layer.cbegin(); it != layer.cend(); ++it) {
        QWidget *widget = control(root, it.key());
        if (!widget) {
            continue;
        }
        widget->setProperty(ActiveNote, true);
        TooltipNote::set(widget, QLatin1String(ActiveNote), note);
        if (QWidget *tab = tabOf(widget, root)) {
            if (!overridden.contains(tab)) {
                tabs.append(tab);
            }
            ++overridden[tab];
        }
    }
    for (QWidget *tab : std::as_const(tabs)) {
        const int count = overridden.value(tab);
        auto *notice = new KMessageWidget;
        notice->setObjectName(noticeName());
        notice->setMessageType(KMessageWidget::Information);
        notice->setWordWrap(true);
        notice->setCloseButtonVisible(false);
        notice->setText(workspace.isEmpty()
                            ? i18ncp("@info",
                                     "The active workspace overrides %1 setting on this tab. It shows the saved default, and changing it changes "
                                     "the default, not the workspace; its tooltip says which.",
                                     "The active workspace overrides %1 settings on this tab. They show the saved defaults, and changing them "
                                     "changes the defaults, not the workspace; their tooltips say which.",
                                     count)
                            : i18ncp("@info %2 is a workspace name",
                                     "%2, the active workspace, overrides %1 setting on this tab. It shows the saved default, and changing it "
                                     "changes the default, not the workspace; its tooltip says which.",
                                     "%2, the active workspace, overrides %1 settings on this tab. They show the saved defaults, and changing "
                                     "them changes the defaults, not the workspace; their tooltips say which.",
                                     count,
                                     workspace));
        if (!insertAtTop(tab, notice)) {
            delete notice;
        }
    }
}
}
