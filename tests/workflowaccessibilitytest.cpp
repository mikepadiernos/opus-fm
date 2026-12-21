// SPDX-License-Identifier: GPL-3.0-or-later

// Workflow accessibility review for M32.04 (#463): keyboard focus returns to
// the active pane when the panel holding it closes, the M31 region shortcuts
// reach each region, screen readers can name the controls of every panel and
// coloured file names stay readable on the view background. Icon-only
// controls that mirror a window action show its shortcut (#485), and What's
// This? explains pane actions, view modes and the parts of a pane (#467).

#include "actionhelp.h"
#include "colorschemes.h"
#include "commandpalette.h"
#include "filterbar.h"
#include "foldermetadata.h"
#include "folderview.h"
#include "mainwindow.h"
#include "pane.h"
#include "settings.h"
#include "shortcuttooltip.h"

#include <KActionCollection>
#include <KSharedConfig>
#include <KXMLGUIFactory>

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QToolBar>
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

bool frameworkPrivate(const QWidget *widget)
{
    return QString::fromLatin1(widget->metaObject()->className()).startsWith(u"KDEPrivate::"_s);
}

// Visible controls in @p root that take keyboard focus but that a screen
// reader could not name: no text, accessible name, tooltip, placeholder,
// default action or label buddy.
QStringList unnamedControls(const QWidget *root)
{
    QSet<const QWidget *> labelled;
    const auto labels = root->findChildren<QLabel *>();
    for (const QLabel *label : labels) {
        if (label->buddy()) {
            labelled.insert(label->buddy());
        }
    }
    QStringList unnamed;
    const auto widgets = root->findChildren<QWidget *>();
    for (const QWidget *widget : widgets) {
        if (!widget->isVisibleTo(root->window()) || !(widget->focusPolicy() & Qt::TabFocus) || frameworkPrivate(widget) || labelled.contains(widget)
            || !widget->accessibleName().isEmpty() || !widget->toolTip().isEmpty()) {
            continue;
        }
        // Item view editors, combo box and spin box editors and line edit
        // buttons are named by their owner.
        const QWidget *parent = widget->parentWidget();
        if (qobject_cast<const QAbstractItemView *>(parent) || qobject_cast<const QComboBox *>(parent) || qobject_cast<const QAbstractSpinBox *>(parent)
            || widget->inherits("QLineEditIconButton")) {
            continue;
        }
        if (const auto *button = qobject_cast<const QAbstractButton *>(widget)) {
            if (!button->text().trimmed().isEmpty()) {
                continue;
            }
            if (const auto *tool = qobject_cast<const QToolButton *>(button);
                tool && tool->defaultAction() && (!tool->defaultAction()->text().isEmpty() || !tool->defaultAction()->toolTip().isEmpty())) {
                continue;
            }
        } else if (const auto *edit = qobject_cast<const QLineEdit *>(widget)) {
            if (!edit->placeholderText().isEmpty()) {
                continue;
            }
        } else if (!qobject_cast<const QAbstractItemView *>(widget) && !qobject_cast<const QComboBox *>(widget)
                   && !qobject_cast<const QAbstractSpinBox *>(widget)) {
            // Other widgets, such as labels with links or a terminal, name
            // themselves through their own text or accessibility interface.
            continue;
        }
        unnamed.append(describe(widget));
    }
    return unnamed;
}

// The first visible, enabled control in @p root that accepts keyboard focus.
QWidget *firstFocusable(QWidget *root)
{
    const auto widgets = root->findChildren<QWidget *>();
    for (QWidget *widget : widgets) {
        if (widget->isVisible() && widget->isEnabled() && (widget->focusPolicy() & Qt::TabFocus) && !widget->inherits("QDockWidgetTitleButton")) {
            return widget;
        }
    }
    return nullptr;
}
}

class WorkflowAccessibilityTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        QVERIFY(QDir(m_root.path()).mkpath(u"a"_s));
        QVERIFY(QDir(m_root.path()).mkpath(u"b"_s));
        QFile file(m_root.filePath(u"a/notes.txt"_s));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("notes\n");
        file.close();
        Settings::self()->setDefaults();
        Settings::setStartupMode(Settings::EnumStartupMode::RestoreSession);
        Settings::self()->save();
        KSharedConfig::openStateConfig()->deleteGroup(u"Session"_s);
    }

    void init()
    {
        const auto state = KSharedConfig::openStateConfig();
        for (const QString &group : state->groupList()) {
            state->deleteGroup(group);
        }
        state->syncNow();
    }

    void hidingAFocusedPanelReturnsFocusToTheActivePane_data()
    {
        QTest::addColumn<QString>("action");
        QTest::addColumn<QString>("panel");
        QTest::newRow("places") << u"show_places"_s << u"placesDock"_s;
        QTest::newRow("tags") << u"show_tag_panel"_s << u"tagDock"_s;
        QTest::newRow("preview") << u"show_preview_panel"_s << u"previewPanel"_s;
        QTest::newRow("search") << u"show_search_panel"_s << u"searchPanel"_s;
        QTest::newRow("terminal") << u"show_embedded_terminal"_s << u"terminalPanel"_s;
    }

    void hidingAFocusedPanelReturnsFocusToTheActivePane()
    {
        QFETCH(QString, action);
        QFETCH(QString, panel);
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"a"_s)), QUrl::fromLocalFile(m_root.filePath(u"b"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        window.actionCollection()->action(u"focus_second_pane"_s)->trigger();
        Pane *active = window.activePane();

        QAction *toggle = window.actionCollection()->action(action);
        QVERIFY(toggle);
        if (!toggle->isChecked()) {
            toggle->trigger();
        }
        auto *container = window.findChild<QWidget *>(panel);
        QVERIFY(container);
        QTRY_VERIFY(container->isVisible());
        QWidget *target = firstFocusable(container);
        QVERIFY2(target, qPrintable(panel));
        target->setFocus(Qt::OtherFocusReason);
        QTRY_VERIFY(container->isAncestorOf(QApplication::focusWidget()));

        toggle->trigger();
        QTRY_VERIFY(!container->isVisible());
        QCOMPARE(window.activePane(), active);
        QTRY_COMPARE(QApplication::focusWidget(), active->view()->currentView());
    }

    void closingAPanelDockReturnsFocusToTheActivePane()
    {
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"a"_s)), QUrl::fromLocalFile(m_root.filePath(u"b"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        window.actionCollection()->action(u"focus_second_pane"_s)->trigger();
        Pane *active = window.activePane();
        auto *dock = window.findChild<QDockWidget *>(u"tagDock"_s);
        QVERIFY(dock);
        window.actionCollection()->action(u"show_tag_panel"_s)->trigger();
        QTRY_VERIFY(dock->isVisible());
        firstFocusable(dock->widget())->setFocus(Qt::OtherFocusReason);
        QTRY_VERIFY(dock->isAncestorOf(QApplication::focusWidget()));

        // The dock's own close button, like Escape in a panel, hides it.
        dock->close();
        QTRY_VERIFY(!dock->isVisible());
        QTRY_COMPARE(QApplication::focusWidget(), active->view()->currentView());
    }

    void regionShortcutsReachEachRegion()
    {
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"a"_s)), QUrl::fromLocalFile(m_root.filePath(u"b"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        KActionCollection *actions = window.actionCollection();

        actions->action(u"focus_second_pane"_s)->trigger();
        QTRY_COMPARE(QApplication::focusWidget(), window.activePane()->view()->currentView());
        Pane *second = window.activePane();
        actions->action(u"focus_first_pane"_s)->trigger();
        QTRY_COMPARE(QApplication::focusWidget(), window.activePane()->view()->currentView());
        QVERIFY(window.activePane() != second);

        // The preview panel takes the focus when it shows content, and the
        // same shortcut gives it back to the pane.
        Pane *first = window.activePane();
        auto *preview = window.findChild<QWidget *>(u"previewPanel"_s);
        first->view()->selectUrls({QUrl::fromLocalFile(m_root.filePath(u"a/notes.txt"_s))});
        actions->action(u"show_preview_panel"_s)->trigger();
        QTRY_VERIFY(preview->isVisible());
        QTRY_VERIFY(firstFocusable(preview));
        actions->action(u"focus_preview_panel"_s)->trigger();
        QTRY_VERIFY(preview->isAncestorOf(QApplication::focusWidget()));
        actions->action(u"focus_preview_panel"_s)->trigger();
        QTRY_COMPARE(QApplication::focusWidget(), first->view()->currentView());
    }

    void everyPanelNamesItsControls()
    {
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"a"_s)), QUrl::fromLocalFile(m_root.filePath(u"b"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        KActionCollection *actions = window.actionCollection();
        for (const QString &name : {u"show_places"_s,
                                    u"show_information_panel"_s,
                                    u"show_tag_panel"_s,
                                    u"show_preview_panel"_s,
                                    u"show_search_panel"_s,
                                    u"show_embedded_terminal"_s}) {
            QAction *action = actions->action(name);
            QVERIFY2(action, qPrintable(name));
            if (action->isCheckable() && !action->isChecked()) {
                action->trigger();
            }
        }
        window.activePane()->showFilterBar();
        QTest::qWait(100);
        const QStringList unnamed = unnamedControls(&window);
        QVERIFY2(unnamed.isEmpty(), qPrintable(u"\n"_s + unnamed.join(u'\n')));
    }

    void keyboardModesNameTheirControls()
    {
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"a"_s)), QUrl::fromLocalFile(m_root.filePath(u"b"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        KActionCollection *actions = window.actionCollection();
        actions->action(u"toggle_yazi_mode"_s)->trigger();
        QTRY_VERIFY(window.activePane()->yaziMode());
        actions->action(QString::fromLatin1(CommandPalette::ActionName))->trigger();
        QTRY_VERIFY(window.findChild<QWidget *>(u"commandPalette"_s));
        const QStringList unnamed = unnamedControls(&window);
        QVERIFY2(unnamed.isEmpty(), qPrintable(u"\n"_s + unnamed.join(u'\n')));
    }

    void iconOnlyControlsShowTheirShortcuts()
    {
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"a"_s)), QUrl::fromLocalFile(m_root.filePath(u"b"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        KActionCollection *actions = window.actionCollection();
        const QList<Pane *> panes = window.findChildren<Pane *>();
        QCOMPARE(panes.size(), 2);

        // Both panes' buttons share labels, so their containers name the pane.
        QStringList toolbars;
        for (const Pane *pane : panes) {
            toolbars.append(pane->toolBar()->accessibleName());
            QVERIFY(!pane->tabBar()->accessibleName().isEmpty());
        }
        QCOMPARE(QSet<QString>(toolbars.cbegin(), toolbars.cend()).size(), 2);

        // The new tab button mirrors New Tab, and follows a saved change to its shortcut.
        QAction *newTab = actions->action(u"new_tab"_s);
        QAction *goUp = actions->action(u"go_up"_s);
        const QList<QKeySequence> newTabShortcuts = newTab->shortcuts();
        const QList<QKeySequence> goUpShortcuts = goUp->shortcuts();
        for (const Pane *pane : panes) {
            auto *button = pane->findChild<QToolButton *>(u"paneNewTab"_s);
            QVERIFY(button);
            QCOMPARE(button->accessibleName(), u"Open a new tab"_s);
            QCOMPARE(button->toolTip(), ShortcutToolTip::text(u"Open a new tab"_s, newTab->shortcuts()));
        }
        const QKeySequence changed(Qt::CTRL | Qt::ALT | Qt::Key_N);
        newTab->setShortcut(changed);
        goUp->setShortcuts(QList<QKeySequence>{});
        Q_EMIT window.guiFactory()->shortcutsSaved();
        for (const Pane *pane : panes) {
            QCOMPARE(pane->findChild<QToolButton *>(u"paneNewTab"_s)->toolTip(), ShortcutToolTip::text(u"Open a new tab"_s, changed));
            QCOMPARE(pane->toolbarAction(u"paneUp"_s)->toolTip(), u"Go to the parent folder in this pane"_s);
        }
        newTab->setShortcuts(newTabShortcuts);
        goUp->setShortcuts(goUpShortcuts);
        Q_EMIT window.guiFactory()->shortcutsSaved();

        // Panel buttons that mirror a window action follow its shortcut as it changes.
        const QList<QPair<QString, QString>> mirrors{
            {u"previewGallery"_s, u"open_gallery"_s},
            {u"previewClose"_s, u"show_preview_panel"_s},
            {u"searchPanelClose"_s, u"show_search_panel"_s},
            {u"terminalPanelClose"_s, u"show_embedded_terminal"_s},
        };
        for (const auto &[buttonName, actionName] : mirrors) {
            auto *button = window.findChild<QAbstractButton *>(buttonName);
            QAction *action = actions->action(actionName);
            QVERIFY2(button && action, qPrintable(buttonName));
            const QString base = button->accessibleName();
            QVERIFY2(!base.isEmpty(), qPrintable(buttonName));
            QCOMPARE(button->toolTip(), ShortcutToolTip::text(base, action->shortcuts()));
            const QList<QKeySequence> original = action->shortcuts();
            action->setShortcut(changed);
            QCOMPARE(button->toolTip(), ShortcutToolTip::text(base, changed));
            action->setShortcuts(QList<QKeySequence>{});
            QCOMPARE(button->toolTip(), base);
            action->setShortcuts(original);
        }

        // The preview panel's other buttons have names and tooltips of their own.
        for (const QString &name : {u"previewPrevious"_s, u"previewNext"_s}) {
            auto *button = window.findChild<QAbstractButton *>(name);
            QVERIFY2(button && !button->accessibleName().isEmpty(), qPrintable(name));
        }
        QVERIFY(!window.findChild<QAbstractButton *>(u"previewOpen"_s)->toolTip().isEmpty());
    }

    void whatsThisExplainsActionsAndPaneParts()
    {
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"a"_s)), QUrl::fromLocalFile(m_root.filePath(u"b"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        KActionCollection *actions = window.actionCollection();
        // KDE's Help menu offers What's This?, which shows the help on request.
        QVERIFY(actions->action(u"help_whats_this"_s));

        for (const QString &name : ActionHelp::actionNames()) {
            QAction *action = actions->action(name);
            QVERIFY2(action, qPrintable(name));
            QCOMPARE(action->whatsThis(), ActionHelp::withShortcut(ActionHelp::text(name), action->shortcuts()));
        }
        QAction *newTab = actions->action(u"new_tab"_s);
        QVERIFY(newTab->whatsThis().contains(newTab->shortcut().toString(QKeySequence::NativeText)));

        // The help follows a saved change to the shortcut.
        const QList<QKeySequence> original = newTab->shortcuts();
        const QKeySequence changed(Qt::CTRL | Qt::ALT | Qt::Key_N);
        newTab->setShortcut(changed);
        Q_EMIT window.guiFactory()->shortcutsSaved();
        QCOMPARE(newTab->whatsThis(), ActionHelp::withShortcut(ActionHelp::text(u"new_tab"_s), {changed}));
        newTab->setShortcuts(QList<QKeySequence>{});
        Q_EMIT window.guiFactory()->shortcutsSaved();
        QCOMPARE(newTab->whatsThis(), ActionHelp::text(u"new_tab"_s));
        newTab->setShortcuts(original);
        Q_EMIT window.guiFactory()->shortcutsSaved();

        // The parts of each pane explain themselves, including the widgets inside them.
        for (Pane *pane : window.findChildren<Pane *>()) {
            QCOMPARE(pane->view()->whatsThis(), ActionHelp::text(ActionHelp::Region::FolderList));
            QCOMPARE(pane->tabBar()->whatsThis(), ActionHelp::text(ActionHelp::Region::TabBar));
            QCOMPARE(pane->findChild<FilterBar *>()->whatsThis(), ActionHelp::text(ActionHelp::Region::FilterBar));
            QWidget *location = pane->locationBar();
            while (location && location->whatsThis().isEmpty()) {
                location = location->parentWidget();
            }
            QVERIFY(location);
            QCOMPARE(location->whatsThis(), ActionHelp::text(ActionHelp::Region::LocationBar));
            QEvent query(QEvent::QueryWhatsThis);
            QApplication::sendEvent(pane->view()->currentView()->viewport(), &query);
            QVERIFY(query.isAccepted());
        }
    }

    void colouredFileNamesStayReadable()
    {
        const QColor base = QApplication::palette().color(QPalette::Base);
        // Light yellow is unreadable on a light view background and navy on a dark one.
        const QColor pale = ColorSchemes::contrastRatio(QColor(u"#ffff99"_s), base) < 4.5 ? QColor(u"#ffff99"_s) : QColor(u"#000033"_s);
        QVERIFY(ColorSchemes::contrastRatio(pale, base) < 4.5);
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        for (const QString &name : {u"coloured.txt"_s, u"labelled.txt"_s}) {
            QFile file(folder.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        QVERIFY(FolderMetadata::setColor(folder.path(), u"coloured.txt"_s, pale.name()));
        QVERIFY(FolderMetadata::setLabel(folder.path(), u"labelled.txt"_s, u"yellow"_s));

        FolderView view;
        view.setUrl(QUrl::fromLocalFile(folder.path()));
        QTRY_COMPARE(view.itemCount(), 2);
        const QAbstractItemModel *model = view.currentView()->model();
        for (int row = 0; row < model->rowCount(); ++row) {
            const QModelIndex name = model->index(row, 0);
            const QColor shown = name.data(Qt::ForegroundRole).value<QColor>();
            QVERIFY2(shown.isValid(), qPrintable(name.data().toString()));
            QVERIFY2(ColorSchemes::contrastRatio(shown, base) >= 4.5, qPrintable(name.data().toString() + u": "_s + shown.name()));
        }
    }

private:
    QTemporaryDir m_root;
};

QTEST_MAIN(WorkflowAccessibilityTest)
#include "workflowaccessibilitytest.moc"
