// SPDX-License-Identifier: GPL-3.0-or-later

// MainWindow: Tags menu actions.

#include "mainwindow.h"

#include "libraryautorefresh.h"
#include "pane.h"
#include "taggingcontroller.h"

#include <KActionCollection>
#include <KLocalizedString>

#include <QApplication>
#include <QDockWidget>

void MainWindow::setupTagActions(KActionCollection *actions)
{
    m_tagging = new TaggingController(this,
                                      actions,
                                      {[this] {
                                           return activePane()->url();
                                       },
                                       [this] {
                                           return actionItems();
                                       },
                                       [this](const QString &message) {
                                           showStatusMessage(message);
                                       }});
    connect(m_tagging, &TaggingController::libraryChanged, this, &MainWindow::reloadLibraryViews);
    connect(LibraryAutoRefresh::instance(), &LibraryAutoRefresh::refreshed, this, [this](const QString &root, const QString &message, bool changed) {
        if (changed) {
            reloadLibraryViews(root);
        }
        // Several windows share one refresher; only the one in use reports it.
        if (!message.isEmpty() && (isActiveWindow() || !QApplication::activeWindow())) {
            showStatusMessage(message);
        }
    });
    connect(m_tagPanel, &TagPanel::manageRequested, m_tagging, [this](const QString &root) {
        if (!root.isEmpty()) {
            m_tagging->manageTags(root);
        }
    });
    connect(m_tagging, &TaggingController::editEmbeddedRequested, this, &MainWindow::openMetadataEditor);
    QAction *tagPanelAction = actions->addAction(QStringLiteral("show_tag_panel"));
    tagPanelAction->setText(i18nc("@action", "Tag Panel"));
    tagPanelAction->setIcon(QIcon::fromTheme(QStringLiteral("tag")));
    tagPanelAction->setCheckable(true);
    connect(tagPanelAction, &QAction::triggered, this, [this](bool checked) {
        m_tagDock->setVisible(checked);
        if (checked) {
            m_tagDock->setProperty("opusPanelShown", true);
            restorePanelDockSize(m_tagDock, QStringLiteral("TagDock"));
        }
    });
    connect(m_tagDock, &QDockWidget::visibilityChanged, tagPanelAction, [this, tagPanelAction] {
        tagPanelAction->setChecked(!m_tagDock->isHidden());
    });
    QAction *assignTags = actions->addAction(QStringLiteral("assign_tags"), this, [this] {
        if (m_tagDock->isHidden()) {
            m_tagDock->show();
            m_tagDock->setProperty("opusPanelShown", true);
            restorePanelDockSize(m_tagDock, QStringLiteral("TagDock"));
        }
        m_tagDock->raise();
        updateTagPanel();
        m_tagPanel->focusSearch();
    });
    assignTags->setText(i18nc("@action", "Assign Tags…"));
    assignTags->setIcon(QIcon::fromTheme(QStringLiteral("tag")));
    assignTags->setToolTip(i18nc("@info:tooltip", "Show the tag panel to assign or remove tags on the selected items"));
}
