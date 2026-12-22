// SPDX-License-Identifier: GPL-3.0-or-later

#include "editorpanel.h"
#include "folderview.h"
#include "mainwindow.h"
#include "metadataeditdialog.h"
#include "pane.h"
#include "previewpanel.h"
#include "settings.h"
#include "tagpanel.h"

#include <KActionCollection>
#include <KSharedConfig>
#include <KToolBar>

#include <QAbstractButton>
#include <QDockWidget>
#include <QImage>
#include <QMenuBar>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QToolBar>

using namespace Qt::StringLiterals;

/**
 * Checks the five-region layout in the main window (#583): the footer spans the
 * window, embedded panels can move to either side column or the footer, and
 * their placements and sizes persist without changing earlier saved values.
 */
class FiveRegionLayoutTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_root;

    QUrl folder(const QString &name) const
    {
        return QUrl::fromLocalFile(m_root.filePath(name));
    }

    static KConfigGroup sizes()
    {
        return KSharedConfig::openStateConfig()->group(u"SplitterSizes"_s).group(u"SideBySide"_s);
    }

    void openWindow(MainWindow &window) const
    {
        window.resize(1400, 900);
        window.openUrls({folder(u"first"_s), folder(u"second"_s)});
        window.actionCollection()->action(u"dual_layout"_s)->setChecked(true);
        window.setStackedLayout(false);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        QVERIFY(QDir(m_root.path()).mkpath(u"first"_s));
        QVERIFY(QDir(m_root.path()).mkpath(u"second"_s));
    }

    void init()
    {
        Settings::self()->setDefaults();
        Settings::self()->save();
        // Each window starts without the dock state an earlier window saved.
        const KSharedConfig::Ptr state = KSharedConfig::openStateConfig();
        for (const QString &group : state->groupList()) {
            state->deleteGroup(group);
        }
        state->syncNow();
        Settings::self()->sharedConfig()->deleteGroup(u"MainWindow"_s);
        Settings::self()->sharedConfig()->syncNow();
    }

    void firstRunLayout()
    {
        // The first-run defaults reviewed in #461: two stacked panes in the
        // middle column, the Explorer in the left column, and the Information,
        // preview and tag panels on the right when opened.
        MainWindow window;
        window.openUrls({});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(window.isDualLayout());
        QVERIFY(window.isStackedLayout());
        QVERIFY(window.activePane()->isVisible());
        QVERIFY(window.inactivePane()->isVisible());
        auto *explorer = window.findChild<QDockWidget *>(u"combinedDock"_s);
        QVERIFY(explorer->isVisible());
        QCOMPARE(window.dockWidgetArea(explorer), Qt::LeftDockWidgetArea);
        QVERIFY(window.findChild<QDockWidget *>(u"placesDock"_s)->isHidden());
        QVERIFY(window.findChild<QDockWidget *>(u"foldersDock"_s)->isHidden());
        auto *information = window.findChild<QDockWidget *>(u"informationDock"_s);
        QVERIFY(information->isHidden());
        QCOMPARE(window.dockWidgetArea(information), Qt::RightDockWidgetArea);
        auto *tags = window.findChild<QDockWidget *>(u"tagDock"_s);
        QVERIFY(tags->isHidden());
        QCOMPARE(window.dockWidgetArea(tags), Qt::RightDockWidgetArea);
        QCOMPARE(Settings::previewPlacement(), Settings::EnumPreviewPlacement::Right);
        QCOMPARE(Settings::editorOpening(), Settings::EnumEditorOpening::Panel);
        QCOMPARE(Settings::editorEmbeddedPlacement(), Settings::EnumEditorEmbeddedPlacement::Below);
        QCOMPARE(Settings::metadataPlacement(), Settings::EnumMetadataPlacement::Window);
        QCOMPARE(Settings::terminalPlacement(), Settings::EnumTerminalPlacement::Automatic);
        QCOMPARE(Settings::searchPanelPlacement(), Settings::EnumSearchPanelPlacement::WithTerminal);
        QVERIFY(window.toolBar()->isVisible());
        QVERIFY(window.menuBar()->isVisible());
    }

    void footerSpansTheWindow()
    {
        MainWindow window;
        QCOMPARE(window.corner(Qt::BottomLeftCorner), Qt::BottomDockWidgetArea);
        QCOMPARE(window.corner(Qt::BottomRightCorner), Qt::BottomDockWidgetArea);
    }

    void docksAllowTheirRegions()
    {
        MainWindow window;
        const Qt::DockWidgetAreas sides = Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea;
        for (const QString &name : {u"placesDock"_s, u"combinedDock"_s, u"informationDock"_s}) {
            auto *dock = window.findChild<QDockWidget *>(name);
            QVERIFY2(dock, qPrintable(name));
            QCOMPARE(dock->allowedAreas(), sides);
        }
        for (const QString &name : {u"previewDock"_s, u"tagDock"_s}) {
            auto *dock = window.findChild<QDockWidget *>(name);
            QVERIFY2(dock, qPrintable(name));
            QCOMPARE(dock->allowedAreas(), sides | Qt::BottomDockWidgetArea);
        }
    }

    void previewMovesToTheLeftColumn()
    {
        MainWindow window;
        openWindow(window);
        window.actionCollection()->action(u"show_preview_panel"_s)->setChecked(true);
        auto *panel = window.findChild<PreviewPanel *>();
        auto *dock = window.findChild<QDockWidget *>(u"previewDock"_s);
        QVERIFY(panel && dock);
        panel->findChild<QAction *>(u"previewPlaceLeft"_s)->trigger();
        QTRY_VERIFY(dock->isVisible());
        QCOMPARE(window.dockWidgetArea(dock), Qt::LeftDockWidgetArea);
        QCOMPARE(Settings::previewPlacement(), Settings::EnumPreviewPlacement::Left);
        QVERIFY(panel->findChild<QAction *>(u"previewPlaceLeft"_s)->isChecked());
        // Both file panes keep the middle column.
        QVERIFY(window.activePane()->isVisible());
        QVERIFY(window.inactivePane()->isVisible());

        // The left column keeps its own size, by width.
        window.resizeDocks({dock}, {350}, Qt::Horizontal);
        QCoreApplication::processEvents();
        window.actionCollection()->action(u"save_splitter_sizes"_s)->trigger();
        const int saved = sizes().readEntry("PreviewDockLeft", 0);
        QVERIFY(saved > 0);
        QVERIFY(qAbs(saved - dock->width() * 10000 / window.width()) < 100);
        // The right column's size stays separate.
        sizes().writeEntry("PreviewDockRight", 3000);
        panel->findChild<QAction *>(u"previewPlaceRight"_s)->trigger();
        QCOMPARE(window.dockWidgetArea(dock), Qt::RightDockWidgetArea);
        QTRY_VERIFY(qAbs(dock->width() * 10000 / window.width() - 3000) < 400);
        QVERIFY(qAbs(sizes().readEntry("PreviewDockLeft", 0) - saved) < 100);

        panel->findChild<QAction *>(u"previewPlaceBelow"_s)->trigger();
        QCOMPARE(window.dockWidgetArea(dock), Qt::BottomDockWidgetArea);
        panel->findChild<QAction *>(u"previewPlaceLeft"_s)->trigger();
        QCOMPARE(window.dockWidgetArea(dock), Qt::LeftDockWidgetArea);
        QTRY_VERIFY(qAbs(dock->width() * 10000 / window.width() - saved) < 400);

        // Reset Pane and Panel Sizes covers the left column too.
        window.actionCollection()->action(u"reset_splitter_sizes"_s)->trigger();
        QCOMPARE(sizes().readEntry("PreviewDockLeft", 0), 2500);
        QCOMPARE(sizes().readEntry("TagDockLeft", 0), 2000);
    }

    void previewLeftPlacementRestores()
    {
        Settings::setPreviewPlacement(Settings::EnumPreviewPlacement::Left);
        Settings::self()->save();
        MainWindow window;
        openWindow(window);
        window.actionCollection()->action(u"show_preview_panel"_s)->setChecked(true);
        auto *dock = window.findChild<QDockWidget *>(u"previewDock"_s);
        QTRY_VERIFY(dock->isVisible());
        QCOMPARE(window.dockWidgetArea(dock), Qt::LeftDockWidgetArea);
    }

    void earlierPlacementsKeepTheirMeaning()
    {
        // Placements saved before the left column existed are stored by name and
        // keep their regions.
        KSharedConfig::Ptr config = Settings::self()->sharedConfig();
        config->group(u"Tagging"_s).writeEntry("TagPanelPlacement", u"Below"_s);
        config->syncNow();
        Settings::self()->load();
        QCOMPARE(Settings::tagPanelPlacement(), Settings::EnumTagPanelPlacement::Below);
        MainWindow window;
        QCOMPARE(window.dockWidgetArea(window.findChild<QDockWidget *>(u"tagDock"_s)), Qt::BottomDockWidgetArea);
    }

    void tagPanelMovesToTheLeftColumn()
    {
        MainWindow window;
        openWindow(window);
        auto *dock = window.findChild<QDockWidget *>(u"tagDock"_s);
        auto *panel = window.findChild<TagPanel *>();
        QVERIFY(dock && panel);
        dock->show();
        panel->findChild<QAction *>(u"tagPanelPlaceLeft"_s)->trigger();
        QCOMPARE(window.dockWidgetArea(dock), Qt::LeftDockWidgetArea);
        QCOMPARE(Settings::tagPanelPlacement(), Settings::EnumTagPanelPlacement::Left);
        QVERIFY(panel->findChild<QAction *>(u"tagPanelPlaceLeft"_s)->isChecked());
        QVERIFY(dock->isVisible());

        // Dragging the panel to another region records it the same way.
        window.addDockWidget(Qt::BottomDockWidgetArea, dock);
        Q_EMIT dock->dockLocationChanged(Qt::BottomDockWidgetArea);
        QCOMPARE(Settings::tagPanelPlacement(), Settings::EnumTagPanelPlacement::Below);
        QVERIFY(panel->findChild<QAction *>(u"tagPanelPlaceBelow"_s)->isChecked());
    }

    void tagPanelLeftPlacementRestores()
    {
        Settings::setTagPanelPlacement(Settings::EnumTagPanelPlacement::Left);
        Settings::self()->save();
        MainWindow window;
        auto *dock = window.findChild<QDockWidget *>(u"tagDock"_s);
        QCOMPARE(window.dockWidgetArea(dock), Qt::LeftDockWidgetArea);
        QVERIFY(window.findChild<TagPanel *>()->findChild<QAction *>(u"tagPanelPlaceLeft"_s)->isChecked());
    }

    void editorMovesToTheLeftColumn()
    {
        MainWindow window;
        openWindow(window);
        Settings::setEditorOpening(Settings::EnumEditorOpening::Embedded);
        Settings::setEditorEmbeddedPlacement(Settings::EnumEditorEmbeddedPlacement::Left);
        window.activePane()->view()->clearSelection();
        window.actionCollection()->action(u"open_editor"_s)->trigger();
        auto *editor = window.findChild<EditorPanel *>(u"editorPanel"_s);
        auto *dock = window.findChild<QDockWidget *>(u"editorDock"_s);
        QVERIFY(editor && dock);
        QTRY_VERIFY(dock->isVisible());
        QCOMPARE(window.dockWidgetArea(dock), Qt::LeftDockWidgetArea);
        QCOMPARE(dock->allowedAreas(), Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea | Qt::BottomDockWidgetArea);

        editor->findChild<QAction *>(u"editorPlaceRight"_s)->trigger();
        QCOMPARE(window.dockWidgetArea(dock), Qt::RightDockWidgetArea);
        QCOMPARE(Settings::editorEmbeddedPlacement(), Settings::EnumEditorEmbeddedPlacement::Right);
        editor->findChild<QAction *>(u"editorPlaceLeft"_s)->trigger();
        QCOMPARE(window.dockWidgetArea(dock), Qt::LeftDockWidgetArea);
        QCOMPARE(Settings::editorOpening(), Settings::EnumEditorOpening::Embedded);
        QCOMPARE(Settings::editorEmbeddedPlacement(), Settings::EnumEditorEmbeddedPlacement::Left);

        // Hiding the docked editor keeps its left-column width.
        window.resizeDocks({dock}, {420}, Qt::Horizontal);
        QCoreApplication::processEvents();
        auto *hide = editor->findChild<QAbstractButton *>(u"editorHide"_s);
        QVERIFY(hide);
        hide->click();
        QVERIFY(dock->isHidden());
        QVERIFY(sizes().readEntry("EditorDockLeft", 0) > 0);
    }

    void metadataEditorMovesToTheLeftColumn()
    {
        const QString path = m_root.filePath(u"image.png"_s);
        QImage image(4, 4, QImage::Format_RGB32);
        image.fill(Qt::red);
        QVERIFY(image.save(path));
        Settings::setMetadataPlacement(Settings::EnumMetadataPlacement::Left);
        MainWindow window;
        window.resize(1400, 900);
        window.openUrls({QUrl::fromLocalFile(m_root.path()), folder(u"second"_s)});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = window.activePane()->view();
        QTRY_COMPARE(view->itemCount(), 3);
        view->selectUrls({QUrl::fromLocalFile(path)});
        auto *action = window.actionCollection()->action(u"edit_metadata"_s);
        QTRY_VERIFY(action->isEnabled());
        action->trigger();
        auto *dialog = window.findChild<MetadataEditDialog *>(u"metadataEditDialog"_s);
        QVERIFY(dialog);
        auto *dock = qobject_cast<QDockWidget *>(dialog->parentWidget());
        QVERIFY(dock && dock->isVisible());
        QCOMPARE(window.dockWidgetArea(dock), Qt::LeftDockWidgetArea);
        QCOMPARE(dock->allowedAreas(), Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea | Qt::BottomDockWidgetArea);
        QVERIFY(dialog->findChild<QAction *>(u"metadataPlaceLeft"_s)->isChecked());
        dialog->findChild<QAction *>(u"metadataPlaceRight"_s)->trigger();
        QCOMPARE(window.dockWidgetArea(dock), Qt::RightDockWidgetArea);
        QCOMPARE(Settings::metadataPlacement(), Settings::EnumMetadataPlacement::Right);
    }
};

QTEST_MAIN(FiveRegionLayoutTest)

#include "fiveregionlayouttest.moc"
