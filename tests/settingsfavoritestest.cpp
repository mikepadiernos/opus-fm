// SPDX-License-Identifier: GPL-3.0-or-later

#include "mainwindow.h"
#include "settings.h"
#include "settingsdialog.h"
#include "settingspages.h"
#include "settingspersistence.h"

#include <KActionCollection>
#include <KActionMenu>
#include <KConfigGroup>
#include <KFilePlacesModel>
#include <KStandardShortcut>

#include <QDialogButtonBox>
#include <QFile>
#include <QLineEdit>
#include <QMenu>
#include <QPointer>
#include <QPushButton>
#include <QSet>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTest>
#include <QToolButton>

#include <algorithm>
#include <memory>

using namespace Qt::StringLiterals;
using SettingsPages::PageRef;

/// Checks that Preferences pages can be marked as favourites and opened from them, and that it reopens where it closed.
class SettingsFavoritesTest : public QObject
{
    Q_OBJECT

private:
    QToolButton *button() const
    {
        return m_dialog->findChild<QToolButton *>(u"favoritePagesButton"_s);
    }

    QLineEdit *searchField() const
    {
        QWidget *container = m_dialog->findChild<QWidget *>(u"KPageView::Search"_s);
        return container ? container->findChild<QLineEdit *>() : nullptr;
    }

    static QList<PageRef> storedFavorites()
    {
        return SettingsPages::favorites(SettingsPages::stateGroup());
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
        SettingsPages::stateGroup().deleteGroup();
        m_window = std::make_unique<MainWindow>();
        m_dialog = std::make_unique<SettingsDialog>(m_window->findChild<KFilePlacesModel *>(), m_window.get());
    }

    void cleanup()
    {
        m_dialog.reset();
        m_window.reset();
        SettingsPages::stateGroup().deleteGroup();
    }

    void everyTabHasAStableKey()
    {
        const QList<PageRef> refs = m_dialog->pageRefs();
        const auto widgets = m_dialog->findChildren<QWidget *>();
        const qsizetype tabs = std::count_if(widgets.cbegin(), widgets.cend(), [](const QWidget *widget) {
            return widget->property("settingsTabKey").isValid();
        });
        QCOMPARE(refs.size(), tabs);
        QVERIFY(tabs > 100);
        QSet<QString> seen;
        for (const PageRef &ref : refs) {
            QVERIFY2(ref.isValid(), qPrintable(ref.toString()));
            QVERIFY2(m_dialog->pageIds().contains(ref.page), qPrintable(ref.page));
            QVERIFY2(!seen.contains(ref.toString()), qPrintable(ref.toString()));
            seen.insert(ref.toString());
            QVERIFY2(m_dialog->showPageRef(ref), qPrintable(ref.toString()));
            QCOMPARE(m_dialog->currentPageRef(), ref);
            QVERIFY(m_dialog->pageRefTitle(ref).contains(u" › "_s));
        }
        // Keys follow the English titles, but stay as they are when a title is translated.
        QVERIFY(refs.contains(PageRef{u"window"_s, u"previews"_s}));
        QVERIFY(refs.contains(PageRef{u"plasma"_s, u"kwin"_s}));
        QVERIFY(refs.contains(PageRef{u"org.kde.opusfilemanager"_s, u"presentation"_s}));
        QCOMPARE(m_dialog->pageRefTitle({u"window"_s, u"previews"_s}), u"Interface › Previews"_s);
        QVERIFY(m_dialog->pageRefTitle({u"window"_s, u"removed"_s}).isEmpty());
        QVERIFY(!m_dialog->showPageRef({u"window"_s, u"removed"_s}));
        QVERIFY(!m_dialog->showPageRef({u"removed"_s, u"previews"_s}));
    }

    void markingAPageKeepsTheSettings()
    {
        const SettingsPersistence::Entries before = SettingsPersistence::stored(*Settings::self());
        const PageRef previews{u"window"_s, u"previews"_s};
        QVERIFY(m_dialog->showPageRef(previews));
        QToolButton *star = button();
        QVERIFY(star);
        QVERIFY(!star->isChecked());
        QVERIFY(star->toolTip().contains(u"Add Interface › Previews to the favorite pages"_s));
        star->click();
        QCOMPARE(storedFavorites(), QList<PageRef>{previews});
        QVERIFY(star->isChecked());
        QVERIFY(star->toolTip().contains(u"Remove Interface › Previews"_s));
        QCOMPARE(SettingsPages::titles(SettingsPages::stateGroup()).value(previews.toString()), u"Interface › Previews"_s);
        // Marking isn't a change to apply.
        QVERIFY(!m_dialog->button(QDialogButtonBox::Apply)->isEnabled());
        QCOMPARE(SettingsPersistence::stored(*Settings::self()), before);

        // Another tab isn't marked, and the button follows the tab shown.
        const PageRef kwin{u"plasma"_s, u"kwin"_s};
        QVERIFY(m_dialog->showPageRef(kwin));
        QVERIFY(!star->isChecked());
        m_dialog->toggleFavoritePage();
        QCOMPARE(storedFavorites(), (QList<PageRef>{previews, kwin}));
        m_dialog->toggleFavoritePage();
        QCOMPARE(storedFavorites(), QList<PageRef>{previews});
        QVERIFY(!star->isChecked());
    }

    void bookmarkKeysMarkThePage()
    {
        m_dialog->show();
        QVERIFY(QTest::qWaitForWindowActive(m_dialog.get()));
        QVERIFY(m_dialog->showPageRef({u"tag"_s, u"search"_s}));
        const QKeySequence keys = KStandardShortcut::addBookmark().value(0);
        QVERIFY(!keys.isEmpty());
        QTest::keySequence(m_dialog.get(), keys);
        QCOMPARE(storedFavorites(), (QList<PageRef>{{u"tag"_s, u"search"_s}}));
    }

    void menuListsAndOpensFavorites()
    {
        QMenu *menu = button()->menu();
        QVERIFY(menu);
        Q_EMIT menu->aboutToShow();
        QAction *toggle = menu->findChild<QAction *>(u"toggleFavoritePage"_s);
        QVERIFY(toggle);
        QCOMPARE(toggle->text(), u"Add Page to Favorites"_s);
        bool placeholder = false;
        for (const QAction *action : menu->actions()) {
            placeholder |= action->text() == u"No favorite pages"_s && !action->isEnabled();
        }
        QVERIFY(placeholder);

        const PageRef previews{u"window"_s, u"previews"_s};
        const PageRef gone{u"window"_s, u"removed"_s};
        KConfigGroup group = SettingsPages::stateGroup();
        SettingsPages::setFavorites(group, {gone, previews});
        Q_EMIT menu->aboutToShow();
        // A favourite whose tab no longer exists isn't offered, but is kept.
        QVERIFY(!menu->findChild<QAction *>(u"favoritePage:window/removed"_s));
        QCOMPARE(storedFavorites().size(), 2);
        QAction *open = menu->findChild<QAction *>(u"favoritePage:window/previews"_s);
        QVERIFY(open);
        QCOMPARE(open->text(), u"Interface › Previews"_s);
        open->trigger();
        QCOMPARE(m_dialog->currentPageRef(), previews);
        Q_EMIT menu->aboutToShow();
        QCOMPARE(menu->findChild<QAction *>(u"toggleFavoritePage"_s)->text(), u"Remove Page from Favorites"_s);
    }

    void openingAPageEndsASearch()
    {
        QLineEdit *field = searchField();
        QVERIFY(field);
        field->setText(u"sidebar icon"_s);
        QCOMPARE(m_dialog->currentPageRef().page, u"configure"_s);
        const PageRef kwin{u"plasma"_s, u"kwin"_s};
        QVERIFY(m_dialog->showPageRef(kwin));
        QVERIFY(field->text().isEmpty());
        QCOMPARE(m_dialog->currentPageRef(), kwin);
    }

    void reopensAtTheLastPage()
    {
        const PageRef dates{u"preferences-desktop-locale"_s, u"dates"_s};
        QVERIFY(m_dialog->showPageRef(dates));
        m_dialog->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_dialog.get()));
        m_dialog->reject();
        QCOMPARE(SettingsPages::lastPage(SettingsPages::stateGroup()), std::optional<PageRef>(dates));
        m_dialog.reset();
        m_dialog = std::make_unique<SettingsDialog>(m_window->findChild<KFilePlacesModel *>(), m_window.get());
        QCOMPARE(m_dialog->currentPageRef(), dates);

        // A page that no longer exists opens the first page.
        SettingsPages::stateGroup().writeEntry("LastPage", u"window/removed"_s);
        m_dialog.reset();
        m_dialog = std::make_unique<SettingsDialog>(m_window->findChild<KFilePlacesModel *>(), m_window.get());
        QCOMPARE(m_dialog->currentPageRef().page, m_dialog->pageIds().first());
    }

    void mainWindowListsTheFavorites()
    {
        m_dialog.reset();
        auto *menuAction = qobject_cast<KActionMenu *>(m_window->actionCollection()->action(u"settings_favorite_pages"_s));
        QVERIFY(menuAction);
        QMenu *menu = menuAction->menu();
        Q_EMIT menu->aboutToShow();
        QCOMPARE(menu->actions().size(), 1);
        QVERIFY(!menu->actions().first()->isEnabled());

        const PageRef kwin{u"plasma"_s, u"kwin"_s};
        const PageRef untitled{u"tag"_s, u"search"_s};
        const PageRef gone{u"window"_s, u"removed"_s};
        KConfigGroup group = SettingsPages::stateGroup();
        SettingsPages::setFavorites(group, {kwin, untitled, gone});
        SettingsPages::setTitles(group, {{kwin.toString(), u"KDE Plasma › KWin"_s}, {gone.toString(), u"Interface › Removed"_s}});
        Q_EMIT menu->aboutToShow();
        QAction *open = menu->findChild<QAction *>(u"favoritePage:plasma/kwin"_s);
        QVERIFY(open);
        QCOMPARE(open->text(), u"KDE Plasma › KWin"_s);
        // Without a title from Preferences, a favourite isn't offered.
        QVERIFY(!menu->findChild<QAction *>(u"favoritePage:tag/search"_s));

        open->trigger();
        QPointer<SettingsDialog> opened = qobject_cast<SettingsDialog *>(KConfigDialog::exists(QLatin1String(SettingsDialog::Name)));
        QVERIFY(opened);
        QCOMPARE(opened->currentPageRef(), kwin);
        // Preferences names the favourites it has a tab for, and drops the others' titles but not the favourites.
        const QHash<QString, QString> titles = SettingsPages::titles(SettingsPages::stateGroup());
        QCOMPARE(titles.value(untitled.toString()), u"Tagging › Search"_s);
        QVERIFY(!titles.contains(gone.toString()));
        QCOMPARE(SettingsPages::favorites(SettingsPages::stateGroup()).size(), 3);
        Q_EMIT menu->aboutToShow();
        QVERIFY(menu->findChild<QAction *>(u"favoritePage:tag/search"_s));
        QVERIFY(!menu->findChild<QAction *>(u"favoritePage:window/removed"_s));
        delete opened.data();
    }

private:
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<SettingsDialog> m_dialog;
};

QTEST_MAIN(SettingsFavoritesTest)

#include "settingsfavoritestest.moc"
