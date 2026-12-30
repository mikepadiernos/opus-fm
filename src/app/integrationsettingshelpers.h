// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

// Widgets and helpers shared by the integration pages of Preferences.

#include <KMessageWidget>

#include <QGroupBox>
#include <QList>
#include <QString>

#include <functional>

class QHBoxLayout;
class QLabel;
class QPushButton;
class QShowEvent;

namespace IntegrationSettings
{
/**
 * The window that owns the process-wide services, such as the tray icon and
 * cloud sync. A window opened for a moved tab names the first window.
 */
QObject *serviceOwner(QWidget *parent);

/// A group of integration controls that reads their status again whenever it is shown.
class StatusGroup : public QGroupBox
{
public:
    using QGroupBox::QGroupBox;
    std::function<void()> refresh;

    /// Refreshes now if the group is on screen; otherwise showEvent() does when
    /// it is. Groups whose status is slow to read use this, so building and
    /// loading the dialog doesn't read it for pages that aren't shown (#752).
    void refreshIfShown()
    {
        if (refresh && isVisible()) {
            refresh();
        }
    }

protected:
    void showEvent(QShowEvent *event) override
    {
        QGroupBox::showEvent(event);
        if (refresh) {
            refresh();
        }
    }
};

/// How long a typed path must stay unchanged before it is checked, in milliseconds.
constexpr int PathCheckDelay = 250;

QLabel *statusLabel(const QString &name);
/// A button that explains, by its object name, whether it acts outside Apply, OK and Cancel.
QPushButton *actionButton(const QString &name, const QString &text);
QHBoxLayout *buttonRow(const QList<QPushButton *> &buttons);
KMessageWidget *messageWidget(const QString &name);
void report(KMessageWidget *message, KMessageWidget::MessageType type, const QString &text);
/// Opens the System Settings module @p module, reporting on @p message when it cannot.
/// @p args are passed to the module, as with kcmshell6 --args.
void openSettingsModule(const QString &module, const QString &missing, KMessageWidget *message, const QString &args = {});
}
