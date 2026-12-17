// SPDX-License-Identifier: GPL-3.0-or-later

// Cross-feature consistency checks for M32.01 (#806): action labels,
// shortcuts and accessible names of icon-only controls across the main window
// and Preferences. Each check collects every violation so one run reports all.

#include "mainwindow.h"
#include "settings.h"
#include "settingsdialog.h"

#include <KActionCollection>
#include <KFilePlacesModel>
#include <KSharedConfig>
#include <KToolBar>

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QAction>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QHash>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QSet>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include <QWidgetAction>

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

// Lists icon-only buttons that a screen reader could not name.
QStringList unnamedButtons(const QWidget *root)
{
    QStringList unnamed;
    const auto buttons = root->findChildren<QAbstractButton *>();
    for (const QAbstractButton *button : buttons) {
        // Line edits name their own clear and action buttons.
        if (button->isHidden() || !button->text().trimmed().isEmpty() || button->inherits("QLineEditIconButton")) {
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

// KDE HIG title capitalization: words start uppercase except short
// conjunctions, articles and prepositions that are not the first or last word.
QStringList lowercaseWords(const QString &label)
{
    static const QStringList minor = {u"a"_s,   u"an"_s, u"and"_s, u"as"_s, u"at"_s,  u"but"_s, u"by"_s, u"for"_s, u"from"_s, u"in"_s,  u"into"_s,
                                      u"nor"_s, u"of"_s, u"on"_s,  u"or"_s, u"per"_s, u"the"_s, u"to"_s, u"via"_s, u"vs"_s,   u"with"_s};
    QString plain = label;
    plain.remove(u'&');
    plain.remove(QCoreApplication::applicationName());
    plain.remove(u'\u2026');
    const QStringList words = plain.split(u' ', Qt::SkipEmptyParts);
    QStringList lower;
    for (int i = 0; i < words.size(); ++i) {
        const QString &word = words.at(i);
        if (!word.front().isLower()) {
            continue;
        }
        const bool edge = i == 0 || i == words.size() - 1;
        if (!edge && minor.contains(word)) {
            continue;
        }
        lower.append(word);
    }
    return lower;
}

// Whether @p widget, or a parent below @p root, is hidden other than as an
// inactive page of a stacked widget, such as another settings page or tab.
bool hiddenOutsidePages(const QWidget *widget, const QWidget *root)
{
    for (const QWidget *w = widget; w && w != root; w = w->parentWidget()) {
        if (w->isHidden() && !qobject_cast<const QStackedWidget *>(w->parentWidget())) {
            return true;
        }
    }
    return false;
}

// KDE Frameworks' private widgets, such as KPageDialog's page list, are named upstream.
bool frameworkPrivate(const QWidget *widget)
{
    return QString::fromLatin1(widget->metaObject()->className()).startsWith(u"KDEPrivate::"_s);
}

// Lists item views and text inputs with no accessible name, tooltip,
// placeholder or label buddy, which screen readers announce without a name.
QStringList unnamedInputs(const QWidget *root, bool includeOtherPages = false)
{
    QSet<const QWidget *> labelled;
    const auto labels = root->findChildren<QLabel *>();
    for (const QLabel *label : labels) {
        if (label->buddy()) {
            labelled.insert(label->buddy());
        }
    }
    QList<QWidget *> widgets;
    const auto views = root->findChildren<QAbstractItemView *>();
    for (QWidget *view : views) {
        widgets.append(view);
    }
    const auto edits = root->findChildren<QLineEdit *>();
    for (QWidget *edit : edits) {
        // Combo boxes and spin boxes name their embedded editors.
        if (!qobject_cast<QComboBox *>(edit->parentWidget()) && !qobject_cast<QAbstractSpinBox *>(edit->parentWidget())) {
            widgets.append(edit);
        }
    }
    QStringList unnamed;
    for (const QWidget *widget : std::as_const(widgets)) {
        const bool present = includeOtherPages ? !hiddenOutsidePages(widget, root) : widget->isVisibleTo(root);
        if (!present || frameworkPrivate(widget) || qobject_cast<const QAbstractItemView *>(widget->parentWidget()) || labelled.contains(widget)) {
            continue;
        }
        const auto *edit = qobject_cast<const QLineEdit *>(widget);
        if (widget->accessibleName().isEmpty() && widget->toolTip().isEmpty() && !(edit && !edit->placeholderText().isEmpty())) {
            unnamed.append(describe(widget));
        }
    }
    return unnamed;
}

bool scopedToWidget(const QAction *action)
{
    return action->shortcutContext() == Qt::WidgetShortcut || action->shortcutContext() == Qt::WidgetWithChildrenShortcut;
}
}

class ActionConsistencyTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        QVERIFY(QDir(m_root.path()).mkpath(u"a"_s));
        QVERIFY(QDir(m_root.path()).mkpath(u"b"_s));
        Settings::self()->setDefaults();
        Settings::setStartupMode(Settings::EnumStartupMode::RestoreSession);
        Settings::self()->save();
        KSharedConfig::openStateConfig()->deleteGroup(u"Session"_s);
    }

    void actionsHaveConsistentLabels()
    {
        MainWindow window;
        QStringList problems;
        const auto actions = window.actionCollection()->actions();
        for (const QAction *action : actions) {
            if (action->isSeparator()) {
                continue;
            }
            const QString text = action->text();
            const QString name = action->objectName();
            if (text.trimmed().isEmpty()) {
                problems.append(name + u": no text"_s);
                continue;
            }
            if (text.contains(u"..."_s)) {
                problems.append(name + u": uses three dots instead of an ellipsis: "_s + text);
            }
            if (text != text.trimmed() || text.contains(u"  "_s)) {
                problems.append(name + u": stray whitespace: \""_s + text + u'"');
            }
            // The folder format entry is a disabled status line, so it uses sentence style.
            const bool statusLine = name == u"folder_format_source"_s;
            if (const QStringList lower = lowercaseWords(text); !statusLine && !lower.isEmpty()) {
                problems.append(name + u": not title case ("_s + lower.join(u", "_s) + u"): "_s + text);
            }
            if (text.count(u'&') - 2 * text.count(u"&&"_s) > 1) {
                problems.append(name + u": more than one accelerator marker: "_s + text);
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(u"\n"_s + problems.join(u'\n')));
    }

    void defaultShortcutsDoNotConflict()
    {
        MainWindow window;
        QHash<QKeySequence, QStringList> owners;
        const auto actions = window.actionCollection()->actions();
        for (QAction *action : actions) {
            if (scopedToWidget(action)) {
                continue;
            }
            const auto shortcuts = KActionCollection::defaultShortcuts(action);
            for (const QKeySequence &shortcut : shortcuts) {
                if (!shortcut.isEmpty()) {
                    owners[shortcut].append(action->objectName());
                }
            }
        }
        QStringList problems;
        for (auto it = owners.cbegin(); it != owners.cend(); ++it) {
            if (it.value().size() > 1) {
                QStringList names = it.value();
                names.sort();
                problems.append(it.key().toString(QKeySequence::PortableText) + u": "_s + names.join(u", "_s));
            }
        }
        problems.sort();
        QVERIFY2(problems.isEmpty(), qPrintable(u"\n"_s + problems.join(u'\n')));
    }

    void mainWindowIconButtonsHaveAccessibleNames()
    {
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"a"_s)), QUrl::fromLocalFile(m_root.filePath(u"b"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const QStringList unnamed = unnamedButtons(&window);
        QVERIFY2(unnamed.isEmpty(), qPrintable(u"\n"_s + unnamed.join(u'\n')));
    }

    void menusDoNotRepeatLabels()
    {
        MainWindow window;
        QStringList problems;
        const auto menus = window.menuBar()->findChildren<QMenu *>();
        for (QMenu *menu : menus) {
            Q_EMIT menu->aboutToShow();
            QHash<QString, int> seen;
            const auto actions = menu->actions();
            for (const QAction *action : actions) {
                if (action->isSeparator() || !action->isVisible() || action->text().isEmpty()) {
                    continue;
                }
                QString label = action->text();
                label.remove(u'&');
                if (++seen[label] == 2) {
                    problems.append(describe(menu) + u": "_s + label);
                }
            }
        }
        problems.sort();
        QVERIFY2(problems.isEmpty(), qPrintable(u"\n"_s + problems.join(u'\n')));
    }

    void toolbarActionsHaveIcons()
    {
        MainWindow window;
        QStringList problems;
        const auto toolBars = window.toolBars();
        for (const KToolBar *toolBar : toolBars) {
            const auto actions = toolBar->actions();
            for (const QAction *action : actions) {
                if (action->isSeparator() || qobject_cast<const QWidgetAction *>(action)) {
                    continue;
                }
                if (action->icon().isNull()) {
                    problems.append(toolBar->objectName() + u": "_s + action->objectName());
                }
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(u"\n"_s + problems.join(u'\n')));
    }

    void mainWindowViewsAndInputsHaveAccessibleNames()
    {
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"a"_s)), QUrl::fromLocalFile(m_root.filePath(u"b"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const QStringList unnamed = unnamedInputs(&window);
        QVERIFY2(unnamed.isEmpty(), qPrintable(u"\n"_s + unnamed.join(u'\n')));
    }

    void preferencesViewsAndInputsHaveAccessibleNames()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        // Guard against a vacuous pass: Preferences creates its pages up front.
        QVERIFY(dialog.findChildren<QLineEdit *>().size() > 20);
        QVERIFY(dialog.findChildren<QAbstractItemView *>().size() > 10);
        const QStringList unnamed = unnamedInputs(&dialog, true);
        QVERIFY2(unnamed.isEmpty(), qPrintable(u"\n"_s + QString::number(unnamed.size()) + u"\n"_s + unnamed.join(u'\n')));
    }

    void preferencesIconButtonsHaveAccessibleNames()
    {
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        const QStringList unnamed = unnamedButtons(&dialog);
        QVERIFY2(unnamed.isEmpty(), qPrintable(u"\n"_s + unnamed.join(u'\n')));
    }

private:
    QTemporaryDir m_root;
};

QTEST_MAIN(ActionConsistencyTest)
#include "actionconsistencytest.moc"
