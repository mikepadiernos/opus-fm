// SPDX-License-Identifier: GPL-3.0-or-later

#include "carddelegate.h"
#include "colorschemes.h"
#include "columnpresets.h"
#include "deepfolderfixture.h"
#include "filterbar.h"
#include "filtersummary.h"
#include "foldercolors.h"
#include "foldermetadata.h"
#include "folderview.h"
#include "labelcolor.h"
#include "mainwindow.h"
#include "mediacolumns.h"
#include "pane.h"
#include "session.h"
#include "settings.h"
#include "tabcolors.h"

#include <KActionCollection>
#include <KCategorizedSortFilterProxyModel>
#include <KCategorizedView>
#include <KDirLister>
#include <KDirModel>
#include <KFilePlacesModel>
#include <KIO/Global>
#include <KSharedConfig>

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QApplication>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QMessageBox>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QToolButton>
#include <QTreeView>

class FilterTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_root;
    QUrl m_a;
    QUrl m_b;

    static QStringList visibleNames(FolderView *view)
    {
        QStringList names;
        const QAbstractItemModel *model = view->currentView()->model();
        for (int row = 0; row < model->rowCount(); ++row) {
            names.append(model->index(row, 0).data().toString());
        }
        names.sort();
        return names;
    }

    void touch(const QString &relative)
    {
        QFile file(m_root.filePath(relative));
        QVERIFY(file.open(QIODevice::WriteOnly));
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        QVERIFY(QDir(m_root.path()).mkpath(QStringLiteral("a/Pictures")));
        QVERIFY(QDir(m_root.path()).mkpath(QStringLiteral("b")));
        touch(QStringLiteral("a/photo.jpg"));
        touch(QStringLiteral("a/notes.txt"));
        touch(QStringLiteral("b/scan.jpg"));
        touch(QStringLiteral("b/todo.txt"));
        m_a = QUrl::fromLocalFile(m_root.filePath(QStringLiteral("a")));
        m_b = QUrl::fromLocalFile(m_root.filePath(QStringLiteral("b")));
    }

    void init()
    {
        KSharedConfig::openStateConfig()->deleteGroup(QStringLiteral("Session"));
        KSharedConfig::openStateConfig()->deleteGroup(QStringLiteral("DetailsColumnLayouts"));
        KSharedConfig::openStateConfig()->syncNow();
        QFile::remove(m_root.filePath(QStringLiteral("a/.mfm.json")));
        QFile::remove(m_root.filePath(QStringLiteral("b/.mfm.json")));
    }

    void viewFilterHidesFilesButKeepsFolders()
    {
        FolderView view;
        view.setUrl(m_a);
        QTRY_COMPARE(view.itemCount(), 3);
        view.setNameFilter(NameFilter(QStringLiteral("*.jpg")));
        QCOMPARE(visibleNames(&view), QStringList({QStringLiteral("Pictures"), QStringLiteral("photo.jpg")}));
        view.setNameFilter(NameFilter());
        QCOMPARE(view.itemCount(), 3);
    }

    void selectedItemsFollowChangesToTheItems()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        for (const QString &name : {QStringLiteral("a.txt"), QStringLiteral("b.txt"), QStringLiteral("c.log")}) {
            QFile file(root.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        FolderView view;
        view.setPreviewsEnabled(false);
        view.setUrl(QUrl::fromLocalFile(root.path()));
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QTRY_COMPARE(view.itemCount(), 3);
        view.selectAll();
        QCOMPARE(view.selectedItems().size(), 3);

        // Hiding a selected item drops it from the remembered selection.
        view.setNameFilter(NameFilter(QStringLiteral("*.txt")));
        QTRY_COMPARE(view.selectedItems().size(), 2);

        // A refreshed item replaces the remembered one.
        const QUrl a = QUrl::fromLocalFile(root.filePath(QStringLiteral("a.txt")));
        view.selectUrls({a});
        QCOMPARE(view.selectedItems().size(), 1);
        QCOMPARE(view.selectedItems().first().size(), KIO::filesize_t(0));
        QFile file(a.toLocalFile());
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("hello");
        file.close();
        QTRY_COMPARE_WITH_TIMEOUT(view.selectedItems().first().size(), KIO::filesize_t(5), 10000);

        view.selectUrls({});
        QVERIFY(view.selectedItems().isEmpty());
    }

    void compactViewLaysOutLargeFoldersInBatches()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const int count = 3000;
        for (int i = 0; i < count; ++i) {
            QFile file(root.filePath(QStringLiteral("file%1.txt").arg(i, 4, 10, QLatin1Char('0'))));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        FolderView view;
        view.setPreviewsEnabled(false);
        view.resize(800, 600);
        view.setUrl(QUrl::fromLocalFile(root.path()));
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QTRY_COMPARE_WITH_TIMEOUT(view.itemCount(), count, 30000);
        view.setViewMode(FolderView::ViewMode::Compact);
        auto *list = qobject_cast<QListView *>(view.currentView());
        QVERIFY(list);
        QCOMPARE(list->layoutMode(), QListView::Batched);
        // Every item is laid out and reachable once the batches finish.
        const QModelIndex last = list->model()->index(count - 1, 0);
        QTRY_VERIFY(list->visualRect(last).isValid());
        list->setFocus();
        list->setCurrentIndex(list->model()->index(0, 0));
        QTest::keyClick(list, Qt::Key_End);
        QCOMPARE(list->currentIndex(), last);
        QCOMPARE(view.selectedItems().size(), 1);
        QCOMPARE(view.selectedItems().first().name(), QStringLiteral("file2999.txt"));
    }

    void detailsCanExpandFoldersInline()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("parent/nested")));
        QFile child(root.filePath(QStringLiteral("parent/nested/file.txt")));
        QVERIFY(child.open(QIODevice::WriteOnly));
        child.close();
        FolderView view;
        view.setPreviewsEnabled(false);
        const QUrl folder = QUrl::fromLocalFile(root.path());
        const QUrl fileUrl = QUrl::fromLocalFile(child.fileName());
        view.setUrl(folder);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QTRY_COMPARE(view.itemCount(), 1);
        auto *tree = qobject_cast<QTreeView *>(view.currentView());
        QVERIFY(tree);
        QVERIFY(tree->rootIsDecorated());
        const QModelIndex parent = tree->model()->index(0, 0);
        const QRect row = tree->visualRect(parent);
        const QPoint branch(row.left() - tree->indentation() / 2, row.center().y());
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, branch);
        QVERIFY(tree->isExpanded(parent));
        QTRY_COMPARE(tree->model()->rowCount(parent), 1);
        const QModelIndex nested = tree->model()->index(0, 0, parent);
        tree->expand(nested);
        QTRY_COMPARE(tree->model()->rowCount(nested), 1);
        QCOMPARE(view.url(), folder);
        view.selectUrls({fileUrl});
        QCOMPARE(view.selectedItems().size(), 1);
        QCOMPARE(view.selectedItems().first().url(), fileUrl);
        QCOMPARE(view.itemsInViewOrder().size(), 3);
        view.setViewMode(FolderView::ViewMode::Icons);
        QVERIFY(view.selectedItems().isEmpty());
        QVERIFY(!view.currentView()->currentIndex().parent().isValid());
        view.setViewMode(FolderView::ViewMode::Details);
        view.selectUrls({fileUrl});
        QCOMPARE(view.selectedItems().size(), 1);
        const QModelIndex childIndex = tree->model()->index(0, 0, nested);
        tree->selectionModel()->setCurrentIndex(childIndex, QItemSelectionModel::NoUpdate);
        tree->collapse(parent);
        QVERIFY(view.selectedItems().isEmpty());
        QCOMPARE(tree->currentIndex(), parent);
        QCOMPARE(view.itemsInViewOrder().size(), 1);
        view.setFlat(true);
        QVERIFY(!tree->itemsExpandable());
        view.setFlat(false);
        QVERIFY(tree->itemsExpandable());
    }

    void inheritedFormatAndPaneLock()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("child/grandchild")));
        const QString child = root.filePath(QStringLiteral("child"));
        const QString grandchild = root.filePath(QStringLiteral("child/grandchild"));
        FolderMetadata::Format format{QStringLiteral("compact"), {QStringLiteral("size")}, QStringLiteral("size"), false, QStringLiteral("type"), true, false};
        QVERIFY(FolderMetadata::setFormat(root.path(), format));
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(child));
        QCOMPARE(view.viewMode(), FolderView::ViewMode::Compact);
        QCOMPARE(view.groupBy(), QStringLiteral("type"));
        QVERIFY(view.formatRuleDescription().contains(root.path()));
        view.setFormatLocked(true);
        view.setViewMode(FolderView::ViewMode::Icons);
        view.setUrl(QUrl::fromLocalFile(grandchild));
        QCOMPARE(view.viewMode(), FolderView::ViewMode::Icons);
        QCOMPARE(view.groupBy(), QStringLiteral("type"));
        QVERIFY(!QFile::exists(QDir(grandchild).filePath(QStringLiteral(".mfm.json"))));
        view.setFormatLocked(false);
        QCOMPARE(view.viewMode(), FolderView::ViewMode::Compact);
        view.setFormatIncludesDescendants(true);
        QVERIFY(view.formatIncludesDescendants());
        FolderMetadata::Format saved;
        QVERIFY(FolderMetadata::format(FolderMetadata::read(grandchild), &saved));
        QVERIFY(saved.includeDescendants);
    }

    void inheritedAndLockedFormatsRestoreColumnOrder()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("child")));
        FolderMetadata::Format format{QStringLiteral("list"),
                                      {QStringLiteral("owner"), QStringLiteral("size"), QStringLiteral("type")},
                                      QStringLiteral("name"),
                                      true,
                                      QStringLiteral("none"),
                                      true};
        QVERIFY(FolderMetadata::setFormat(root.path(), format));
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(root.filePath(QStringLiteral("child"))));
        auto *tree = qobject_cast<QTreeView *>(view.currentView());
        QVERIFY(tree);
        const auto verifyOrder = [tree] {
            QCOMPARE(tree->header()->visualIndex(KDirModel::Name), 0);
            QCOMPARE(tree->header()->visualIndex(KDirModel::Owner), 1);
            QCOMPARE(tree->header()->visualIndex(KDirModel::Size), 2);
            QCOMPARE(tree->header()->visualIndex(KDirModel::Type), 3);
        };
        verifyOrder();
        view.setFormatLocked(true);
        view.setUrl(QUrl::fromLocalFile(root.path()));
        verifyOrder();
        view.setFormatLocked(false);
        verifyOrder();
        QTemporaryDir other;
        QVERIFY(other.isValid());
        view.setFormatLocked(true);
        view.setUrl(QUrl::fromLocalFile(other.path()));
        verifyOrder();
        view.setFormatLocked(false);
        for (int column = 0; column < tree->header()->count(); ++column) {
            QCOMPARE(tree->header()->visualIndex(column), column);
        }
    }

    void removingLocalFormatRestoresTheInheritedFormat()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("child")));
        const QString child = root.filePath(QStringLiteral("child"));
        FolderMetadata::Format parent{QStringLiteral("grid"), {}, QStringLiteral("name"), true, QStringLiteral("none"), true};
        FolderMetadata::Format local{QStringLiteral("list"), {}, QStringLiteral("name"), true, QStringLiteral("none")};
        QVERIFY(FolderMetadata::setFormat(root.path(), parent));
        QVERIFY(FolderMetadata::setFormat(child, local));
        QVERIFY(FolderMetadata::setNote(child, QStringLiteral("file"), QStringLiteral("keep")));
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(child));
        QVERIFY(view.hasLocalFolderFormat());
        QCOMPARE(view.viewMode(), FolderView::ViewMode::Details);
        view.setFormatLocked(true);
        view.clearLocalFolderFormat();
        QVERIFY(view.hasLocalFolderFormat());
        view.setFormatLocked(false);
        view.clearLocalFolderFormat();
        QVERIFY(!view.hasLocalFolderFormat());
        QCOMPARE(view.viewMode(), FolderView::ViewMode::Icons);
        QCOMPARE(view.formatRuleSource(), root.path());
        QCOMPARE(FolderMetadata::read(child).value(QStringLiteral("notes")).toObject().value(QStringLiteral("file")).toString(), QStringLiteral("keep"));
    }

    void folderSizesAppearOnDemandAndFromInheritedRule()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("child/small")));
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("child/large")));
        QFile small(root.filePath(QStringLiteral("child/small/file")));
        QVERIFY(small.open(QIODevice::WriteOnly));
        QCOMPARE(small.write(QByteArray(12, 'a')), 12);
        small.close();
        QFile large(root.filePath(QStringLiteral("child/large/file")));
        QVERIFY(large.open(QIODevice::WriteOnly));
        QCOMPARE(large.write(QByteArray(80, 'b')), 80);
        large.close();
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(root.filePath(QStringLiteral("child"))));
        view.setShowHiddenFiles(false);
        QTRY_COMPARE(view.itemCount(), 2);
        view.setGroupBy(QStringLiteral("none"));
        view.setSorting(KDirModel::Size, Qt::AscendingOrder);
        QCOMPARE(view.sortColumn(), int(KDirModel::Size));
        QCOMPARE(view.sortOrder(), Qt::AscendingOrder);
        view.calculateFolderSizes();
        QAbstractItemModel *model = view.currentView()->model();
        QTRY_COMPARE(model->index(0, KDirModel::Size).data().toString(), KIO::convertSize(12));
        QTRY_COMPARE(model->index(1, KDirModel::Size).data().toString(), KIO::convertSize(80));
        QCOMPARE(model->index(0, 0).data().toString(), QStringLiteral("small"));
        QCOMPARE(model->index(1, 0).data().toString(), QStringLiteral("large"));
        auto *tree = qobject_cast<QTreeView *>(view.currentView());
        QVERIFY(tree);
        tree->expand(model->index(0, 0));
        QTRY_COMPARE(model->rowCount(model->index(0, 0)), 1);
        QVERIFY(small.open(QIODevice::Append));
        QCOMPARE(small.write(QByteArray(20, 'a')), 20);
        small.close();
        QTRY_COMPARE(model->index(0, KDirModel::Size).data().toString(), KIO::convertSize(32));

        view.setUrl(QUrl::fromLocalFile(root.path()));
        QVERIFY(QFile::remove(root.filePath(QStringLiteral("child/.mfm.json"))));
        view.setGroupBy(QStringLiteral("none"));
        view.setSorting(KDirModel::Size, Qt::AscendingOrder);
        view.setAutomaticFolderSizes(true);
        view.setFormatIncludesDescendants(true);
        view.setUrl(QUrl::fromLocalFile(root.filePath(QStringLiteral("child"))));
        view.setShowHiddenFiles(false);
        QTRY_COMPARE(view.itemCount(), 2);
        model = view.currentView()->model();
        QTRY_COMPARE(model->index(0, KDirModel::Size).data().toString(), KIO::convertSize(32));
        QTRY_COMPARE(model->index(1, KDirModel::Size).data().toString(), KIO::convertSize(80));
    }

    void periodicallyRefreshesCalculatedFolderSizes()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("selected/nested")));
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("other/nested")));
        // The calculated total must differ from the directory's own metadata size.
        const qint64 initialSize = QFileInfo(root.filePath(QStringLiteral("selected"))).size() == 12 ? 13 : 12;
        QFile file(root.filePath(QStringLiteral("selected/nested/file")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(QByteArray(initialSize, 'a')), initialSize);
        file.close();
        const int originalInterval = Settings::folderSizeRefreshInterval();
        const auto restoreInterval = qScopeGuard([originalInterval] {
            Settings::setFolderSizeRefreshInterval(originalInterval);
        });
        Settings::setFolderSizeRefreshInterval(0);
        FolderView view;
        view.show();
        view.setUrl(QUrl::fromLocalFile(root.path()));
        QTRY_COMPARE(view.itemCount(), 2);
        view.selectUrls({QUrl::fromLocalFile(root.filePath(QStringLiteral("selected")))});
        QCOMPARE(view.selectedItems().size(), 1);
        view.calculateFolderSizes();
        QAbstractItemModel *model = view.currentView()->model();
        QModelIndex selected = model->index(1, KDirModel::Size);
        QCOMPARE(model->index(1, 0).data().toString(), QStringLiteral("selected"));
        QTRY_COMPARE(selected.data().toString(), KIO::convertSize(initialSize));
        const QString otherSize = model->index(0, KDirModel::Size).data().toString();

        QVERIFY(file.open(QIODevice::Append));
        QCOMPARE(file.write(QByteArray(20, 'b')), 20);
        file.close();
        QTest::qWait(1200);
        QCOMPARE(selected.data().toString(), KIO::convertSize(initialSize));
        Settings::setFolderSizeRefreshInterval(1);
        view.reloadListingSettings();
        QTRY_COMPARE(selected.data().toString(), KIO::convertSize(initialSize + 20));
        QCOMPARE(model->index(0, KDirModel::Size).data().toString(), otherSize);

        Settings::setFolderSizeRefreshInterval(0);
        view.reloadListingSettings();
        QVERIFY(file.open(QIODevice::Append));
        QCOMPARE(file.write(QByteArray(10, 'c')), 10);
        file.close();
        QTest::qWait(1200);
        QCOMPARE(selected.data().toString(), KIO::convertSize(initialSize + 20));
    }

    void incompleteFolderSizeIsMarkedAndExplained()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("complete")));
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("partial")));
        QFile complete(root.filePath(QStringLiteral("complete/file")));
        QVERIFY(complete.open(QIODevice::WriteOnly));
        QCOMPARE(complete.write(QByteArray(12, 'a')), 12);
        complete.close();
        QFile visible(root.filePath(QStringLiteral("partial/visible")));
        QVERIFY(visible.open(QIODevice::WriteOnly));
        QCOMPARE(visible.write(QByteArray(40, 'b')), 40);
        visible.close();
        // Listing it fails even for root, as an unreadable folder does for other users.
        const TooDeepFolder deep(root.filePath(QStringLiteral("partial")));
        QVERIFY(!deep.path().isEmpty());

        FolderView view;
        view.setUrl(QUrl::fromLocalFile(root.path()));
        view.setShowHiddenFiles(false);
        QTRY_COMPARE(view.itemCount(), 2);
        view.setGroupBy(QStringLiteral("none"));
        view.setSorting(KDirModel::Name, Qt::AscendingOrder);
        view.calculateFolderSizes();
        QAbstractItemModel *model = view.currentView()->model();
        QCOMPARE(model->index(0, 0).data().toString(), QStringLiteral("complete"));
        QCOMPARE(model->index(1, 0).data().toString(), QStringLiteral("partial"));
        QTRY_COMPARE(model->index(0, KDirModel::Size).data().toString(), KIO::convertSize(12));
        QTRY_COMPARE(model->index(1, KDirModel::Size).data().toString(), QStringLiteral("≥ %1").arg(KIO::convertSize(40)));
        QVERIFY(!model->index(0, KDirModel::Size).data(Qt::ToolTipRole).toString().contains(QStringLiteral("At least")));
        const QString toolTip = model->index(1, KDirModel::Size).data(Qt::ToolTipRole).toString();
        QVERIFY2(toolTip.startsWith(QStringLiteral("At least this size: 1 folder could not be read")), qPrintable(toolTip));
        QVERIFY2(toolTip.contains(QStringLiteral("• dddd")), qPrintable(toolTip));
    }

    void incompleteSizesSortAfterEqualCompleteOnes()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        // The incomplete folder sorts first by name, so only the size order can put it last.
        for (const QString &name : {QStringLiteral("a-partial"), QStringLiteral("b-complete")}) {
            QVERIFY(QDir(root.path()).mkpath(name));
            QFile file(root.filePath(name + QStringLiteral("/file")));
            QVERIFY(file.open(QIODevice::WriteOnly));
            QCOMPARE(file.write(QByteArray(40, 'a')), 40);
        }
        const TooDeepFolder deep(root.filePath(QStringLiteral("a-partial")));
        QVERIFY(!deep.path().isEmpty());
        // KDE breaks size ties by a folder's item count, so both have two.
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("b-complete/empty")));

        FolderView view;
        view.setUrl(QUrl::fromLocalFile(root.path()));
        view.setShowHiddenFiles(false);
        QTRY_COMPARE(view.itemCount(), 2);
        view.setGroupBy(QStringLiteral("none"));
        view.calculateFolderSizes();
        QAbstractItemModel *model = view.currentView()->model();
        const auto names = [model] {
            return QStringList{model->index(0, 0).data().toString(), model->index(1, 0).data().toString()};
        };
        view.setSorting(KDirModel::Name, Qt::AscendingOrder);
        QTRY_COMPARE(model->index(0, KDirModel::Size).data().toString(), QStringLiteral("≥ %1").arg(KIO::convertSize(40)));
        QTRY_COMPARE(model->index(1, KDirModel::Size).data().toString(), KIO::convertSize(40));

        // A lower bound is at least the complete size, so it counts as the larger.
        view.setSorting(KDirModel::Size, Qt::AscendingOrder);
        QCOMPARE(names(), QStringList({QStringLiteral("b-complete"), QStringLiteral("a-partial")}));
        view.setSorting(KDirModel::Size, Qt::DescendingOrder);
        QCOMPARE(names(), QStringList({QStringLiteral("a-partial"), QStringLiteral("b-complete")}));
    }

    void viewFilterStaysSetInAnotherFolder()
    {
        FolderView view;
        view.setUrl(m_a);
        QTRY_COMPARE(view.itemCount(), 3);
        view.setNameFilter(NameFilter(QStringLiteral("*.txt")));
        view.setUrl(m_b);
        QTRY_COMPARE(visibleNames(&view), QStringList({QStringLiteral("todo.txt")}));
        QCOMPARE(view.nameFilter(), NameFilter(QStringLiteral("*.txt")));
    }

    void activateFirstItemOpensFirstVisible()
    {
        FolderView view;
        view.setUrl(m_a);
        QTRY_COMPARE(view.itemCount(), 3);
        view.setNameFilter(NameFilter(QStringLiteral("notes")));
        QSignalSpy activated(&view, &FolderView::itemActivated);
        view.activateFirstItem();
        QCOMPARE(activated.size(), 1);
        QCOMPARE(activated.first().first().value<KFileItem>().name(), QStringLiteral("notes.txt"));
    }

    void ignoredNamesAreNeverListed()
    {
        touch(QStringLiteral("b/.directory"));
        touch(QStringLiteral("b/Desktop.ini"));
        FolderView view;
        view.setShowHiddenFiles(true);
        view.setUrl(m_b);
        QTRY_COMPARE(visibleNames(&view), QStringList({QStringLiteral("scan.jpg"), QStringLiteral("todo.txt")}));
    }

    void ctrlFOpensTheFilterBar()
    {
        MainWindow window;
        window.openUrls({m_a});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        auto *bar = window.activePane()->findChild<FilterBar *>();
        QVERIFY(bar);
        QVERIFY(!bar->isVisible());
        window.actionCollection()->action(QStringLiteral("show_filter_bar"))->trigger();
        QVERIFY(bar->isVisible());
        QVERIFY(bar->findChild<QLineEdit *>()->hasFocus());
    }

    void typingInTheViewFilters()
    {
        MainWindow window;
        window.openUrls({m_a});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = window.activePane()->view();
        QTRY_COMPARE(view->itemCount(), 3);
        view->currentView()->setFocus();
        QTest::keyClicks(view->currentView(), QStringLiteral("not"));

        auto *bar = window.activePane()->findChild<FilterBar *>();
        QVERIFY(bar->isVisible());
        QCOMPARE(bar->filter().text(), QStringLiteral("not"));
        QCOMPARE(visibleNames(view), QStringList({QStringLiteral("Pictures"), QStringLiteral("notes.txt")}));
        for (int row = 0; row < view->currentView()->model()->rowCount(); ++row) {
            const QModelIndex index = view->currentView()->model()->index(row, 0);
            if (index.data().toString() == QLatin1String("notes.txt")) {
                QVERIFY(index.data(Qt::FontRole).value<QFont>().bold());
            }
        }
    }

    void escapeClearsAndClosesTheBar()
    {
        MainWindow window;
        window.openUrls({m_a});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = window.activePane()->view();
        QTRY_COMPARE(view->itemCount(), 3);
        window.activePane()->showFilterBar();
        auto *bar = window.activePane()->findChild<FilterBar *>();
        QTest::keyClicks(bar->findChild<QLineEdit *>(), QStringLiteral("*.jpg"));
        QCOMPARE(view->itemCount(), 2);

        QTest::keyClick(bar->findChild<QLineEdit *>(), Qt::Key_Escape);
        QVERIFY(!bar->isVisible());
        QVERIFY(view->nameFilter().isEmpty());
        QCOMPARE(view->itemCount(), 3);
        QVERIFY(view->currentView()->hasFocus());
    }

    void escapeCanKeepTheFilter()
    {
        FilterBar bar;
        QVERIFY(!bar.escapeKeepsFilter());
        bar.setEscapeKeepsFilter(true);
        QVERIFY(bar.escapeKeepsFilter());
        bar.show();
        QVERIFY(QTest::qWaitForWindowExposed(&bar));
        QSignalSpy closed(&bar, &FilterBar::closed);
        QSignalSpy left(&bar, &FilterBar::leaveRequested);
        auto *text = bar.findChild<QLineEdit *>();
        QTest::keyClicks(text, QStringLiteral("*.jpg"));

        // With text, Escape keeps the filter and only asks to leave the bar.
        QTest::keyClick(text, Qt::Key_Escape);
        QCOMPARE(left.count(), 1);
        QCOMPARE(closed.count(), 0);
        QCOMPARE(bar.filter().text(), QStringLiteral("*.jpg"));
        QVERIFY(bar.isVisible());

        // Without text, it closes the bar as usual.
        text->clear();
        QTest::keyClick(text, Qt::Key_Escape);
        QCOMPARE(left.count(), 1);
        QCOMPARE(closed.count(), 1);
        QVERIFY(!bar.isVisible());
    }

    void enterOpensTheFirstMatch()
    {
        MainWindow window;
        window.openUrls({m_a});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTRY_COMPARE(window.activePane()->view()->itemCount(), 3);
        window.activePane()->showFilterBar();
        auto *edit = window.activePane()->findChild<FilterBar *>()->findChild<QLineEdit *>();
        QTest::keyClicks(edit, QStringLiteral("Pic"));
        QTest::keyClick(edit, Qt::Key_Return);
        QTRY_COMPARE(window.activePane()->url(), QUrl::fromLocalFile(m_root.filePath(QStringLiteral("a/Pictures"))));
    }

    void scopeButtonFiltersFoldersToo()
    {
        FilterBar bar;
        bar.open(QStringLiteral("x"));
        QCOMPARE(bar.filter().scope(), NameFilter::Scope::Files);
        auto *scope = bar.findChild<QToolButton *>(QStringLiteral("filterScope"));
        QVERIFY(scope && scope->menu());
        scope->menu()->actions().at(2)->trigger();
        QCOMPARE(bar.filter().scope(), NameFilter::Scope::FilesAndFolders);
    }

    void filterBarShowsItsScopeAndCounts()
    {
        MainWindow window;
        window.openUrls({m_a});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        Pane *pane = window.activePane();
        QTRY_COMPARE(pane->view()->itemCount(), 3);
        auto *bar = pane->findChild<FilterBar *>();
        auto *text = bar->findChild<QLineEdit *>(QStringLiteral("filterText"));
        auto *counts = bar->findChild<QLabel *>(QStringLiteral("filterCounts"));
        auto *scope = bar->findChild<QToolButton *>(QStringLiteral("filterScope"));
        auto *close = bar->findChild<QToolButton *>(QStringLiteral("filterClose"));
        auto *items = window.findChild<QLabel *>(QStringLiteral("itemsLabel"));
        QVERIFY(text && counts && scope && close && items);
        QCOMPARE(text->placeholderText(), QStringLiteral("Filter this folder by name…"));
        QVERIFY(text->toolTip().contains(QStringLiteral("Search")));
        QCOMPARE(close->accessibleName(), QStringLiteral("Clear name filter"));

        // The scope shows on the button, without opening its menu.
        QCOMPARE(scope->text(), QStringLiteral("Files"));
        QCOMPARE(scope->toolButtonStyle(), Qt::ToolButtonTextBesideIcon);
        QCOMPARE(scope->accessibleName(), QStringLiteral("Filter applies to Files"));

        window.actionCollection()->action(QStringLiteral("show_filter_bar"))->trigger();
        QVERIFY(counts->isHidden());
        QTest::keyClicks(text, QStringLiteral("*.jpg"));
        QTRY_COMPARE(counts->text(), QStringLiteral("2 of 3"));
        QVERIFY(counts->isVisible());
        QVERIFY(counts->toolTip().contains(QStringLiteral("2 of 3 items in this folder match “*.jpg”.")));
        QVERIFY(counts->toolTip().contains(QStringLiteral("folders stay shown")));
        QCOMPARE(text->accessibleDescription(), counts->toolTip());
        QTRY_COMPARE(items->text(), QStringLiteral("2 of 3 items shown"));

        scope->menu()->actions().at(2)->trigger();
        QCOMPARE(scope->text(), QStringLiteral("Files and Folders"));
        QTRY_COMPARE(counts->text(), QStringLiteral("1 of 3"));
        QTRY_COMPARE(items->text(), QStringLiteral("1 of 3 items shown"));

        // A selection still shows its own count.
        pane->view()->selectAll();
        QTRY_VERIFY(items->text().startsWith(QStringLiteral("1 of 1 selected")));
        pane->view()->currentView()->clearSelection();
        QTRY_COMPARE(items->text(), QStringLiteral("1 of 3 items shown"));

        close->click();
        QTRY_VERIFY(counts->isHidden());
        QTRY_COMPARE(items->text(), QStringLiteral("3 items"));
    }

    void filterCountsNameWhatOtherFiltersHide()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        for (const QString &name : {QStringLiteral("a.jpg"), QStringLiteral("b.txt"), QStringLiteral("Desktop.ini")}) {
            QFile file(root.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(root.path())});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        Pane *pane = window.activePane();
        QTRY_COMPARE(pane->view()->itemCount(), 2);
        pane->findChild<FilterBar *>()->setFilter(NameFilter(QStringLiteral("*.jpg")));
        QTRY_COMPARE(pane->filterSummary().shown, 1);
        const FilterSummary::Input summary = pane->filterSummary();
        QCOMPARE(summary.unfiltered, 2);
        QCOMPARE(summary.listed, 3);
        QVERIFY(FilterSummary::description(summary).contains(QStringLiteral("hide 1 more item")));
    }

    void restoredFilterShowsTheFilterBar()
    {
        KFilePlacesModel places;
        TabColors colors(KSharedConfig::openConfig()->group(QStringLiteral("FilterTestTabColors")));
        PaneSession state;
        state.tabs = {m_a};
        state.filterText = QStringLiteral("*.jpg");
        Pane pane(&places, &colors);
        pane.restoreState(state);
        auto *bar = pane.findChild<FilterBar *>();
        QVERIFY(!bar->isHidden());
        QCOMPARE(bar->filter().text(), QStringLiteral("*.jpg"));
        QTRY_COMPARE(bar->findChild<QLabel *>(QStringLiteral("filterCounts"))->text(), QStringLiteral("2 of 3"));

        state.filterText.clear();
        Pane empty(&places, &colors);
        empty.restoreState(state);
        QVERIFY(empty.findChild<FilterBar *>()->isHidden());
    }

    void filterPreferencesApplyToPanes()
    {
        const auto restore = qScopeGuard([] {
            Settings::setDefaultFilterScope(Settings::EnumDefaultFilterScope::Files);
            Settings::setFilterTypeAhead(true);
            Settings::setRetainFilterOnNavigation(true);
            Settings::setHighlightFilterMatches(true);
        });
        Settings::setDefaultFilterScope(Settings::EnumDefaultFilterScope::FilesAndFolders);
        Settings::setFilterTypeAhead(false);
        Settings::setRetainFilterOnNavigation(false);
        Settings::setHighlightFilterMatches(false);
        MainWindow window;
        window.openUrls({m_a});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        Pane *pane = window.activePane();
        FolderView *view = pane->view();
        QTRY_COMPARE(view->itemCount(), 3);
        auto *bar = pane->findChild<FilterBar *>();
        QCOMPARE(bar->filter().scope(), NameFilter::Scope::FilesAndFolders);
        view->currentView()->setFocus();
        QTest::keyClicks(view->currentView(), QStringLiteral("not"));
        QVERIFY(!bar->isVisible());
        QVERIFY(view->nameFilter().isEmpty());
        bar->setFilter(NameFilter(QStringLiteral("not"), NameFilter::Scope::FilesAndFolders));
        QTRY_COMPARE(view->itemCount(), 1);
        QModelIndex index = view->currentView()->model()->index(0, 0);
        QVERIFY(!index.data(Qt::BackgroundRole).isValid());
        Settings::setHighlightFilterMatches(true);
        view->reloadListingSettings();
        QVERIFY(index.data(Qt::BackgroundRole).isValid());
        Settings::setDefaultFilterScope(Settings::EnumDefaultFilterScope::Folders);
        window.applySettings();
        QCOMPARE(bar->filter().scope(), NameFilter::Scope::Folders);
        QCOMPARE(bar->filter().text(), QStringLiteral("not"));
        pane->setUrl(m_b);
        QTRY_COMPARE(pane->url(), m_b);
        QVERIFY(bar->filter().isEmpty());
        QCOMPARE(bar->filter().scope(), NameFilter::Scope::Folders);
    }

    void restoredEmptyFilterKeepsItsSavedScope()
    {
        const auto restore = qScopeGuard([] {
            Settings::setDefaultFilterScope(Settings::EnumDefaultFilterScope::Files);
        });
        Settings::setDefaultFilterScope(Settings::EnumDefaultFilterScope::Folders);
        KFilePlacesModel places;
        TabColors colors(KSharedConfig::openConfig()->group(QStringLiteral("FilterTestTabColors")));
        PaneSession state;
        state.tabs = {m_a};
        Pane fresh(&places, &colors);
        fresh.restoreState(state);
        QCOMPARE(fresh.findChild<FilterBar *>()->filter().scope(), NameFilter::Scope::Folders);
        state.filterScope = static_cast<int>(NameFilter::Scope::FilesAndFolders);
        Pane restored(&places, &colors);
        restored.restoreState(state);
        QCOMPARE(restored.findChild<FilterBar *>()->filter().scope(), NameFilter::Scope::FilesAndFolders);
        QVERIFY2(restored.findChild<FilterBar *>()->isHidden(), "an empty restored filter leaves the bar closed");
    }

    void restoredFilterShowsTheBar()
    {
        // A files-only filter matching no file lists only the folders, so the
        // bar must be shown to say why (#863).
        KFilePlacesModel places;
        TabColors colors(KSharedConfig::openConfig()->group(QStringLiteral("FilterTestTabColors")));
        PaneSession state;
        state.tabs = {m_a};
        state.filterText = QStringLiteral("zzz");
        state.filterScope = static_cast<int>(NameFilter::Scope::Files);
        Pane restored(&places, &colors);
        restored.restoreState(state);
        auto *bar = restored.findChild<FilterBar *>();
        QTRY_COMPARE(visibleNames(restored.view()), QStringList({QStringLiteral("Pictures")}));
        QVERIFY(!bar->isHidden());
        QCOMPARE(bar->findChild<QLineEdit *>()->text(), QStringLiteral("zzz"));

        // A workspace or Activity replacing the state shows it too.
        Pane replaced(&places, &colors);
        replaced.setUrl(m_a);
        QVERIFY(replaced.findChild<FilterBar *>()->isHidden());
        PaneSession current = replaced.saveState();
        current.filterText = QStringLiteral("zzz");
        current.filterScope = static_cast<int>(NameFilter::Scope::Files);
        replaced.replaceState(current);
        QVERIFY(!replaced.findChild<FilterBar *>()->isHidden());
        QTRY_COMPARE(visibleNames(replaced.view()), QStringList({QStringLiteral("Pictures")}));

        // Clearing it keeps every item listed.
        replaced.clearFilter();
        QVERIFY(replaced.findChild<FilterBar *>()->isHidden());
        QTRY_COMPARE(replaced.view()->itemCount(), 3);
    }

    void metadataFiltersMatchLabelsAndRatings()
    {
        QVERIFY(FolderMetadata::setLabel(m_root.filePath(QStringLiteral("a")), QStringLiteral("photo.jpg"), QStringLiteral("blue")));
        QVERIFY(FolderMetadata::setRating(m_root.filePath(QStringLiteral("a")), QStringLiteral("photo.jpg"), 5));
        FolderView view;
        view.setUrl(m_a);
        QTRY_COMPARE(view.itemCount(), 3);

        view.setNameFilter(NameFilter(QStringLiteral("#blu")));
        QCOMPARE(visibleNames(&view), QStringList({QStringLiteral("Pictures"), QStringLiteral("photo.jpg")}));

        view.setNameFilter(NameFilter(QStringLiteral("*4")));
        QCOMPARE(visibleNames(&view), QStringList({QStringLiteral("Pictures"), QStringLiteral("photo.jpg")}));
    }

    void metadataPresentationDoesNotChangeStoredValues()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        for (const QString &name : {QStringLiteral("a.txt"), QStringLiteral("b.txt")}) {
            QFile file(root.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        QVERIFY(FolderMetadata::setLabel(root.path(), QStringLiteral("b.txt"), QStringLiteral("blue")));
        QVERIFY(FolderMetadata::setColor(root.path(), QStringLiteral("b.txt"), QStringLiteral("#123456")));
        QVERIFY(FolderMetadata::setRating(root.path(), QStringLiteral("b.txt"), 5));
        QVERIFY(FolderMetadata::togglePin(root.path(), QStringLiteral("b.txt")));
        const QJsonObject original = FolderMetadata::read(root.path());
        const auto restore = qScopeGuard([] {
            Settings::setShowFileLabels(true);
            Settings::setShowFileColors(true);
            Settings::setShowFileRatings(true);
            Settings::setShowFilePins(true);
            Settings::setPinnedItemsFirst(true);
        });
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(root.path()));
        view.setRatingColumn(true);
        QTRY_COMPARE(view.itemCount(), 2);
        QAbstractItemModel *model = view.currentView()->model();
        QTRY_COMPARE(model->index(0, 0).data().toString(), QStringLiteral("b.txt"));
        QCOMPARE(model->index(0, 0).data(Qt::ForegroundRole).value<QColor>(), QColor(QStringLiteral("#123456")));
        QCOMPARE(model->index(0, KDirModel::Group).data().toInt(), 5);
        QVERIFY(model->index(0, 0).data(Qt::ToolTipRole).toString().contains(QStringLiteral("Pinned")));
        Settings::setShowFileColors(false);
        view.reloadListingSettings();
        QCOMPARE(model->index(0, 0).data(Qt::ForegroundRole).value<QColor>(),
                 ColorSchemes::readable(LabelColors::rgb(LabelColor::Blue), QApplication::palette().color(QPalette::Base), 4.5));
        Settings::setShowFileLabels(false);
        Settings::setShowFileRatings(false);
        Settings::setShowFilePins(false);
        view.reloadListingSettings();
        QCOMPARE(model->index(0, 0).data().toString(), QStringLiteral("b.txt"));
        QVERIFY(!model->index(0, 0).data(Qt::ToolTipRole).toString().contains(QStringLiteral("Pinned")));
        Settings::setPinnedItemsFirst(false);
        view.reloadListingSettings();
        QTRY_COMPARE(model->index(0, 0).data().toString(), QStringLiteral("a.txt"));
        const QModelIndex pinned = model->index(1, 0);
        QVERIFY(pinned.data(Qt::ForegroundRole).value<QColor>() != LabelColors::rgb(LabelColor::Blue));
        QVERIFY(!model->index(1, KDirModel::Group).data().isValid());
        QVERIFY(!pinned.data(Qt::ToolTipRole).toString().contains(QStringLiteral("Pinned")));
        view.setNameFilter(NameFilter(QStringLiteral("#blue")));
        QCOMPARE(view.itemCount(), 1);
        QCOMPARE(FolderMetadata::read(root.path()), original);
    }

    void pinnedItemsStayInsideTheirGroup()
    {
        // A pin sorted above every group split the group's rows, and the
        // categorized icons view crashed on the layout change.
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("Sub")));
        for (const QString &name : {QStringLiteral("a.txt"), QStringLiteral("b.jpg"), QStringLiteral("c.txt"), QStringLiteral("d.jpg")}) {
            QFile file(root.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        QVERIFY(FolderMetadata::togglePin(root.path(), QStringLiteral("c.txt")));
        const auto restore = qScopeGuard([] {
            Settings::setPinnedItemsFirst(true);
        });
        Settings::setPinnedItemsFirst(true);
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(root.path()));
        QTRY_COMPARE(view.itemCount(), 5);
        view.setViewMode(FolderView::ViewMode::Icons);
        view.setGroupBy(QStringLiteral("ext"));
        const QAbstractItemModel *model = view.currentView()->model();
        const auto names = [model] {
            QStringList result;
            for (int row = 0; row < model->rowCount(); ++row) {
                result.append(model->index(row, 0).data().toString());
            }
            return result;
        };
        QTRY_COMPARE(names(),
                     QStringList({QStringLiteral("Sub"), QStringLiteral("b.jpg"), QStringLiteral("d.jpg"), QStringLiteral("c.txt"), QStringLiteral("a.txt")}));
        view.setGroupBy(QStringLiteral("type"));
        QTRY_COMPARE(names().indexOf(QStringLiteral("c.txt")) + 1, names().indexOf(QStringLiteral("a.txt")));
    }

    void showingHiddenFilesWhileACachedFolderListsAddsThemOnce()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        for (const QString &name : {QStringLiteral("a.txt"), QStringLiteral(".hidden.txt")}) {
            QFile file(root.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        const QUrl url = QUrl::fromLocalFile(root.path());
        const auto restore = qScopeGuard([] {
            Settings::setShowHiddenFiles(false);
        });
        Settings::setShowHiddenFiles(false);
        {
            FolderView first;
            first.setUrl(url);
            QTRY_VERIFY(!first.isLoading());
        }
        // KIO now has the folder cached, so the next listing starts with a
        // queued job; showing hidden files before it ran listed them twice.
        FolderView view;
        view.setUrl(url);
        QVERIFY(!view.showHiddenFiles());
        view.setShowHiddenFiles(true);
        QTRY_VERIFY(!view.isLoading());
        QTest::qWait(200);
        QStringList listed;
        const QAbstractItemModel *model = view.currentView()->model();
        for (int row = 0; row < model->rowCount(); ++row) {
            listed.append(model->index(row, 0).data().toString());
        }
        listed.sort();
        QCOMPARE(listed, QStringList({QStringLiteral(".hidden.txt"), QStringLiteral("a.txt")}));
    }

    void folderColoursShowOnIconsOrNames()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("Projects")));
        const QColor color(0x12, 0x34, 0x56);
        QVERIFY(FolderMetadata::setFolderColor(root.filePath(QStringLiteral("Projects")), color.name()));
        const auto restore = qScopeGuard([] {
            Settings::setFolderColorStyle(Settings::EnumFolderColorStyle::Icon);
            FolderColors::clearCache();
        });
        FolderColors::clearCache();
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(root.path()));
        QTRY_COMPARE(view.itemCount(), 1);
        const QModelIndex folder = view.currentView()->model()->index(0, 0);
        QCOMPARE(folder.data().toString(), QStringLiteral("Projects"));
        const auto badgePixel = [&folder] {
            return folder.data(Qt::DecorationRole).value<QIcon>().pixmap(48).toImage().pixelColor(38, 38);
        };

        Settings::setFolderColorStyle(Settings::EnumFolderColorStyle::Badge);
        QCOMPARE(badgePixel(), color);
        QVERIFY(!folder.data(Qt::ForegroundRole).value<QColor>().isValid());

        Settings::setFolderColorStyle(Settings::EnumFolderColorStyle::Hidden);
        QVERIFY(badgePixel() != color);
        QVERIFY(!folder.data(Qt::ForegroundRole).value<QColor>().isValid());

        Settings::setFolderColorStyle(Settings::EnumFolderColorStyle::Name);
        QVERIFY(badgePixel() != color);
        QCOMPARE(folder.data(Qt::ForegroundRole).value<QColor>(), ColorSchemes::readable(color, QApplication::palette().color(QPalette::Base), 4.5));
    }

    void selectionPatternsSelectAndDeselectInBothViews()
    {
        FolderView view;
        view.setUrl(m_a);
        QTRY_COMPARE(view.itemCount(), 3);

        QCOMPARE(view.applySelectionPattern(QStringLiteral("*.jpg"), true), 1);
        QCOMPARE(view.selectedItems().size(), 1);
        QCOMPARE(view.selectedItems().first().name(), QStringLiteral("photo.jpg"));

        view.setViewMode(FolderView::ViewMode::Icons);
        view.clearSelection();
        QCOMPARE(view.applySelectionPattern(QStringLiteral("*.txt"), true), 1);
        QCOMPARE(view.selectedItems().size(), 1);
        QCOMPARE(view.selectedItems().first().name(), QStringLiteral("notes.txt"));
        QCOMPARE(view.applySelectionPattern(QStringLiteral("*.txt"), false), 1);
        QVERIFY(view.selectedItems().isEmpty());
    }

    void compactViewUsesColumnsAndRemembersFormat()
    {
        const QString path = m_root.filePath(QStringLiteral("compact"));
        QVERIFY(QDir().mkpath(path));
        for (int i = 0; i < 12; ++i) {
            QFile file(QDir(path).filePath(QStringLiteral("file%1.txt").arg(i)));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        FolderView view;
        view.resize(600, 150);
        view.setUrl(QUrl::fromLocalFile(path));
        view.setViewMode(FolderView::ViewMode::Compact);
        view.show();
        QTRY_COMPARE(view.itemCount(), 12);
        auto *list = qobject_cast<QListView *>(view.currentView());
        QVERIFY(list);
        QCOMPARE(list->flow(), QListView::TopToBottom);
        QVERIFY(list->isWrapping());
        QTRY_VERIFY(list->visualRect(list->model()->index(11, 0)).left() > list->visualRect(list->model()->index(0, 0)).left());
        view.selectUrls({QUrl::fromLocalFile(QDir(path).filePath(QStringLiteral("file0.txt")))});
        QCOMPARE(view.selectedItems().size(), 1);
        view.setViewMode(FolderView::ViewMode::Details);
        QCOMPARE(view.selectedItems().size(), 1);
        view.setViewMode(FolderView::ViewMode::Compact);
        view.setUrl(m_b);
        view.setUrl(QUrl::fromLocalFile(path));
        QCOMPARE(view.viewMode(), FolderView::ViewMode::Compact);
    }

    void cardViewLaysOutCardsAndRemembersFormat()
    {
        const QString path = m_root.filePath(QStringLiteral("cards"));
        QVERIFY(QDir().mkpath(path));
        for (int i = 0; i < 6; ++i) {
            QFile file(QDir(path).filePath(QStringLiteral("card%1.txt").arg(i)));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        FolderView view;
        view.resize(800, 500);
        view.setUrl(QUrl::fromLocalFile(path));
        view.setViewMode(FolderView::ViewMode::Cards);
        view.show();
        QTRY_COMPARE(view.itemCount(), 6);
        auto *cards = qobject_cast<QListView *>(view.currentView());
        QVERIFY(cards);
        QCOMPARE(cards->objectName(), QStringLiteral("cardView"));
        QCOMPARE(cards->viewMode(), QListView::IconMode);
        QVERIFY(qobject_cast<CardDelegate *>(cards->itemDelegate()));
        QCOMPARE(cards->iconSize(), QSize(Settings::cardPreviewSize(), Settings::cardPreviewSize()));
        QVERIFY(cards->gridSize().height() > Settings::cardPreviewSize());
        const QModelIndex first = cards->model()->index(0, 0);
        const QModelIndex second = cards->model()->index(1, 0);
        QTRY_VERIFY(!cards->visualRect(second).isEmpty());
        QCOMPARE(cards->visualRect(second).top(), cards->visualRect(first).top());
        QVERIFY(cards->visualRect(second).left() > cards->visualRect(first).left());

        const auto restoreColumns = qScopeGuard([] {
            Settings::self()->setCardColumns(0);
        });
        Settings::self()->setCardColumns(2);
        view.reloadListingSettings();
        QTRY_VERIFY(cards->visualRect(cards->model()->index(2, 0)).top() > cards->visualRect(first).top());
        QVERIFY(cards->gridSize().width() * 2 <= cards->viewport()->width());
        QVERIFY(cards->gridSize().width() * 3 > cards->viewport()->width());

        view.selectUrls({QUrl::fromLocalFile(QDir(path).filePath(QStringLiteral("card0.txt")))});
        QCOMPARE(view.selectedItems().size(), 1);
        view.setViewMode(FolderView::ViewMode::Details);
        QCOMPARE(view.selectedItems().size(), 1);
        view.setViewMode(FolderView::ViewMode::Cards);
        QCOMPARE(view.selectedItems().size(), 1);
        view.setUrl(m_b);
        view.setUrl(QUrl::fromLocalFile(path));
        QCOMPARE(view.viewMode(), FolderView::ViewMode::Cards);
        FolderMetadata::Format format;
        QVERIFY(FolderMetadata::format(FolderMetadata::read(path), &format));
        QCOMPARE(format.view, QStringLiteral("cards"));
    }

    void cardInformationShowsRatingLabelAndTags()
    {
        const QString path = m_root.filePath(QStringLiteral("cardinfo"));
        QVERIFY(QDir().mkpath(path));
        QFile file(QDir(path).filePath(QStringLiteral("rated.txt")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("hello");
        file.close();
        QVERIFY(FolderMetadata::setRating(path, QStringLiteral("rated.txt"), 3));
        QVERIFY(FolderMetadata::setLabel(path, QStringLiteral("rated.txt"), QStringLiteral("red")));
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(path));
        view.setViewMode(FolderView::ViewMode::Cards);
        QTRY_COMPARE(view.itemCount(), 1);
        const QModelIndex index = view.currentView()->model()->index(0, 0);
        QCOMPARE(index.data(CardRoles::Rating).toInt(), 3);
        QCOMPARE(index.data(CardRoles::Label).toString(), QStringLiteral("red"));
        QVERIFY(index.data(CardRoles::Tags).canConvert<QStringList>());
        QCOMPARE(CardDelegate::informationText(index, QStringLiteral("rating")), QStringLiteral("★★★☆☆"));
        QCOMPARE(CardDelegate::informationText(index, QStringLiteral("label")), QStringLiteral("Red"));
        QVERIFY(!CardDelegate::informationText(index, QStringLiteral("size")).isEmpty());
        QVERIFY(CardDelegate::informationText(index, QStringLiteral("unknown")).isEmpty());
    }

    void cardViewRenamesInPlace()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QFile file(dir.filePath(QStringLiteral("before.txt")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        FolderView view;
        view.resize(600, 400);
        view.setUrl(QUrl::fromLocalFile(dir.path()));
        view.setViewMode(FolderView::ViewMode::Details);
        view.show();
        QTRY_COMPARE(view.itemCount(), 1);
        view.selectUrls({QUrl::fromLocalFile(file.fileName())});
        QVERIFY(!view.renameInline());
        view.setViewMode(FolderView::ViewMode::Cards);
        QVERIFY(view.renameInline());
        auto *editor = view.findChild<QLineEdit *>(QStringLiteral("cardNameEditor"));
        QVERIFY(editor);
        QCOMPARE(editor->text(), QStringLiteral("before.txt"));
        QTRY_COMPARE(editor->selectedText(), QStringLiteral("before"));
        editor->setText(QStringLiteral("after.txt"));
        QTest::keyClick(editor, Qt::Key_Return);
        QTRY_VERIFY(QFile::exists(dir.filePath(QStringLiteral("after.txt"))));
        QVERIFY(!QFile::exists(dir.filePath(QStringLiteral("before.txt"))));
    }

    void columnMenuFitsVisibleColumns()
    {
        FolderView view;
        view.setUrl(m_a);
        view.resize(900, 400);
        view.show();
        QTRY_COMPARE(view.itemCount(), 3);
        auto *details = qobject_cast<QTreeView *>(view.currentView());
        QVERIFY(details);
        auto *header = details->header();
        header->setSectionResizeMode(KDirModel::Name, QHeaderView::Interactive);
        header->resizeSection(KDirModel::Name, 500);
        const int before = header->sectionSize(KDirModel::Name);
        bool found = false;
        QTimer::singleShot(0, &view, [&found] {
            auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            if (!menu) {
                return;
            }
            for (QAction *action : menu->actions()) {
                if (action->text() == QLatin1String("Fit All Columns to Contents")) {
                    found = true;
                    action->trigger();
                    break;
                }
            }
            menu->close();
        });
        QVERIFY(QMetaObject::invokeMethod(header, "customContextMenuRequested", Qt::DirectConnection, Q_ARG(QPoint, QPoint(10, 5))));
        QVERIFY(found);
        QVERIFY(header->sectionSize(KDirModel::Name) < before);
        QVERIFY(details->isColumnHidden(KDirModel::Owner));
    }

    void columnMenuFillsSelectedColumn()
    {
        FolderView view;
        view.setUrl(m_a);
        view.resize(900, 400);
        view.show();
        QTRY_COMPARE(view.itemCount(), 3);
        auto *details = qobject_cast<QTreeView *>(view.currentView());
        QVERIFY(details);
        auto *header = details->header();
        QVERIFY(details->isColumnHidden(KDirModel::Owner));
        const int column = KDirModel::Size;
        const int otherWidth = header->sectionSize(KDirModel::Name);
        bool found = false;
        QTimer::singleShot(0, &view, [&found] {
            auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            if (!menu) {
                return;
            }
            for (QAction *action : menu->actions()) {
                if (action->text() == QLatin1String("Fill Remaining Space")) {
                    found = true;
                    action->trigger();
                    break;
                }
            }
            menu->close();
        });
        const QPoint pos(header->sectionViewportPosition(column) + 2, 5);
        QVERIFY(QMetaObject::invokeMethod(header, "customContextMenuRequested", Qt::DirectConnection, Q_ARG(QPoint, pos)));
        QVERIFY(found);
        QCOMPARE(header->sectionResizeMode(column), QHeaderView::Stretch);
        QCOMPARE(header->sectionSize(KDirModel::Name), otherWidth);
        QTest::qWait(350);
        view.reloadListingSettings();
        QCOMPARE(header->sectionResizeMode(column), QHeaderView::Stretch);
        FolderView restored;
        restored.resize(900, 400);
        restored.setUrl(m_a);
        auto *restoredDetails = qobject_cast<QTreeView *>(restored.currentView());
        QVERIFY(restoredDetails);
        QCOMPARE(restoredDetails->header()->sectionResizeMode(column), QHeaderView::Stretch);
        QTRY_COMPARE(header->length(), header->viewport()->width());
        view.resize(1000, 400);
        QTRY_COMPARE(header->length(), header->viewport()->width());
        QCOMPARE(header->sectionSize(KDirModel::Name), otherWidth);
        header->resizeSection(KDirModel::Name, header->viewport()->width() + 100);
        QTRY_VERIFY(header->length() > header->viewport()->width());
        QVERIFY(header->sectionSize(column) >= header->minimumSectionSize());
    }

    void columnLayoutSurvivesReopeningFolder()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QUrl url = QUrl::fromLocalFile(directory.path());
        {
            FolderView view;
            view.resize(900, 400);
            view.setUrl(url);
            view.show();
            auto *tree = qobject_cast<QTreeView *>(view.currentView());
            QVERIFY(tree);
            auto *header = tree->header();
            view.setColumnVisible(KDirModel::Owner, true);
            header->moveSection(header->visualIndex(KDirModel::Owner), 1);
            header->setSectionResizeMode(KDirModel::Size, QHeaderView::Interactive);
            header->resizeSection(KDirModel::Size, 135);
        }
        KSharedConfig::openStateConfig()->reparseConfiguration();
        FolderView restored;
        restored.resize(900, 400);
        restored.setUrl(url);
        restored.show();
        auto *tree = qobject_cast<QTreeView *>(restored.currentView());
        QVERIFY(tree);
        QVERIFY(!tree->isColumnHidden(KDirModel::Owner));
        QCOMPARE(tree->header()->visualIndex(KDirModel::Owner), 1);
        QCOMPARE(tree->header()->sectionSize(KDirModel::Size), 135);
    }

    void folderFormatChangesTakePrecedenceOverSavedColumnVisibility()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        FolderMetadata::Format format{QStringLiteral("list"), {QStringLiteral("size")}, QStringLiteral("name"), true, QStringLiteral("none")};
        QVERIFY(FolderMetadata::setFormat(directory.path(), format));
        {
            FolderView view;
            view.resize(900, 400);
            view.setUrl(QUrl::fromLocalFile(directory.path()));
            view.show();
            auto *tree = qobject_cast<QTreeView *>(view.currentView());
            QVERIFY(tree);
            tree->header()->moveSection(tree->header()->visualIndex(KDirModel::Owner), 1);
            tree->header()->resizeSection(KDirModel::Size, 135);
        }
        format.columns = {QStringLiteral("owner")};
        QVERIFY(FolderMetadata::setFormat(directory.path(), format));
        FolderView restored;
        restored.setUrl(QUrl::fromLocalFile(directory.path()));
        QVERIFY(restored.isColumnVisible(KDirModel::Owner));
        QVERIFY(!restored.isColumnVisible(KDirModel::Size));
    }

    void draggingAColumnBoundaryPersistsItsWidth()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        int width = 0;
        {
            FolderView view;
            view.resize(1000, 400);
            view.setUrl(QUrl::fromLocalFile(directory.path()));
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            auto *tree = qobject_cast<QTreeView *>(view.currentView());
            QVERIFY(tree);
            auto *header = tree->header();
            const int column = KDirModel::Size;
            const int before = header->sectionSize(column);
            const QPoint handle(header->sectionViewportPosition(column) + before - 1, header->height() / 2);
            QVERIFY(header->viewport()->rect().contains(handle));
            QTest::mousePress(header->viewport(), Qt::LeftButton, Qt::NoModifier, handle);
            QTest::mouseMove(header->viewport(), handle + QPoint(40, 0), 10);
            QTest::mouseRelease(header->viewport(), Qt::LeftButton, Qt::NoModifier, handle + QPoint(40, 0));
            width = header->sectionSize(column);
            QVERIFY(width != before);
        }
        KSharedConfig::openStateConfig()->reparseConfiguration();
        FolderView restored;
        restored.resize(1000, 400);
        restored.setUrl(QUrl::fromLocalFile(directory.path()));
        auto *tree = qobject_cast<QTreeView *>(restored.currentView());
        QVERIFY(tree);
        QCOMPARE(tree->header()->sectionSize(KDirModel::Size), width);
    }

    void automaticColumnSizingDoesNotCreateAnOverride()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        {
            FolderView view;
            view.resize(900, 400);
            view.setUrl(QUrl::fromLocalFile(directory.path()));
            view.show();
            QVERIFY(QTest::qWaitForWindowExposed(&view));
            view.resize(1100, 400);
            QTest::qWait(350);
        }
        QVERIFY(KSharedConfig::openStateConfig()->group(QStringLiteral("DetailsColumnLayouts")).keyList().isEmpty());
    }

    void columnPresetsRoundTripAndRejectInvalidData()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        KConfig config(directory.filePath(QStringLiteral("presetsrc")), KConfig::SimpleConfig);
        KConfigGroup group(&config, QStringLiteral("ColumnPresets"));
        const QList<ColumnPresets::Preset> expected{{QStringLiteral("Work"), QByteArray("layout"), true}};
        QString error;
        QVERIFY2(ColumnPresets::save(group, expected, &error), qPrintable(error));
        QCOMPARE(ColumnPresets::load(group, &error), expected);
        QVERIFY(error.isEmpty());
        KConfig reopened(directory.filePath(QStringLiteral("presetsrc")), KConfig::SimpleConfig);
        QCOMPARE(ColumnPresets::load(KConfigGroup(&reopened, QStringLiteral("ColumnPresets")), &error), expected);
        const QList<ColumnPresets::Preset> duplicate{expected.first(), {QStringLiteral(" work "), QByteArray("layout"), false}};
        QVERIFY(!ColumnPresets::save(group, duplicate, &error));
        QCOMPARE(ColumnPresets::load(group, &error), expected);
        group.writeEntry("Presets", QByteArray("invalid"));
        QVERIFY(ColumnPresets::load(group, &error).isEmpty());
        QVERIFY(!error.isEmpty());
        QVERIFY(!ColumnPresets::save(group, expected, &error));
        QCOMPARE(group.readEntry("Presets", QByteArray()), QByteArray("invalid"));
    }

    void columnPresetMenuSavesAndAppliesLayouts()
    {
        KSharedConfig::openConfig()->deleteGroup(QStringLiteral("DetailsColumnPresets"));
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        FolderView view;
        view.resize(900, 400);
        view.setUrl(QUrl::fromLocalFile(directory.path()));
        view.show();
        auto *tree = qobject_cast<QTreeView *>(view.currentView());
        QVERIFY(tree);
        auto *header = tree->header();
        header->setSectionResizeMode(KDirModel::Size, QHeaderView::Interactive);
        header->resizeSection(KDirModel::Size, 145);
        view.setColumnVisible(KDirModel::Owner, true);
        header->moveSection(header->visualIndex(KDirModel::Owner), 1);
        bool plainConfirmation = false;
        const auto trigger = [&view, header, &plainConfirmation](const QString &submenuName, const QString &actionName, bool enterName) {
            bool found = false;
            QTimer::singleShot(0, &view, [&view, &found, &plainConfirmation, submenuName, actionName, enterName] {
                auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
                if (!menu) {
                    return;
                }
                QMenu *presets = menu->findChild<QMenu *>(QStringLiteral("columnPresetsMenu"));
                QMenu *container = submenuName.isEmpty() ? presets : presets ? presets->findChild<QMenu *>(submenuName) : nullptr;
                if (container) {
                    for (QAction *action : container->actions()) {
                        if (action->objectName() == actionName) {
                            found = true;
                            QTimer::singleShot(0, &view, [enterName, &plainConfirmation] {
                                if (enterName) {
                                    if (auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget())) {
                                        dialog->setTextValue(QStringLiteral("Compact & Team"));
                                        dialog->accept();
                                    }
                                } else if (auto *dialog = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
                                    plainConfirmation = dialog->text().contains(QStringLiteral("Compact & Team")) && dialog->textFormat() == Qt::PlainText;
                                    dialog->button(QMessageBox::Yes)->click();
                                }
                            });
                            action->trigger();
                            break;
                        }
                    }
                }
                menu->close();
            });
            QMetaObject::invokeMethod(header, "customContextMenuRequested", Qt::DirectConnection, Q_ARG(QPoint, QPoint(10, 5)));
            return found;
        };
        QVERIFY(trigger({}, QStringLiteral("saveColumnPreset"), true));
        header->resizeSection(KDirModel::Size, 240);
        view.setColumnVisible(KDirModel::Owner, false);
        tree->sortByColumn(KDirModel::ModifiedTime, Qt::DescendingOrder);
        QVERIFY(trigger(QStringLiteral("applyColumnPresetMenu"), QStringLiteral("Compact & Team"), false));
        QCOMPARE(header->sectionSize(KDirModel::Size), 145);
        QVERIFY(!tree->isColumnHidden(KDirModel::Owner));
        QCOMPARE(header->visualIndex(KDirModel::Owner), 1);
        QCOMPARE(header->sortIndicatorSection(), int(KDirModel::ModifiedTime));
        QCOMPARE(header->sortIndicatorOrder(), Qt::DescendingOrder);
        QVERIFY(trigger(QStringLiteral("deleteColumnPresetMenu"), QStringLiteral("Compact & Team"), false));
        QVERIFY(plainConfirmation);
        QString error;
        QVERIFY(ColumnPresets::load(KSharedConfig::openConfig()->group(QStringLiteral("DetailsColumnPresets")), &error).isEmpty());
        QVERIFY(error.isEmpty());
        KSharedConfig::openConfig()->deleteGroup(QStringLiteral("DetailsColumnPresets"));
    }

    void legacyColumnPresetRestoresAfterColumnsAreAdded()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QStandardItemModel oldModel(0, KDirModel::ColumnCount);
        QHeaderView oldHeader(Qt::Horizontal);
        oldHeader.setModel(&oldModel);
        oldHeader.setSectionResizeMode(QHeaderView::Interactive);
        oldHeader.resizeSection(KDirModel::Size, 145);
        oldHeader.moveSection(oldHeader.visualIndex(KDirModel::Owner), 1);
        oldHeader.hideSection(KDirModel::Type);
        KConfigGroup group = KSharedConfig::openConfig()->group(QStringLiteral("DetailsColumnPresets"));
        QString error;
        QVERIFY(ColumnPresets::save(group, {{QStringLiteral("Legacy"), oldHeader.saveState(), false}}, &error));
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(directory.path()));
        view.setViewMode(FolderView::ViewMode::Details);
        view.show();
        auto *tree = qobject_cast<QTreeView *>(view.currentView());
        QVERIFY(tree);
        QTimer::singleShot(0, &view, [] {
            auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            if (!menu) {
                return;
            }
            auto *presets = menu->findChild<QMenu *>(QStringLiteral("applyColumnPresetMenu"));
            if (presets) {
                for (QAction *action : presets->actions()) {
                    if (action->text() == QLatin1String("Legacy")) {
                        action->trigger();
                    }
                }
            }
            menu->close();
        });
        QVERIFY(QMetaObject::invokeMethod(tree->header(), "customContextMenuRequested", Qt::DirectConnection, Q_ARG(QPoint, QPoint(10, 5))));
        QCOMPARE(tree->header()->sectionSize(KDirModel::Size), 145);
        QCOMPARE(tree->header()->visualIndex(KDirModel::Owner), 1);
        QVERIFY(tree->isColumnHidden(KDirModel::Type));
        QCOMPARE(tree->header()->count(), tree->model()->columnCount());
        for (int column = KDirModel::ColumnCount; column < tree->header()->count(); ++column) {
            QVERIFY(tree->isColumnHidden(column));
        }
        KSharedConfig::openConfig()->deleteGroup(QStringLiteral("DetailsColumnPresets"));
    }

    void imageFolderUsesMediaDefaultsWithoutCreatingFormat()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QImage image(17, 23, QImage::Format_RGB32);
        image.fill(Qt::red);
        QVERIFY(image.save(directory.filePath(QStringLiteral("image.png"))));
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(directory.path()));
        view.setViewMode(FolderView::ViewMode::Details);
        view.show();
        auto *tree = qobject_cast<QTreeView *>(view.currentView());
        QVERIFY(tree);
        int width = -1;
        for (int i = 0; i < MediaColumns::columns().size(); ++i) {
            if (MediaColumns::columns().at(i).key == QLatin1String("meta:width")) {
                width = KDirModel::ColumnCount + i;
            }
        }
        QVERIFY(width >= 0);
        QTRY_VERIFY(!tree->isColumnHidden(width));
        QVERIFY(!QFileInfo::exists(directory.filePath(QStringLiteral(".mfm.json"))));
    }

    void imageFolderUsesConfiguredDefaults()
    {
        const QStringList previous = Settings::imageFolderColumns();
        const auto restore = qScopeGuard([previous] {
            Settings::self()->setImageFolderColumns(previous);
        });
        Settings::self()->setImageFolderColumns({QStringLiteral("meta:artist")});
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QImage image(17, 23, QImage::Format_RGB32);
        image.fill(Qt::red);
        QVERIFY(image.save(directory.filePath(QStringLiteral("image.png"))));
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(directory.path()));
        view.setViewMode(FolderView::ViewMode::Details);
        view.show();
        auto *tree = qobject_cast<QTreeView *>(view.currentView());
        QVERIFY(tree);
        int artist = -1;
        int width = -1;
        for (int i = 0; i < MediaColumns::columns().size(); ++i) {
            const QString key = MediaColumns::columns().at(i).key;
            if (key == QLatin1String("meta:artist")) {
                artist = KDirModel::ColumnCount + i;
            } else if (key == QLatin1String("meta:width")) {
                width = KDirModel::ColumnCount + i;
            }
        }
        QVERIFY(artist >= 0 && width >= 0);
        QTRY_VERIFY(!tree->isColumnHidden(artist));
        QVERIFY(tree->isColumnHidden(width));
    }

    void videoFolderUsesMediaDefaults()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QFile video(directory.filePath(QStringLiteral("video.mp4")));
        QVERIFY(video.open(QIODevice::WriteOnly));
        QCOMPARE(video.write(QByteArray::fromHex("000000186674797069736f6d0000000069736f6d6d703432")), 24);
        video.close();
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(directory.path()));
        view.setViewMode(FolderView::ViewMode::Details);
        view.show();
        auto *tree = qobject_cast<QTreeView *>(view.currentView());
        QVERIFY(tree);
        int frameRate = -1;
        for (int i = 0; i < MediaColumns::columns().size(); ++i) {
            if (MediaColumns::columns().at(i).key == QLatin1String("meta:frameRate")) {
                frameRate = KDirModel::ColumnCount + i;
            }
        }
        QVERIFY(frameRate >= 0);
        QTRY_VERIFY(!tree->isColumnHidden(frameRate));
    }

    void changedMediaDefaultsApplyToOpenFolder()
    {
        const QStringList previous = Settings::imageFolderColumns();
        const auto restore = qScopeGuard([previous] {
            Settings::self()->setImageFolderColumns(previous);
        });
        Settings::self()->setImageFolderColumns({QStringLiteral("meta:width")});
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QImage image(17, 23, QImage::Format_RGB32);
        image.fill(Qt::red);
        QVERIFY(image.save(directory.filePath(QStringLiteral("image.png"))));
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(directory.path()));
        view.setViewMode(FolderView::ViewMode::Details);
        view.show();
        auto *tree = qobject_cast<QTreeView *>(view.currentView());
        QVERIFY(tree);
        int width = -1;
        int height = -1;
        for (int i = 0; i < MediaColumns::columns().size(); ++i) {
            const QString key = MediaColumns::columns().at(i).key;
            if (key == QLatin1String("meta:width")) {
                width = KDirModel::ColumnCount + i;
            } else if (key == QLatin1String("meta:height")) {
                height = KDirModel::ColumnCount + i;
            }
        }
        QVERIFY(width >= 0 && height >= 0);
        QTRY_VERIFY(!tree->isColumnHidden(width));
        Settings::self()->setImageFolderColumns({QStringLiteral("meta:height")});
        view.reloadListingSettings();
        QVERIFY(tree->isColumnHidden(width));
        QVERIFY(!tree->isColumnHidden(height));
        QVERIFY(!QFileInfo::exists(directory.filePath(QStringLiteral(".mfm.json"))));
    }

    void mediaFolderSettingsMatchCatalogDefaults()
    {
        QCOMPARE(Settings::self()->findItem(QStringLiteral("AudioFolderColumns"))->getDefault().toStringList(),
                 MediaColumns::defaults(MediaColumns::FolderType::Audio));
        QCOMPARE(Settings::self()->findItem(QStringLiteral("VideoFolderColumns"))->getDefault().toStringList(),
                 MediaColumns::defaults(MediaColumns::FolderType::Video));
        QCOMPARE(Settings::self()->findItem(QStringLiteral("ImageFolderColumns"))->getDefault().toStringList(),
                 MediaColumns::defaults(MediaColumns::FolderType::Image));
    }

    void mediaColumnsSortNumerically()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QVERIFY(QDir(directory.path()).mkdir(QStringLiteral("folder")));
        QImage small(2, 5, QImage::Format_RGB32);
        small.fill(Qt::red);
        QVERIFY(small.save(directory.filePath(QStringLiteral("z.png"))));
        QImage large(11, 5, QImage::Format_RGB32);
        large.fill(Qt::red);
        QVERIFY(large.save(directory.filePath(QStringLiteral("a.png"))));
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(directory.path()));
        view.setViewMode(FolderView::ViewMode::Details);
        view.show();
        QTRY_COMPARE(view.itemCount(), 3);
        auto *tree = qobject_cast<QTreeView *>(view.currentView());
        QVERIFY(tree);
        int width = -1;
        for (int i = 0; i < MediaColumns::columns().size(); ++i) {
            if (MediaColumns::columns().at(i).key == QLatin1String("meta:width")) {
                width = KDirModel::ColumnCount + i;
            }
        }
        QVERIFY(width >= 0);
        tree->sortByColumn(width, Qt::AscendingOrder);
        QTRY_COMPARE(tree->model()->index(0, 0).data().toString(), QStringLiteral("folder"));
        QTRY_COMPARE(tree->model()->index(1, 0).data().toString(), QStringLiteral("z.png"));
        QCOMPARE(tree->model()->index(2, 0).data().toString(), QStringLiteral("a.png"));
        tree->sortByColumn(width, Qt::DescendingOrder);
        QTRY_COMPARE(tree->model()->index(0, 0).data().toString(), QStringLiteral("folder"));
        QTRY_COMPARE(tree->model()->index(1, 0).data().toString(), QStringLiteral("a.png"));
        QCOMPARE(tree->model()->index(2, 0).data().toString(), QStringLiteral("z.png"));
    }

    void mediaDurationSortsByRawValue()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto writeWave = [&directory](const QString &name, int seconds) {
            QFile file(directory.filePath(name));
            if (!file.open(QIODevice::WriteOnly)) {
                return false;
            }
            const quint32 size = seconds * 8000;
            QDataStream stream(&file);
            stream.setByteOrder(QDataStream::LittleEndian);
            stream.writeRawData("RIFF", 4);
            stream << quint32(36 + size);
            stream.writeRawData("WAVEfmt ", 8);
            stream << quint32(16) << quint16(1) << quint16(1) << quint32(8000) << quint32(8000) << quint16(1) << quint16(8);
            stream.writeRawData("data", 4);
            stream << size;
            return stream.writeRawData(QByteArray(size, char(128)).constData(), size) == int(size);
        };
        QVERIFY(writeWave(QStringLiteral("a.wav"), 600));
        QVERIFY(writeWave(QStringLiteral("z.wav"), 599));
        FolderView view;
        view.setUrl(QUrl::fromLocalFile(directory.path()));
        view.setViewMode(FolderView::ViewMode::Details);
        view.show();
        QTRY_COMPARE(view.itemCount(), 2);
        auto *tree = qobject_cast<QTreeView *>(view.currentView());
        QVERIFY(tree);
        int duration = -1;
        for (int i = 0; i < MediaColumns::columns().size(); ++i) {
            if (MediaColumns::columns().at(i).key == QLatin1String("meta:duration")) {
                duration = KDirModel::ColumnCount + i;
            }
        }
        QVERIFY(duration >= 0);
        QTRY_VERIFY(!tree->isColumnHidden(duration));
        tree->sortByColumn(duration, Qt::AscendingOrder);
        QTRY_VERIFY(tree->model()->index(0, duration).data(Qt::EditRole).isValid());
        QTRY_VERIFY(tree->model()->index(1, duration).data(Qt::EditRole).isValid());
        QTRY_COMPARE(tree->model()->index(0, 0).data().toString(), QStringLiteral("z.wav"));
        QCOMPARE(tree->model()->index(1, 0).data().toString(), QStringLiteral("a.wav"));
    }

    void mediaColumnCanBeShownAndRestored()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath(QStringLiteral("image.png"));
        QImage image(17, 23, QImage::Format_RGB32);
        image.fill(Qt::red);
        QVERIFY(image.save(path));
        FolderMetadata::Format format{QStringLiteral("list"), {}, QStringLiteral("name"), true, QStringLiteral("none")};
        QVERIFY(FolderMetadata::setFormat(directory.path(), format));
        FolderView view;
        view.resize(600, 400);
        view.setUrl(QUrl::fromLocalFile(directory.path()));
        view.setViewMode(FolderView::ViewMode::Details);
        view.show();
        QTRY_COMPARE(view.itemCount(), 1);
        auto *tree = qobject_cast<QTreeView *>(view.currentView());
        QVERIFY(tree);
        int width = -1;
        const auto &columns = MediaColumns::columns();
        for (int i = 0; i < columns.size(); ++i) {
            if (columns[i].key == QLatin1String("meta:width")) {
                width = KDirModel::ColumnCount + i;
            }
        }
        QVERIFY(width >= 0);
        QVERIFY(tree->model()->columnCount() > width);
        const QString label = tree->model()->headerData(width, Qt::Horizontal).toString();
        QVERIFY(!label.isEmpty());
        QTimer::singleShot(0, &view, [&label] {
            auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            if (!menu) {
                return;
            }
            for (QAction *action : menu->actions()) {
                if (action->text() == label && action->isCheckable() && !action->isChecked()) {
                    action->trigger();
                    break;
                }
            }
            menu->close();
        });
        QVERIFY(QMetaObject::invokeMethod(tree->header(), "customContextMenuRequested", Qt::DirectConnection, Q_ARG(QPoint, QPoint(10, 5))));
        QVERIFY(!tree->isColumnHidden(width));
        QTRY_COMPARE(tree->model()->index(0, width).data().toInt(), 17);
        FolderView restored;
        restored.setUrl(QUrl::fromLocalFile(directory.path()));
        auto *restoredTree = qobject_cast<QTreeView *>(restored.currentView());
        QVERIFY(restoredTree);
        QVERIFY(!restoredTree->isColumnHidden(width));
    }

    void cardSelectionMarkersCanBeEnabledAndDisabled()
    {
        const bool previous = Settings::cardSelectionMarkers();
        const auto restore = qScopeGuard([previous] {
            Settings::setCardSelectionMarkers(previous);
        });
        Settings::setCardSelectionMarkers(false);
        FolderView view;
        view.resize(600, 400);
        view.setPreviewsEnabled(false);
        view.setUrl(m_a);
        view.setSelectionMarkersVisible(false);
        view.setSelectionMode(false);
        view.setViewMode(FolderView::ViewMode::Cards);
        view.show();
        QTRY_COMPARE(view.itemCount(), 3);
        QSignalSpy activated(&view, &FolderView::itemActivated);
        auto *listing = view.currentView();
        auto *delegate = qobject_cast<CardDelegate *>(listing->itemDelegate());
        QVERIFY(delegate);
        const QModelIndex index = listing->model()->index(0, 0);
        QTRY_VERIFY(!listing->visualRect(index).isEmpty());
        const QRect marker = CardDelegate::markerRect(CardDelegate::cardRect(listing->visualRect(index), delegate->itemSpace()), listing->layoutDirection());
        const QImage withoutMarker = listing->viewport()->grab(marker).toImage();

        Settings::setCardSelectionMarkers(true);
        view.reloadListingSettings();
        QTRY_VERIFY(listing->viewport()->grab(marker).toImage() != withoutMarker);
        QVERIFY(!view.selectionMarkersVisible());
        const QImage withMarker = listing->viewport()->grab(marker).toImage();
        Settings::setCardSelectionMarkers(false);
        view.reloadListingSettings();
        QTRY_VERIFY(listing->viewport()->grab(marker).toImage() != withMarker);
        Settings::setCardSelectionMarkers(true);
        view.reloadListingSettings();
        QTest::mouseClick(listing->viewport(), Qt::LeftButton, Qt::NoModifier, marker.center());
        QCOMPARE(view.selectedItems().size(), 1);
        QTest::mouseClick(listing->viewport(), Qt::LeftButton, Qt::NoModifier, marker.center());
        QVERIFY(view.selectedItems().isEmpty());
        listing->setLayoutDirection(Qt::RightToLeft);
        const QRect rtlMarker = CardDelegate::markerRect(CardDelegate::cardRect(listing->visualRect(index), delegate->itemSpace()), Qt::RightToLeft);
        QTest::mouseClick(listing->viewport(), Qt::LeftButton, Qt::NoModifier, rtlMarker.center());
        QCOMPARE(view.selectedItems().size(), 1);
        QTest::mouseClick(listing->viewport(), Qt::LeftButton, Qt::NoModifier, rtlMarker.center());
        QVERIFY(view.selectedItems().isEmpty());
        QTest::mouseDClick(listing->viewport(), Qt::LeftButton, Qt::NoModifier, rtlMarker.center());
        QTest::mouseRelease(listing->viewport(), Qt::LeftButton, Qt::NoModifier, rtlMarker.center());
        QCOMPARE(activated.size(), 0);
    }

    void cardSelectionMarkersDoNotAffectOtherViews()
    {
        const bool previous = Settings::cardSelectionMarkers();
        const auto restore = qScopeGuard([previous] {
            Settings::setCardSelectionMarkers(previous);
        });
        Settings::setCardSelectionMarkers(true);
        FolderView view;
        view.resize(600, 400);
        view.setUrl(m_a);
        view.setSelectionMarkersVisible(false);
        view.setSelectionMode(false);
        view.show();
        QTRY_COMPARE(view.itemCount(), 3);
        for (const auto mode : {FolderView::ViewMode::Details, FolderView::ViewMode::Icons, FolderView::ViewMode::Compact}) {
            view.setViewMode(mode);
            view.clearSelection();
            auto *listing = view.currentView();
            const QModelIndex row = listing->model()->index(0, 0);
            QTRY_VERIFY(!listing->visualRect(row).isEmpty());
            const QRect rect = listing->visualRect(row);
            const QPoint position(rect.left() + 8, rect.bottom() - 8);
            QTest::mouseClick(listing->viewport(), Qt::LeftButton, Qt::NoModifier, position);
            QCOMPARE(view.selectedItems().size(), 1);
            QTest::mouseClick(listing->viewport(), Qt::LeftButton, Qt::NoModifier, position);
            QCOMPARE(view.selectedItems().size(), 1);
        }
        view.setViewMode(FolderView::ViewMode::Cards);
        view.clearSelection();
        auto *listing = view.currentView();
        const QModelIndex index = listing->model()->index(0, 0);
        QTRY_VERIFY(!listing->visualRect(index).isEmpty());
        const QPoint marker = listing->visualRect(index).topLeft() + QPoint(10, 10);
        QTest::mouseClick(listing->viewport(), Qt::LeftButton, Qt::NoModifier, marker);
        QTest::mouseClick(listing->viewport(), Qt::LeftButton, Qt::NoModifier, marker);
        QVERIFY(view.selectedItems().isEmpty());
    }

    // GH1082: KIO can report a folder complete before handing this view the
    // items it already has, as when another lister listed it first. The view
    // reports the listing ready only once the items are shown.
    void listingReadyWaitsForTheItems()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        for (const QString &name : {QStringLiteral("one"), QStringLiteral("two"), QStringLiteral("three")}) {
            QVERIFY(QDir(directory.path()).mkdir(name));
        }
        const QUrl url = QUrl::fromLocalFile(directory.path());
        FolderView view;
        view.setUrl(url);
        QTRY_COMPARE(view.itemCount(), 3);
        view.setUrl(m_a);
        QTRY_COMPARE(view.itemCount(), 3);

        QList<int> countsWhenReady;
        connect(&view, &FolderView::listingReady, &view, [&view, &countsWhenReady] {
            countsWhenReady.append(view.itemCount());
        });
        view.setUrl(url);
        auto *lister = view.findChild<KDirLister *>();
        QVERIFY(lister);
        QVERIFY(view.itemCount() < 3);
        Q_EMIT lister->listingDirCompleted(url);
        QTRY_COMPARE(view.itemCount(), 3);
        QTRY_COMPARE(countsWhenReady, QList<int>{3});
    }

    void listingStateFollowsTheEndOfLoading()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QUrl url = QUrl::fromLocalFile(directory.path());
        FolderView view;
        view.setUrl(url);
        QTRY_VERIFY(!view.isLoading());
        QTRY_VERIFY2(view.listingStateText().startsWith(QStringLiteral("This folder is empty")), qPrintable(view.listingStateText()));

        // A listing that ends only through listingDirCompleted, after the
        // loading message showed, says what the folder holds rather than
        // still loading.
        auto *lister = view.findChild<KDirLister *>();
        QVERIFY(lister);
        Q_EMIT lister->started(url);
        QVERIFY(view.isLoading());
        QTRY_VERIFY2(view.listingStateText().startsWith(QStringLiteral("Loading")), qPrintable(view.listingStateText()));
        Q_EMIT lister->listingDirCompleted(url);
        QVERIFY(!view.isLoading());
        QVERIFY2(view.listingStateText().startsWith(QStringLiteral("This folder is empty")), qPrintable(view.listingStateText()));
    }

    void selectionMarkersAndModeToggleWithoutActivation()
    {
        FolderView view;
        view.resize(600, 400);
        view.setUrl(m_a);
        view.show();
        QTRY_COMPARE(view.itemCount(), 3);
        QSignalSpy activated(&view, &FolderView::itemActivated);
        view.setSelectionMarkersVisible(true);

        for (const auto mode : {FolderView::ViewMode::Details, FolderView::ViewMode::Icons, FolderView::ViewMode::Compact, FolderView::ViewMode::Cards}) {
            view.setViewMode(mode);
            view.clearSelection();
            auto *listing = view.currentView();
            const QModelIndex index = listing->model()->index(0, 0);
            QTRY_VERIFY(!listing->visualRect(index).isEmpty());
            const QRect rect = listing->visualRect(index);
            // Cards put their marker in the top-left corner; other views in the bottom-left.
            const QPoint marker = mode == FolderView::ViewMode::Cards ? rect.topLeft() + QPoint(10, 10) : QPoint(rect.left() + 8, rect.bottom() - 8);
            QTest::mouseClick(listing->viewport(), Qt::LeftButton, Qt::NoModifier, marker);
            QCOMPARE(view.selectedItems().size(), 1);
            QTest::mouseClick(listing->viewport(), Qt::LeftButton, Qt::NoModifier, marker);
            QVERIFY(view.selectedItems().isEmpty());
        }
        QCOMPARE(activated.size(), 0);
        view.setSelectionMarkersVisible(false);
        view.setSelectionMode(true);
        QVERIFY(view.findChild<QWidget *>(QStringLiteral("selectionBar"))->isVisible());
        auto *listing = view.currentView();
        const QModelIndex first = listing->model()->index(0, 0);
        const QModelIndex second = listing->model()->index(1, 0);
        QTest::mouseClick(listing->viewport(), Qt::LeftButton, Qt::NoModifier, listing->visualRect(first).center());
        QTest::mouseClick(listing->viewport(), Qt::LeftButton, Qt::NoModifier, listing->visualRect(second).center());
        QCOMPARE(view.selectedItems().size(), 2);
        QCOMPARE(activated.size(), 0);
        auto *done = view.findChild<QToolButton *>(QStringLiteral("selectionDone"));
        QVERIFY(done);
        done->click();
        QVERIFY(!view.selectionMode());
        QCOMPARE(view.selectedItems().size(), 2);
    }

    void viewFormatIsRememberedPerFolder()
    {
        FolderMetadata::Format otherFormat;
        otherFormat.view = QStringLiteral("list");
        otherFormat.columns = {QStringLiteral("mode")};
        otherFormat.sortKey = QStringLiteral("size");
        otherFormat.sortAscending = false;
        otherFormat.group = QStringLiteral("date");
        QVERIFY(FolderMetadata::setFormat(m_root.filePath(QStringLiteral("b")), otherFormat));

        FolderView view;
        view.setUrl(m_a);
        QTRY_COMPARE(view.itemCount(), 3);
        view.setViewMode(FolderView::ViewMode::Icons);
        view.setGroupBy(QStringLiteral("type"));
        view.setUrl(m_b);
        QTRY_COMPARE(view.itemCount(), 2);
        QCOMPARE(view.viewMode(), FolderView::ViewMode::Details);
        QCOMPARE(view.groupBy(), QStringLiteral("date"));
        auto *details = view.findChild<QTreeView *>();
        QVERIFY(details);
        QVERIFY(!details->isColumnHidden(KDirModel::Permissions));
        QVERIFY(details->isColumnHidden(KDirModel::Type));
        QCOMPARE(details->header()->sortIndicatorSection(), KDirModel::Size);
        view.setUrl(m_a);
        QTRY_COMPARE(view.itemCount(), 3);
        QCOMPARE(view.viewMode(), FolderView::ViewMode::Icons);
        QCOMPARE(view.groupBy(), QStringLiteral("type"));
    }

    void onlyGroupedDetailsUseVariableRowHeights()
    {
        // Variable row heights make large ungrouped listings quadratic (#807).
        FolderView view;
        view.setUrl(m_a);
        QTRY_COMPARE(view.itemCount(), 3);
        auto *details = view.findChild<QTreeView *>();
        QVERIFY(details);
        view.setGroupBy(QStringLiteral("none"));
        QVERIFY(details->uniformRowHeights());
        view.setGroupBy(QStringLiteral("type"));
        QVERIFY(!details->uniformRowHeights());
        view.setGroupBy(QStringLiteral("none"));
        QVERIFY(details->uniformRowHeights());
    }

    void ratingColumnShowsMetadataAndKeepsSelectionUrls()
    {
        const QString directory = m_root.filePath(QStringLiteral("a"));
        QVERIFY(FolderMetadata::setRating(directory, QStringLiteral("photo.jpg"), 5));
        QVERIFY(FolderMetadata::setRating(directory, QStringLiteral("notes.txt"), 2));
        FolderMetadata::Format format;
        format.view = QStringLiteral("list");
        format.columns = {QStringLiteral("rating")};
        format.sortKey = QStringLiteral("rating");
        format.sortAscending = false;
        format.group = QStringLiteral("none");
        QVERIFY(FolderMetadata::setFormat(directory, format));

        FolderView view;
        view.setUrl(m_a);
        QTRY_COMPARE(view.itemCount(), 3);
        auto *details = view.findChild<QTreeView *>();
        QVERIFY(details);
        QVERIFY(!details->isColumnHidden(KDirModel::Group));
        QCOMPARE(details->model()->headerData(KDirModel::Group, Qt::Horizontal).toString(), QStringLiteral("Rating"));

        int photoRow = -1;
        for (int row = 0; row < details->model()->rowCount(); ++row) {
            if (details->model()->index(row, KDirModel::Name).data().toString() == QLatin1String("photo.jpg")) {
                photoRow = row;
                break;
            }
        }
        int notesRow = -1;
        for (int row = 0; row < details->model()->rowCount(); ++row) {
            if (details->model()->index(row, KDirModel::Name).data().toString() == QLatin1String("notes.txt")) {
                notesRow = row;
                break;
            }
        }
        QVERIFY(photoRow >= 0);
        QVERIFY(notesRow >= 0);
        QVERIFY(photoRow < notesRow);
        QCOMPARE(details->model()->index(photoRow, KDirModel::Group).data().toInt(), 5);
        const QUrl photoUrl = QUrl::fromLocalFile(QDir(directory).filePath(QStringLiteral("photo.jpg")));
        view.selectUrls({photoUrl});
        QCOMPARE(view.selectedItems().size(), 1);
        QCOMPARE(view.selectedItems().first().url(), photoUrl);
    }

    void groupingKeepsExtensionCategoriesTogether()
    {
        const QString path = m_root.filePath(QStringLiteral("grouped"));
        QVERIFY(QDir().mkpath(path));
        for (const QString &name : {QStringLiteral("alpha.txt"), QStringLiteral("beta.txt"), QStringLiteral("photo.jpg")}) {
            QFile file(QDir(path).filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        FolderMetadata::Format format;
        format.view = QStringLiteral("list");
        format.columns = {QStringLiteral("type")};
        format.sortKey = QStringLiteral("name");
        format.sortAscending = true;
        format.group = QStringLiteral("ext");
        QVERIFY(FolderMetadata::setFormat(path, format));

        FolderView view;
        view.setUrl(QUrl::fromLocalFile(path));
        QTRY_COMPARE(view.itemCount(), 3);
        const QAbstractItemModel *model = view.currentView()->model();
        QCOMPARE(model->index(0, 0).data().toString(), QStringLiteral("photo.jpg"));
        QCOMPARE(model->index(1, 0).data().toString(), QStringLiteral("alpha.txt"));
        QCOMPARE(model->index(2, 0).data().toString(), QStringLiteral("beta.txt"));

        view.setViewMode(FolderView::ViewMode::Icons);
        auto *icons = qobject_cast<KCategorizedView *>(view.currentView());
        QVERIFY(icons);
        QVERIFY(icons->categoryDrawer());
        auto *categorizedModel = qobject_cast<KCategorizedSortFilterProxyModel *>(icons->model());
        QVERIFY(categorizedModel && categorizedModel->isCategorizedModel());
        QStringList categories;
        for (int row = 0; row < icons->model()->rowCount(); ++row) {
            categories.append(icons->model()->index(row, 0).data(KCategorizedSortFilterProxyModel::CategoryDisplayRole).toString());
        }
        QCOMPARE(categories, QStringList({QStringLiteral("JPG"), QStringLiteral("TXT"), QStringLiteral("TXT")}));
    }
};

QTEST_MAIN(FilterTest)

#include "filtertest.moc"
