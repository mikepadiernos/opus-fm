// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsdefaults.h"

#include <KConfigDialogManager>
#include <KCoreConfigSkeleton>

#include <QWidget>

/// A manager without widgets of its own, used only for its value conversions.
class SettingsWidgetValues::Access : public KConfigDialogManager
{
public:
    Access(QWidget *owner, KCoreConfigSkeleton *settings)
        : KConfigDialogManager(owner, settings)
    {
    }

    using KConfigDialogManager::property;
    using KConfigDialogManager::setProperty;
};

SettingsWidgetValues::SettingsWidgetValues(KCoreConfigSkeleton *settings)
    : m_settings(settings)
    , m_owner(std::make_unique<QWidget>())
    , m_access(std::make_unique<Access>(m_owner.get(), settings))
{
}

SettingsWidgetValues::~SettingsWidgetValues()
{
    // The manager is a child of its owner, so it goes first.
    m_access.reset();
}

QList<QWidget *> SettingsWidgetValues::bound(const QWidget *scope) const
{
    QList<QWidget *> widgets;
    if (!scope) {
        return widgets;
    }
    const auto children = scope->findChildren<QWidget *>();
    for (QWidget *child : children) {
        const QString name = child->objectName();
        if (name.startsWith(QLatin1String("kcfg_")) && m_settings->findItem(name.mid(5))) {
            widgets.append(child);
        }
    }
    return widgets;
}

bool SettingsWidgetValues::isEdited(QWidget *widget) const
{
    const KConfigSkeletonItem *item = m_settings->findItem(widget->objectName().mid(5));
    return item && !item->isEqual(m_access->property(widget));
}

void SettingsWidgetValues::showDefault(QWidget *widget) const
{
    if (const KConfigSkeletonItem *item = m_settings->findItem(widget->objectName().mid(5))) {
        m_access->setProperty(widget, item->getDefault());
    }
}
