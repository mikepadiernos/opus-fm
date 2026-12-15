// SPDX-License-Identifier: GPL-3.0-or-later

#include "mainwindow.h"
#include "settings.h"
#include "settingsaccessibility.h"
#include "settingsdialog.h"
#include "settingspersistence.h"
#include "settingssearchfield.h"

#include <KFilePlacesModel>
#include <KPageWidget>
#include <KPageWidgetModel>
#include <KWindowSystem>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QPointer>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTabBar>
#include <QTabWidget>
#include <QTest>

#include <algorithm>
#include <memory>

using namespace Qt::StringLiterals;

class SettingsSearchUiTest : public QObject
{
    Q_OBJECT

private:
    QLineEdit *field() const
    {
        QWidget *container = m_dialog->findChild<QWidget *>(u"KPageView::Search"_s);
        return container ? container->findChild<QLineEdit *>() : nullptr;
    }

    KPageWidget *pages() const
    {
        return m_dialog->findChild<KPageWidget *>();
    }

    QListView *sidebar() const
    {
        const auto views = pages()->findChildren<QListView *>(Qt::FindDirectChildrenOnly);
        return views.isEmpty() ? nullptr : views.first();
    }

    QStringList listedPages() const
    {
        QStringList names;
        QListView *list = sidebar();
        for (int row = 0; row < list->model()->rowCount(); ++row) {
            if (!list->isRowHidden(row)) {
                names.append(list->model()->index(row, 0).data().toString());
            }
        }
        return names;
    }

    QTabWidget *currentTabs() const
    {
        return pages()->currentPage()->widget()->findChild<QTabWidget *>();
    }

    QString currentTab() const
    {
        QTabWidget *tabs = currentTabs();
        return tabs ? tabs->tabText(tabs->currentIndex()) : QString();
    }

    static bool highlighted(const QWidget *widget)
    {
        return widget->findChild<QWidget *>(QLatin1String(SettingsSearchField::HighlightName), Qt::FindDirectChildrenOnly);
    }

    // Whether the tab shown in tabs is highlighted as holding a match.
    static bool currentTabHighlighted(QTabWidget *tabs)
    {
        const auto shown = tabs->tabBar()->findChildren<QWidget *>(QLatin1String(SettingsSearchField::HighlightName), Qt::FindDirectChildrenOnly);
        return std::any_of(shown.cbegin(), shown.cend(), [tabs](const QWidget *highlight) {
            return highlight->geometry() == tabs->tabBar()->tabRect(tabs->currentIndex());
        });
    }

    void showDialog()
    {
        m_dialog->show();
        QVERIFY(QTest::qWaitForWindowActive(m_dialog.get()));
    }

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
        m_dialog.reset();
        m_window.reset();
    }

    void takesOverTheSidebarField()
    {
        QLineEdit *edit = field();
        QVERIFY(edit);
        QVERIFY(edit->isEnabled());
        QCOMPARE(edit->placeholderText(), u"Search settings…"_s);
        QCOMPARE(SettingsAccessibility::name(edit), u"Search settings"_s);
        QVERIFY(edit->toolTip().startsWith(u"Find settings by name or description"_s));
        QCOMPARE(listedPages().size(), m_dialog->pageIds().size());
    }

    void listsMatchingPagesAndShowsTheBestMatch()
    {
        m_dialog->showPage(u"plasma"_s, 0);
        field()->setText(u"sidebar icon"_s);
        QCOMPARE(pages()->currentPage()->name(), u"General"_s);
        QCOMPARE(currentTab(), u"Settings Dialog"_s);
        const QStringList listed = listedPages();
        QVERIFY(listed.contains(u"General"_s));
        QVERIFY(!listed.contains(u"Archives"_s));
        QVERIFY(listed.size() < m_dialog->pageIds().size());
        QVERIFY(highlighted(m_dialog->findChild<QSpinBox *>(u"kcfg_SidebarIconSize"_s)));
        QVERIFY(currentTabHighlighted(currentTabs()));
    }

    void matchesDescriptionsAndIgnoresAccents()
    {
        // KDE Frameworks' own search, which this replaces, runs 400 ms after a change and matches no tooltips.
        field()->setText(u"withóut fólders or a workspace"_s);
        QTest::qWait(600);
        QCOMPARE(pages()->currentPage()->name(), u"KDE Plasma"_s);
        QCOMPARE(currentTabs()->currentWidget()->objectName(), u"systemTrayPage"_s);
        const QStringList listed = listedPages();
        QVERIFY(listed.contains(u"KDE Plasma"_s));
        QVERIFY(listed.size() < m_dialog->pageIds().size());
        QVERIFY(highlighted(m_dialog->findChild<QCheckBox *>(u"kcfg_StartHiddenInTray"_s)));
    }

    void matchesContextualHelp()
    {
        // SettingsHelp's text for DragFromAnywhere, which its label doesn't contain.
        field()->setText(u"rubber band"_s);
        QVERIFY(highlighted(m_dialog->findChild<QCheckBox *>(u"kcfg_DragFromAnywhere"_s)));
    }

    void findsTabsAndFocusesThem()
    {
        showDialog();
        field()->setFocus();
        QTest::keyClicks(field(), u"command palette"_s);
        QCOMPARE(pages()->currentPage()->name(), u"Keyboard"_s);
        QCOMPARE(currentTab(), u"Command Palette"_s);
        QVERIFY(currentTabHighlighted(currentTabs()));
        QTest::keyClick(field(), Qt::Key_Return);
        QTRY_COMPARE(QApplication::focusWidget(), currentTabs()->tabBar());
        QVERIFY(m_dialog->isVisible());
    }

    void returnFocusesTheBestMatchWithoutClosing()
    {
        showDialog();
        field()->setFocus();
        QTest::keyClicks(field(), u"sidebar icon"_s);
        QTest::keyClick(field(), Qt::Key_Return);
        auto *size = m_dialog->findChild<QSpinBox *>(u"kcfg_SidebarIconSize"_s);
        QTRY_COMPARE(QApplication::focusWidget(), size);
        QVERIFY(m_dialog->isVisible());
        QCOMPARE(m_dialog->result(), 0);
    }

    void choosingAListedPageShowsItsBestMatch()
    {
        showDialog();
        field()->setText(u"tray"_s);
        auto *model = qobject_cast<KPageWidgetModel *>(sidebar()->model());
        QVERIFY(model);
        int checked = 0;
        for (int row = 0; row < model->rowCount(); ++row) {
            if (sidebar()->isRowHidden(row)) {
                continue;
            }
            pages()->setCurrentPage(model->item(model->index(row, 0)));
            QTabWidget *tabs = currentTabs();
            const auto inTab = tabs->currentWidget()->findChildren<QWidget *>(QLatin1String(SettingsSearchField::HighlightName));
            QVERIFY2(currentTabHighlighted(tabs) || !inTab.isEmpty(), qPrintable(pages()->currentPage()->name()));
            ++checked;
        }
        QVERIFY2(checked >= 2, qPrintable(QString::number(checked)));
    }

    void downMovesToThePagesAndEscapeClears()
    {
        showDialog();
        field()->setFocus();
        QTest::keyClicks(field(), u"tray"_s);
        QTest::keyClick(field(), Qt::Key_Down);
        QTRY_COMPARE(QApplication::focusWidget(), sidebar());
        const QString shown = pages()->currentPage()->name();
        field()->setFocus();
        QTest::keyClick(field(), Qt::Key_Escape);
        QVERIFY(field()->text().isEmpty());
        QVERIFY(m_dialog->isVisible());
        QCOMPARE(listedPages().size(), m_dialog->pageIds().size());
        QCOMPARE(pages()->currentPage()->name(), shown);
        QVERIFY(m_dialog->findChildren<QWidget *>(QLatin1String(SettingsSearchField::HighlightName)).isEmpty());
    }

    void ctrlFFocusesTheField()
    {
        showDialog();
        m_dialog->findChild<QSpinBox *>(u"kcfg_SidebarIconSize"_s)->setFocus();
        field()->setText(u"tray"_s);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_F, Qt::ControlModifier);
        QTRY_COMPARE(QApplication::focusWidget(), field());
        QCOMPARE(field()->selectedText(), u"tray"_s);
    }

    void saysWhenNothingMatches()
    {
        const QString shown = pages()->currentPage()->name();
        field()->setText(u"zzqxv"_s);
        QVERIFY(listedPages().isEmpty());
        auto *note = m_dialog->findChild<QLabel *>(QLatin1String(SettingsSearchField::NoMatchName));
        QVERIFY(note);
        QVERIFY(!note->isHidden());
        QVERIFY(note->text().contains(u"zzqxv"_s));
        QCOMPARE(pages()->currentPage()->name(), shown);
        field()->clear();
        QVERIFY(note->isHidden());
        QCOMPARE(listedPages().size(), m_dialog->pageIds().size());
    }

    void hiddenControlsDontMatch()
    {
        if (KWindowSystem::isPlatformWayland()) {
            QSKIP("The note is shown on Wayland");
        }
        field()->setText(u"does not tell applications when they are minimized"_s);
        QVERIFY(listedPages().isEmpty());
    }

    void keepsFilteringWhenTheSidebarIsReplaced()
    {
        field()->setText(u"tray"_s);
        const QStringList listed = listedPages();
        QPointer<QListView> before = sidebar();
        auto *position = m_dialog->findChild<QComboBox *>(u"kcfg_SidebarTitlePosition"_s);
        position->setCurrentIndex(position->currentIndex() == 0 ? 1 : 0);
        QTRY_VERIFY(before.isNull());
        QCOMPARE(listedPages(), listed);
    }

private:
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<SettingsDialog> m_dialog;
};

QTEST_MAIN(SettingsSearchUiTest)
#include "settingssearchuitest.moc"
