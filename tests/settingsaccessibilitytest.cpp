// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsaccessibility.h"
#include "mainwindow.h"
#include "settings.h"
#include "settingsdialog.h"
#include "settingspersistence.h"

#include <KFilePlacesModel>
#include <KLineEdit>
#include <KPageWidget>
#include <KUrlRequester>

#include <QAbstractItemView>
#include <QAccessible>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QTabBar>
#include <QTabWidget>
#include <QTest>

using namespace Qt::StringLiterals;

namespace
{
QStringList announcements;

void recordAnnouncement(QAccessibleEvent *event)
{
    if (event->type() == QAccessible::Announcement) {
        announcements.append(static_cast<QAccessibleAnnouncementEvent *>(event)->message());
    }
}

// The sample widgets of the colour and stylesheet previews are left out of the Tab order.
bool inPreview(const QWidget *widget)
{
    for (const QWidget *parent = widget->parentWidget(); parent; parent = parent->parentWidget()) {
        if (parent->objectName() == u"colourPreview"_s || parent->objectName() == u"styleSheetPreview"_s) {
            return true;
        }
    }
    return false;
}

// Where widget is, by the nearest named ancestor, for failure messages.
QString describe(const QWidget *widget)
{
    QString where;
    for (const QWidget *parent = widget->parentWidget(); parent && where.isEmpty(); parent = parent->parentWidget()) {
        if (!parent->objectName().isEmpty() && !parent->objectName().startsWith(u"qt_"_s)) {
            where = parent->objectName();
        }
    }
    return QString::fromLatin1(widget->metaObject()->className()) + u' ' + widget->objectName() + u" in "_s + where;
}
}

class SettingsAccessibilityTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        QFile::remove(SettingsPersistence::filePath(*Settings::self()->config()));
        Settings::self()->config()->reparseConfiguration();
        Settings::self()->setDefaults();
        Settings::setConfirmClosingMultipleTabs(false);
        QVERIFY(Settings::self()->save());
        m_window = std::make_unique<MainWindow>();
        m_dialog = std::make_unique<SettingsDialog>(m_window->findChild<KFilePlacesModel *>(), m_window.get());
    }

    void cleanup()
    {
        QAccessible::installUpdateHandler(nullptr);
        m_dialog.reset();
        m_window.reset();
    }

    void everyControlHasANameAndTakesFocus()
    {
        const auto widgets = m_dialog->findChildren<QWidget *>();
        int controls = 0;
        QStringList unnamed;
        QStringList unreachable;
        for (QWidget *widget : widgets) {
            if (!SettingsAccessibility::isControl(widget)) {
                continue;
            }
            ++controls;
            if (SettingsAccessibility::name(widget).isEmpty()) {
                unnamed.append(describe(widget));
            }
            if (!(widget->focusPolicy() & Qt::TabFocus) && !inPreview(widget)) {
                unreachable.append(describe(widget));
            }
        }
        QVERIFY2(controls > 500, qPrintable(QString::number(controls)));
        QVERIFY2(unnamed.isEmpty(), qPrintable(unnamed.join(u"; "_s)));
        QVERIFY2(unreachable.isEmpty(), qPrintable(unreachable.join(u"; "_s)));
    }

    void partsOfAFieldTakeItsName()
    {
        auto *home = m_dialog->findChild<KUrlRequester *>(u"kcfg_HomeUrl"_s);
        QVERIFY(home);
        QCOMPARE(home->lineEdit()->accessibleName(), u"Home folder"_s);
        QVERIFY2(home->button()->accessibleName().startsWith(u"Home folder, "_s), qPrintable(home->button()->accessibleName()));

        // A form row whose field is a layout labels the layout's first control.
        auto *destination = m_dialog->findChild<QLineEdit *>(u"kcfg_GalleryBatchDestination"_s);
        QVERIFY(destination);
        QVERIFY2(SettingsAccessibility::name(destination).startsWith(u"Default batch destination"_s), qPrintable(SettingsAccessibility::name(destination)));

        const auto views = m_dialog->findChild<KPageWidget *>()->findChildren<QAbstractItemView *>(Qt::FindDirectChildrenOnly);
        QVERIFY(!views.isEmpty());
        for (QAbstractItemView *view : views) {
            QCOMPARE(view->accessibleName(), u"Preferences pages"_s);
        }
    }

    void namingLeavesNamedControlsAndUsesGroupsAndPlaceholders()
    {
        QWidget root;
        auto *form = new QFormLayout(&root);
        auto *row = new QHBoxLayout;
        auto *edit = new QLineEdit;
        auto *browse = new QPushButton;
        browse->setToolTip(u"Choose a folder\nMore detail"_s);
        row->addWidget(edit);
        row->addWidget(browse);
        form->addRow(u"&Destination:"_s, row);
        auto *search = new QLineEdit;
        search->setPlaceholderText(u"Search…"_s);
        form->addRow(search);
        auto *named = new QComboBox;
        named->setAccessibleName(u"Kept"_s);
        form->addRow(named);
        SettingsAccessibility::nameControls(&root);
        QVERIFY2(SettingsAccessibility::name(edit).startsWith(u"Destination"_s), qPrintable(SettingsAccessibility::name(edit)));
        QCOMPARE(SettingsAccessibility::name(search), u"Search"_s);
        QCOMPARE(named->accessibleName(), u"Kept"_s);
        // The button isn't the label's buddy, so it has no name of its own and none around it.
        QCOMPARE(browse->accessibleName(), u"Choose a folder"_s);
    }

    void folderErrorsReachTheFocusedTextField()
    {
        QAccessible::setActive(true);
        QAccessible::installUpdateHandler(recordAnnouncement);
        announcements.clear();
        auto *home = m_dialog->findChild<KUrlRequester *>(u"kcfg_HomeUrl"_s);
        auto *problem = m_dialog->findChild<QLabel *>(u"kcfg_HomeUrlProblem"_s);
        QVERIFY(home);
        QVERIFY(problem);
        QCOMPARE(home->focusProxy(), home->lineEdit());

        home->setText(u"relative"_s);
        QVERIFY(!problem->text().isEmpty());
        QCOMPARE(home->accessibleDescription(), problem->text());
        QCOMPARE(home->lineEdit()->accessibleDescription(), problem->text());
        QCOMPARE(announcements, QStringList{problem->text()});

        // Typing on with the same problem doesn't repeat it.
        home->setText(u"relative2"_s);
        QCOMPARE(announcements.size(), 1);

        home->setText(QDir::homePath());
        QVERIFY(home->lineEdit()->accessibleDescription().isEmpty());
        QCOMPARE(announcements.size(), 1);
    }

    void unavailableReasonsReachTheFocusedTextField()
    {
        auto *left = m_dialog->findChild<KUrlRequester *>(u"kcfg_LeftStartUrl"_s);
        QVERIFY(left);
        QVERIFY(!left->isEnabled());
        QCOMPARE(left->lineEdit()->accessibleDescription(), u"Available when On startup is Open fixed folders"_s);
    }

    void pageKeysMoveThroughTabsAndPages()
    {
        m_dialog->show();
        QVERIFY(QTest::qWaitForWindowActive(m_dialog.get()));
        const QStringList ids = m_dialog->pageIds();
        QVERIFY(ids.size() > 2);
        // The page's own tabs, not those of a tab inside it.
        const auto tabsShown = [this]() -> QTabWidget * {
            QWidget *page = m_dialog->currentPage()->widget();
            const auto all = page->findChildren<QTabWidget *>();
            for (QTabWidget *tabs : all) {
                bool nested = false;
                for (QWidget *parent = tabs->parentWidget(); parent && parent != page; parent = parent->parentWidget()) {
                    nested = nested || qobject_cast<QTabWidget *>(parent);
                }
                if (!nested) {
                    return tabs;
                }
            }
            return nullptr;
        };
        const auto press = [this](Qt::Key key) {
            QWidget *target = QApplication::focusWidget() ? QApplication::focusWidget() : m_dialog.get();
            QTest::keyClick(target, key, Qt::ControlModifier);
        };

        // A page with several tabs, which isn't the last page.
        qsizetype tabbed = -1;
        for (qsizetype index = 0; index + 1 < ids.size() && tabbed < 0; ++index) {
            m_dialog->showPage(ids.at(index), 0);
            if (tabsShown() && tabsShown()->count() > 1) {
                tabbed = index;
            }
        }
        QVERIFY(tabbed >= 0);
        QTabWidget *first = tabsShown();
        first->widget(0)->setFocus();
        press(Qt::Key_PageDown);
        QCOMPARE(tabsShown(), first);
        QCOMPARE(first->currentIndex(), 1);
        QCOMPARE(QApplication::focusWidget(), first->tabBar());

        // After the last tab comes the first tab of the next page.
        m_dialog->showPage(ids.at(tabbed), first->count() - 1);
        press(Qt::Key_PageDown);
        QVERIFY(tabsShown() != first);
        QCOMPARE(tabsShown()->currentIndex(), 0);
        press(Qt::Key_PageUp);
        QCOMPARE(tabsShown(), first);
        QCOMPARE(first->currentIndex(), first->count() - 1);

        // Before the first tab of the first page comes the last tab of the last page.
        m_dialog->showPage(ids.first(), 0);
        QTabWidget *start = tabsShown();
        press(Qt::Key_PageUp);
        QTabWidget *last = tabsShown();
        QVERIFY(last != start);
        QCOMPARE(last->currentIndex(), last->count() - 1);

        // Focus in the sidebar stays there.
        auto *sidebar = m_dialog->findChild<KPageWidget *>()->findChildren<QAbstractItemView *>(Qt::FindDirectChildrenOnly).value(0);
        QVERIFY(sidebar);
        sidebar->setFocus();
        press(Qt::Key_PageDown);
        QCOMPARE(tabsShown(), start);
        QCOMPARE(QApplication::focusWidget(), sidebar);
    }

private:
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<SettingsDialog> m_dialog;
};

QTEST_MAIN(SettingsAccessibilityTest)
#include "settingsaccessibilitytest.moc"
