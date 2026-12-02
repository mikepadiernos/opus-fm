// SPDX-License-Identifier: GPL-3.0-or-later

// Focused interaction regressions for M32.04 (#468): disabled actions that
// explain themselves, preview messages, named controls in a narrow window
// with panels open, restored menu bar and toolbar visibility, and user
// customizations that survive an older ui.rc file and a toolbar reset.

#include "actionavailability.h"
#include "contextmenulayout.h"
#include "folderview.h"
#include "mainwindow.h"
#include "pane.h"
#include "previewpanel.h"
#include "settings.h"
#include "shortcutstorage.h"
#include "windowshortcuts.h"

#include <KActionCollection>
#include <KConfigGroup>
#include <KSharedConfig>
#include <KToolBar>

#include <QAbstractButton>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QToolButton>

using namespace Qt::StringLiterals;

namespace
{
QString describe(const QObject *object)
{
    QStringList path;
    for (const QObject *o = object; o; o = o->parent()) {
        path.prepend(o->objectName().isEmpty() ? QString::fromLatin1(o->metaObject()->className()) : o->objectName());
    }
    return path.join(u'/');
}

// Lists visible icon-only buttons that a screen reader could not name.
QStringList unnamedButtons(const QWidget *root)
{
    QStringList unnamed;
    const auto buttons = root->findChildren<QAbstractButton *>();
    for (const QAbstractButton *button : buttons) {
        if (!button->isVisibleTo(root) || !button->text().trimmed().isEmpty() || button->inherits("QLineEditIconButton")) {
            continue;
        }
        if (const auto *tool = qobject_cast<const QToolButton *>(button); tool && tool->defaultAction()) {
            const QAction *action = tool->defaultAction();
            if (!action->text().isEmpty() || !action->toolTip().isEmpty()) {
                continue;
            }
        }
        if (button->accessibleName().isEmpty() && button->toolTip().isEmpty()) {
            unnamed.append(describe(button));
        }
    }
    return unnamed;
}

void writeFile(const QString &path, const QByteArray &contents = QByteArrayLiteral("text\n"))
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(contents);
}

QStringList objectNames(const QList<QAction *> &actions)
{
    QStringList names;
    for (const QAction *action : actions) {
        if (!action->isSeparator() && !action->objectName().isEmpty()) {
            names.append(action->objectName());
        }
    }
    return names;
}

void acceptNextQuestion()
{
    QTimer::singleShot(0, [] {
        auto *dialog = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        QVERIFY(dialog->button(QMessageBox::Yes));
        dialog->button(QMessageBox::Yes)->click();
    });
}

void show(QAction *panel)
{
    QVERIFY(panel);
    if (!panel->isChecked()) {
        panel->trigger();
    }
    QTRY_VERIFY(panel->isChecked());
}
}

class InteractionRegressionTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        QVERIFY(QDir(m_root.path()).mkpath(u"folder"_s));
        writeFile(m_root.filePath(u"one.txt"_s));
        writeFile(m_root.filePath(u"two.txt"_s));
        {
            MainWindow probe;
            m_uiRc = WindowShortcuts::uiRcPath(probe.componentName(), u"opus-file-managerui.rc"_s);
        }
        QVERIFY(!m_uiRc.isEmpty());
    }

    void init()
    {
        Settings::self()->setDefaults();
        Settings::setStartupMode(Settings::EnumStartupMode::RestoreSession);
        Settings::self()->save();
        for (const auto &config : {KSharedConfig::openConfig(), KSharedConfig::openStateConfig()}) {
            for (const QString &group : {u"ToolbarCustomization"_s, u"PaneToolbars"_s, u"MainWindow"_s, u"Session"_s}) {
                config->deleteGroup(group);
            }
            config->sync();
        }
        KSharedConfig::openConfig()->deleteGroup(QLatin1String(ShortcutStorage::Group));
        KSharedConfig::openConfig()->sync();
        QFile::remove(m_uiRc);
    }

    void cleanupTestCase()
    {
        QFile::remove(m_uiRc);
    }

    void disabledActionsExplainTheirReason()
    {
        MainWindow window;
        showRoot(window);
        FolderView *view = window.activePane()->view();
        const auto actions = window.actionCollection();
        QAction *compress = actions->action(u"compress"_s);
        QAction *symlink = actions->action(u"create_symlink"_s);
        QAction *compare = actions->action(u"compare_documents"_s);
        QAction *editWith = actions->action(u"edit_with"_s);
        QVERIFY(compress && symlink && compare && editWith);

        view->selectUrls({});
        QTRY_VERIFY(!compress->isEnabled());
        for (QAction *action : {compress, symlink, compare, editWith}) {
            QVERIFY2(!action->isEnabled(), qPrintable(action->objectName()));
            QCOMPARE(action->toolTip(), ActionAvailability::selectItemsFirst());
            QCOMPARE(action->statusTip(), ActionAvailability::selectItemsFirst());
        }

        view->selectUrls({file(u"one.txt"_s), file(u"two.txt"_s)});
        QTRY_VERIFY(compress->isEnabled());
        QVERIFY(!symlink->isEnabled());
        QCOMPARE(symlink->toolTip(), ActionAvailability::selectOneItem());
        QVERIFY(!compare->isEnabled());
        QCOMPARE(compare->toolTip(), u"Select two PDF, e-book, comic book or DjVu documents on this computer."_s);
        // An enabled action gets its own tip back.
        QVERIFY(compress->toolTip() != ActionAvailability::selectItemsFirst());

        view->selectUrls({file(u"folder"_s)});
        QTRY_VERIFY(symlink->isEnabled());
        QVERIFY(!editWith->isEnabled());
        QCOMPARE(editWith->toolTip(), u"Select files only; folders can't be opened with an editor."_s);

        view->selectUrls({file(u"one.txt"_s)});
        QTRY_VERIFY(editWith->isEnabled());
        QVERIFY(editWith->toolTip() != ActionAvailability::selectItemsFirst());
    }

    void previewExplainsWhatItCanShow()
    {
        MainWindow window;
        showRoot(window);
        show(window.actionCollection()->action(u"show_preview_panel"_s));
        auto *panel = window.findChild<PreviewPanel *>(u"previewPanel"_s);
        QVERIFY(panel);
        auto *message = panel->findChild<QLabel *>(u"previewMessage"_s);
        QVERIFY(message);
        FolderView *view = window.activePane()->view();

        view->selectUrls({});
        QTRY_COMPARE(message->text(), u"Select one file to preview."_s);
        QVERIFY(message->isVisibleTo(panel));
        view->selectUrls({file(u"one.txt"_s), file(u"two.txt"_s)});
        QTRY_COMPARE(message->text(), u"Select one file to preview."_s);

        PreviewPanel compact;
        compact.setCompact(true);
        compact.clear();
        QCOMPARE(compact.findChild<QLabel *>(u"previewMessage"_s)->text(), u"Nothing to preview."_s);
    }

    void iconButtonsStayNamedWithPanelsOpenWhenNarrow()
    {
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.path()), QUrl::fromLocalFile(m_root.filePath(u"folder"_s))});
        window.resize(1200, 700);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        for (const QString &name : {u"show_places"_s, u"show_preview_panel"_s, u"show_tag_panel"_s, u"show_information_panel"_s}) {
            show(window.actionCollection()->action(name));
        }
        QStringList unnamed = unnamedButtons(&window);
        QVERIFY2(unnamed.isEmpty(), qPrintable(u"\n"_s + unnamed.join(u'\n')));

        // Toolbar overflow and compact panel controls keep their names.
        window.resize(420, 600);
        QTest::qWait(50);
        QCoreApplication::processEvents();
        unnamed = unnamedButtons(&window);
        QVERIFY2(unnamed.isEmpty(), qPrintable(u"\n"_s + unnamed.join(u'\n')));
    }

    void menuBarAndToolbarVisibilitySurviveRestart()
    {
        {
            MainWindow window;
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QAction *showMenuBar = window.actionCollection()->action(u"options_show_menubar"_s);
            QVERIFY(showMenuBar && showMenuBar->isChecked());
            QVERIFY(window.menuBar()->isVisible());
            showMenuBar->trigger();
            QVERIFY(!window.menuBar()->isVisible());
            QVERIFY(window.close());
        }
        {
            MainWindow window;
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QVERIFY(!window.menuBar()->isVisible());
            QVERIFY(!window.actionCollection()->action(u"options_show_menubar"_s)->isChecked());
            // The hamburger menu stays on the main toolbar to bring the menu bar back.
            QAction *hamburger = window.actionCollection()->action(u"hamburger_menu"_s);
            QVERIFY(hamburger && window.toolBar()->actions().contains(hamburger));
            QWidget *button = window.toolBar()->widgetForAction(hamburger);
            QVERIFY(button && button->isVisible());

            window.actionCollection()->action(u"options_show_menubar"_s)->trigger();
            QVERIFY(window.menuBar()->isVisible());
            window.toolBar()->hide();
            QVERIFY(window.close());
        }
        {
            MainWindow window;
            window.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window));
            QVERIFY(window.menuBar()->isVisible());
            QVERIFY(window.toolBar()->isHidden());
        }
    }

    void customizationsSurviveAnOlderUiRc()
    {
        const auto config = KSharedConfig::openConfig();
        KConfigGroup customization = config->group(u"ToolbarCustomization"_s);
        customization.writeEntry(u"Actions"_s, QStringList{u"action:go_home"_s, u"separator"_s, u"action:go_up"_s});
        customization.group(u"Menus"_s).group(u"go"_s).writeEntry(u"HiddenActions"_s, QStringList{u"go_forward"_s});
        KConfigGroup shortcuts = config->group(QLatin1String(ShortcutStorage::Group));
        const QKeySequence f9(Qt::Key_F9);
        ShortcutStorage::write(shortcuts, u"open_gallery"_s, {f9}, {QKeySequence(Qt::Key_Space)});
        ShortcutStorage::markCurrent(shortcuts);
        config->sync();

        // A ui.rc file saved by an earlier release, with its own toolbar and no newer actions.
        QVERIFY(QDir().mkpath(QFileInfo(m_uiRc).absolutePath()));
        writeFile(m_uiRc,
                  QByteArrayLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                                    "<!DOCTYPE gui SYSTEM \"kpartgui.dtd\">\n"
                                    "<gui name=\"opus-file-manager\" version=\"3\" translationDomain=\"opus-file-manager\">\n"
                                    " <MenuBar><Menu name=\"go\"><Action name=\"go_back\"/></Menu></MenuBar>\n"
                                    " <ToolBar name=\"mainToolBar\"><Action name=\"go_back\"/></ToolBar>\n"
                                    "</gui>\n"));

        MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const auto actions = window.actionCollection();
        QCOMPARE(objectNames(window.toolBar()->actions()), (QStringList{u"go_home"_s, u"go_up"_s}));
        auto *goMenu = window.findChild<QMenu *>(u"go"_s);
        QVERIFY(goMenu);
        const QStringList goActions = objectNames(goMenu->actions());
        QVERIFY2(!goActions.contains(u"go_forward"_s), qPrintable(goActions.join(u", "_s)));
        QVERIFY2(goActions.contains(u"go_back"_s) && goActions.contains(u"go_up"_s), qPrintable(goActions.join(u", "_s)));
        // Newer menu entries are still there.
        auto *compareMenu = window.findChild<QMenu *>(u"compare"_s);
        QVERIFY(compareMenu);
        QVERIFY(compareMenu->actions().contains(actions->action(u"compare_documents"_s)));
        QCOMPARE(actions->action(u"open_gallery"_s)->shortcuts(), QList<QKeySequence>{f9});
    }

    void toolbarResetKeepsContextMenuAndShortcuts()
    {
        QStringList order = ContextMenuLayout::defaultOrder();
        QVERIFY(order.size() > 2);
        order.move(order.size() - 1, 0);
        const QStringList storedOrder = ContextMenuLayout::stored(order);
        QVERIFY(!storedOrder.isEmpty());
        QString hideable;
        for (const QString &id : std::as_const(order)) {
            if (ContextMenuLayout::isHideable(id)) {
                hideable = id;
                break;
            }
        }
        QVERIFY(!hideable.isEmpty());
        Settings::setContextMenuOrder(storedOrder);
        Settings::setHiddenContextActions({hideable});
        Settings::self()->save();
        const auto config = KSharedConfig::openConfig();
        KConfigGroup shortcuts = config->group(QLatin1String(ShortcutStorage::Group));
        const QKeySequence f9(Qt::Key_F9);
        ShortcutStorage::write(shortcuts, u"open_gallery"_s, {f9}, {QKeySequence(Qt::Key_Space)});
        ShortcutStorage::markCurrent(shortcuts);
        config->group(u"ToolbarCustomization"_s).writeEntry(u"Actions"_s, QStringList{u"action:go_home"_s});
        config->sync();

        MainWindow window;
        QCOMPARE(objectNames(window.toolBar()->actions()), QStringList{u"go_home"_s});
        QAction *reset = window.actionCollection()->action(u"reset_toolbar_customization"_s);
        QVERIFY(reset);
        acceptNextQuestion();
        reset->trigger();
        QVERIFY(window.toolBar()->actions().size() > 1);

        Settings::self()->load();
        QCOMPARE(Settings::contextMenuOrder(), storedOrder);
        QCOMPARE(Settings::hiddenContextActions(), QStringList{hideable});
        QCOMPARE(window.actionCollection()->action(u"open_gallery"_s)->shortcuts(), QList<QKeySequence>{f9});
        MainWindow later;
        QCOMPARE(later.actionCollection()->action(u"open_gallery"_s)->shortcuts(), QList<QKeySequence>{f9});
    }

private:
    QUrl file(const QString &name) const
    {
        return QUrl::fromLocalFile(m_root.filePath(name));
    }

    void showRoot(MainWindow &window)
    {
        window.openUrls({QUrl::fromLocalFile(m_root.path())});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = window.activePane()->view();
        QTRY_VERIFY_WITH_TIMEOUT(!view->isLoading(), 10000);
        QTRY_COMPARE(view->itemCount(), 3);
    }

    QTemporaryDir m_root;
    QString m_uiRc;
};

QTEST_MAIN(InteractionRegressionTest)
#include "interactionregressiontest.moc"
