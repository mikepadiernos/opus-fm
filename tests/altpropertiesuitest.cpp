// SPDX-License-Identifier: GPL-3.0-or-later

#include "folderview.h"
#include "mainwindow.h"
#include "pane.h"
#include "settings.h"

#include <KDirModel>
#include <KPropertiesDialog>
#include <KSharedConfig>

#include <QAbstractItemView>
#include <QDir>
#include <QFile>
#include <QHeaderView>
#include <QProxyStyle>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeView>

namespace
{
/// A style that opens items with a single click, as Plasma's single-click mode does.
class SingleClickStyle : public QProxyStyle
{
public:
    int styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget, QStyleHintReturn *returnData) const override
    {
        if (hint == QStyle::SH_ItemView_ActivateItemOnSingleClick) {
            return 1;
        }
        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }
};

class DoubleClickStyle : public QProxyStyle
{
public:
    int styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget, QStyleHintReturn *returnData) const override
    {
        if (hint == QStyle::SH_ItemView_ActivateItemOnSingleClick) {
            return 0;
        }
        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }
};
}

class AltPropertiesUiTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_root;

    QString path(const QString &relative) const
    {
        return QDir(m_root.path()).filePath(relative);
    }

    static QModelIndex indexNamed(QAbstractItemView *view, const QString &name)
    {
        const QAbstractItemModel *model = view->model();
        for (int row = 0; row < model->rowCount(); ++row) {
            const QModelIndex index = model->index(row, 0);
            if (index.data().toString() == name) {
                return index;
            }
        }
        return {};
    }

    /// A point on the item's icon, which every view treats as the item rather than empty space.
    static QPoint iconPoint(QAbstractItemView *view, const QString &name)
    {
        const QRect rect = view->visualRect(indexNamed(view, name));
        return QPoint(rect.left() + view->iconSize().width() / 2 + 2, rect.center().y());
    }

    /// Sends the events of a real double-click; QTest::mouseDClick sends only the double-click itself.
    static void doubleClick(QAbstractItemView *view, Qt::KeyboardModifiers modifiers, const QPoint &pos)
    {
        QWidget *viewport = view->viewport();
        QTest::mousePress(viewport, Qt::LeftButton, modifiers, pos);
        QTest::mouseRelease(viewport, Qt::LeftButton, modifiers, pos);
        QTest::mousePress(viewport, Qt::LeftButton, modifiers, pos);
        QTest::mouseDClick(viewport, Qt::LeftButton, modifiers, pos);
        QTest::mouseRelease(viewport, Qt::LeftButton, modifiers, pos);
    }

    static QStringList selectedNames(FolderView *view)
    {
        QStringList names;
        const KFileItemList items = view->selectedItems();
        for (const KFileItem &item : items) {
            names.append(item.name());
        }
        names.sort();
        return names;
    }

    static QList<KPropertiesDialog *> propertiesDialogs(MainWindow &window)
    {
        return window.findChildren<KPropertiesDialog *>();
    }

    static void closePropertiesDialogs(MainWindow &window)
    {
        const QList<KPropertiesDialog *> dialogs = propertiesDialogs(window);
        for (KPropertiesDialog *dialog : dialogs) {
            dialog->reject();
            delete dialog;
        }
    }

    /// Opens the test folder in the active pane and sets @p view to its item view.
    void openFolder(MainWindow &window, QAbstractItemView *&view)
    {
        Pane *pane = window.activePane();
        pane->setUrl(QUrl::fromLocalFile(m_root.path()));
        QTRY_VERIFY_WITH_TIMEOUT(!pane->view()->isLoading(), 10000);
        view = pane->view()->currentView();
        QTRY_VERIFY(indexNamed(view, QStringLiteral("folder")).isValid() && indexNamed(view, QStringLiteral("a.txt")).isValid()
                    && indexNamed(view, QStringLiteral("b.txt")).isValid());
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        QVERIFY(QDir(m_root.path()).mkpath(QStringLiteral("folder")));
        for (const QString &name : {QStringLiteral("a.txt"), QStringLiteral("b.txt")}) {
            QFile file(path(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write("x");
        }
    }

    void init()
    {
        KSharedConfig::openStateConfig()->deleteGroup(QStringLiteral("Session"));
        KSharedConfig::openStateConfig()->syncNow();
    }

    void altDoubleClickShowsPropertiesInsteadOfOpening()
    {
        MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QAbstractItemView *view = nullptr;
        openFolder(window, view);
        if (QTest::currentTestFailed()) {
            return;
        }
        FolderView *folder = window.activePane()->view();
        QSignalSpy opened(folder, &FolderView::itemActivated);

        doubleClick(view, Qt::AltModifier, iconPoint(view, QStringLiteral("folder")));
        QTRY_COMPARE(propertiesDialogs(window).size(), 1);
        QCOMPARE(propertiesDialogs(window).first()->item().name(), QStringLiteral("folder"));
        QCOMPARE(opened.size(), 0);
        QCOMPARE(window.activePane()->url(), QUrl::fromLocalFile(m_root.path()));
        closePropertiesDialogs(window);

        // Without Alt the folder opens as before.
        doubleClick(view, Qt::NoModifier, iconPoint(view, QStringLiteral("folder")));
        QTRY_COMPARE(opened.size(), 1);
        QVERIFY(propertiesDialogs(window).isEmpty());
    }

    void otherModifiersKeepOpening()
    {
        MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QAbstractItemView *view = nullptr;
        openFolder(window, view);
        if (QTest::currentTestFailed()) {
            return;
        }
        QSignalSpy opened(window.activePane()->view(), &FolderView::itemActivated);
        QSignalSpy properties(window.activePane()->view(), &FolderView::propertiesRequested);

        doubleClick(view, Qt::AltModifier | Qt::ControlModifier, iconPoint(view, QStringLiteral("folder")));
        QCOMPARE(properties.size(), 0);
        QTRY_COMPARE(opened.size(), 1);
        QVERIFY(propertiesDialogs(window).isEmpty());
    }

    void altClickSelectsAsAPlainClickDoes()
    {
        MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QAbstractItemView *view = nullptr;
        openFolder(window, view);
        if (QTest::currentTestFailed()) {
            return;
        }
        FolderView *folder = window.activePane()->view();
        QSignalSpy properties(folder, &FolderView::propertiesRequested);

        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, iconPoint(view, QStringLiteral("b.txt")));
        QCOMPARE(selectedNames(folder), QStringList({QStringLiteral("b.txt")}));
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::AltModifier, iconPoint(view, QStringLiteral("a.txt")));
        QCOMPARE(selectedNames(folder), QStringList({QStringLiteral("a.txt")}));
        // A single click opens nothing in double-click mode, so it asks for nothing either.
        QCOMPARE(properties.size(), 0);
        QVERIFY(propertiesDialogs(window).isEmpty());
    }

    void altSingleClickShowsPropertiesInSingleClickMode()
    {
        SingleClickStyle style;
        MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QAbstractItemView *view = nullptr;
        openFolder(window, view);
        if (QTest::currentTestFailed()) {
            return;
        }
        view->setStyle(&style);
        FolderView *folder = window.activePane()->view();
        QSignalSpy opened(folder, &FolderView::itemActivated);

        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::AltModifier, iconPoint(view, QStringLiteral("a.txt")));
        QTRY_COMPARE(propertiesDialogs(window).size(), 1);
        QCOMPARE(propertiesDialogs(window).first()->item().name(), QStringLiteral("a.txt"));
        QCOMPARE(opened.size(), 0);
        QCOMPARE(selectedNames(folder), QStringList({QStringLiteral("a.txt")}));
        closePropertiesDialogs(window);

        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, iconPoint(view, QStringLiteral("folder")));
        QTRY_COMPARE(opened.size(), 1);
        QVERIFY(propertiesDialogs(window).isEmpty());
        view->setStyle(nullptr);
    }

    void wholeRowOpeningFollowsSingleClickPolicy()
    {
        SingleClickStyle style;
        FolderView folder;
        folder.resize(800, 400);
        folder.setUrl(QUrl::fromLocalFile(m_root.path()));
        folder.show();
        QVERIFY(QTest::qWaitForWindowExposed(&folder));
        auto *view = folder.currentView();
        view->setStyle(&style);
        QTRY_VERIFY(indexNamed(view, QStringLiteral("folder")).isValid());
        const QModelIndex index = indexNamed(view, QStringLiteral("folder")).siblingAtColumn(KDirModel::ModifiedTime);
        const QPoint point = view->visualRect(index).center();
        QVERIFY(view->viewport()->rect().contains(point));
        QSignalSpy opened(&folder, &FolderView::itemActivated);
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, point);
        QCOMPARE(opened.size(), 0);
        folder.setOpenFromAnywhere(true);
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, point);
        QCOMPARE(opened.size(), 1);
        QCOMPARE(qvariant_cast<KFileItem>(opened.first().first()).name(), QStringLiteral("folder"));
        QSignalSpy properties(&folder, &FolderView::propertiesRequested);
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::AltModifier, point);
        QCOMPARE(properties.size(), 1);
        QCOMPARE(opened.size(), 1);
        view->setStyle(nullptr);
    }

    void wholeRowOpeningFollowsDoubleClickPolicy()
    {
        DoubleClickStyle style;
        FolderView folder;
        folder.resize(800, 400);
        folder.setUrl(QUrl::fromLocalFile(m_root.path()));
        folder.show();
        QVERIFY(QTest::qWaitForWindowExposed(&folder));
        auto *view = folder.currentView();
        view->setStyle(&style);
        QTRY_VERIFY(indexNamed(view, QStringLiteral("a.txt")).isValid());
        folder.setOpenFromAnywhere(true);
        const QModelIndex index = indexNamed(view, QStringLiteral("a.txt")).siblingAtColumn(KDirModel::ModifiedTime);
        const QPoint point = view->visualRect(index).center();
        QSignalSpy opened(&folder, &FolderView::itemActivated);
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, point);
        QCOMPARE(opened.size(), 0);
        const QModelIndex other = indexNamed(view, QStringLiteral("b.txt")).siblingAtColumn(KDirModel::ModifiedTime);
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::ControlModifier, view->visualRect(other).center());
        QCOMPARE(selectedNames(&folder), QStringList({QStringLiteral("a.txt"), QStringLiteral("b.txt")}));
        QCOMPARE(opened.size(), 0);
        doubleClick(view, Qt::NoModifier, point);
        QCOMPARE(opened.size(), 1);
        QCOMPARE(qvariant_cast<KFileItem>(opened.first().first()).name(), QStringLiteral("a.txt"));
        auto *tree = qobject_cast<QTreeView *>(view);
        QVERIFY(tree);
        for (int section = 0; section < tree->header()->count(); ++section) {
            tree->header()->setSectionResizeMode(section, QHeaderView::Interactive);
            tree->header()->resizeSection(section, 60);
        }
        const QPoint blank(tree->viewport()->width() - 10, tree->visualRect(indexNamed(view, QStringLiteral("a.txt"))).center().y());
        QVERIFY(!tree->indexAt(blank).isValid());
        doubleClick(view, Qt::NoModifier, blank);
        QCOMPARE(opened.size(), 2);
        folder.setDragFromAnywhere(true);
        doubleClick(view, Qt::NoModifier, blank);
        QCOMPARE(opened.size(), 3);
        view->setStyle(nullptr);
    }

    void wholeRowSettingAppliesAndSurvivesNavigation()
    {
        const bool previous = Settings::openFromAnywhere();
        const auto restore = qScopeGuard([previous] {
            Settings::setOpenFromAnywhere(previous);
            Settings::self()->save();
        });
        Settings::setOpenFromAnywhere(false);
        Settings::self()->save();
        SingleClickStyle style;
        MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QAbstractItemView *view = nullptr;
        openFolder(window, view);
        if (QTest::currentTestFailed()) {
            return;
        }
        view->setStyle(&style);
        FolderView *folder = window.activePane()->view();
        QObject::disconnect(folder, &FolderView::itemActivated, nullptr, nullptr);
        QSignalSpy opened(folder, &FolderView::itemActivated);
        const auto clickFileRow = [&] {
            const QModelIndex index = indexNamed(view, QStringLiteral("a.txt")).siblingAtColumn(KDirModel::ModifiedTime);
            QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->visualRect(index).center());
        };
        clickFileRow();
        QCOMPARE(opened.size(), 0);
        Settings::setOpenFromAnywhere(true);
        Settings::self()->save();
        window.applySettings();
        clickFileRow();
        QCOMPARE(opened.size(), 1);
        window.activePane()->setUrl(QUrl::fromLocalFile(path(QStringLiteral("folder"))));
        QTRY_VERIFY(!folder->isLoading());
        window.activePane()->setUrl(QUrl::fromLocalFile(m_root.path()));
        QTRY_VERIFY(indexNamed(view, QStringLiteral("a.txt")).isValid());
        clickFileRow();
        QCOMPARE(opened.size(), 2);
        view->setStyle(nullptr);
    }

    void wholeRowOpeningIncludesSpaceAfterColumns()
    {
        SingleClickStyle style;
        FolderView folder;
        folder.resize(1000, 400);
        folder.setUrl(QUrl::fromLocalFile(m_root.path()));
        folder.show();
        QVERIFY(QTest::qWaitForWindowExposed(&folder));
        auto *view = qobject_cast<QTreeView *>(folder.currentView());
        QVERIFY(view);
        view->setStyle(&style);
        QTRY_VERIFY(indexNamed(view, QStringLiteral("a.txt")).isValid());
        folder.setOpenFromAnywhere(true);
        for (int section = 0; section < view->header()->count(); ++section) {
            view->header()->setSectionResizeMode(section, QHeaderView::Interactive);
            view->header()->resizeSection(section, 80);
        }
        const QPoint point(view->viewport()->width() - 10, view->visualRect(indexNamed(view, QStringLiteral("a.txt"))).center().y());
        QVERIFY(!view->indexAt(point).isValid());
        QSignalSpy opened(&folder, &FolderView::itemActivated);
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, point);
        QCOMPARE(opened.size(), 1);
        QCOMPARE(qvariant_cast<KFileItem>(opened.first().first()).name(), QStringLiteral("a.txt"));
        folder.setDragFromAnywhere(true);
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, point);
        QCOMPARE(opened.size(), 2);
        QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, point);
        const QPoint moved = point + QPoint(1, 0);
        QMouseEvent move(QEvent::MouseMove, moved, view->viewport()->mapToGlobal(moved), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(view->viewport(), &move);
        QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, moved);
        QCOMPARE(opened.size(), 3);
        folder.setSelectionMode(true);
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, point);
        QCOMPARE(opened.size(), 3);
        QCOMPARE(folder.selectedItems().size(), 0);
        folder.setSelectionMode(false);
        view->setLayoutDirection(Qt::RightToLeft);
        const QPoint rtlPoint(10, view->visualRect(indexNamed(view, QStringLiteral("a.txt"))).center().y());
        QVERIFY(!view->indexAt(rtlPoint).isValid());
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, rtlPoint);
        QCOMPARE(opened.size(), 4);
        const QPoint below(rtlPoint.x(), view->viewport()->height() - 5);
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, below);
        QCOMPARE(opened.size(), 4);
        view->setStyle(nullptr);
    }
};

QTEST_MAIN(AltPropertiesUiTest)
#include "altpropertiesuitest.moc"
