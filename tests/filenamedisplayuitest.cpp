// SPDX-License-Identifier: GPL-3.0-or-later

#include "batchrenamedialog.h"
#include "folderview.h"
#include "listingexport.h"
#include "mainwindow.h"
#include "pane.h"
#include "searchdefaults.h"
#include "searchwidget.h"

#include <KConfigGroup>
#include <KDirModel>
#include <KSharedConfig>

#include <QAbstractItemView>
#include <QFile>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeView>
#include <QTreeWidget>

using namespace Qt::StringLiterals;

class FileNameDisplayUiTest : public QObject
{
    Q_OBJECT

private:
    // A right-to-left override makes this read as "photoexe.jpg".
    const QString m_spoof = u"photo\u202Egpj.exe"_s;
    const QString m_shown = u"photo[U+202E]gpj.exe"_s;

    static bool touch(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::WriteOnly);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void listingShowsMarksAndExplainsThem()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(touch(dir.filePath(m_spoof)));
        QVERIFY(touch(dir.filePath(u"ordinary.txt"_s)));
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(dir.path())});
        window.show();
        FolderView *view = window.activePane()->view();
        QTRY_COMPARE(view->itemCount(), 2);
        QTRY_VERIFY(!view->isLoading());
        view->setViewMode(FolderView::ViewMode::Details);
        view->setSorting(KDirModel::Name, Qt::AscendingOrder);
        auto *details = qobject_cast<QTreeView *>(view->currentView());
        QVERIFY(details);
        QCOMPARE(details->textElideMode(), Qt::ElideMiddle);

        const QAbstractItemModel *model = details->model();
        QStringList shown;
        QModelIndex spoof;
        QModelIndex ordinary;
        for (int row = 0; row < model->rowCount(); ++row) {
            const QModelIndex index = model->index(row, KDirModel::Name);
            shown.append(index.data().toString());
            (index.data(Qt::EditRole).toString() == m_spoof ? spoof : ordinary) = index;
        }
        QVERIFY2(shown.contains(m_shown), qPrintable(shown.join(u", "_s)));
        QVERIFY(shown.contains(u"ordinary.txt"_s));
        QVERIFY(spoof.isValid() && ordinary.isValid());
        const QString tip = spoof.data(Qt::ToolTipRole).toString();
        QVERIFY2(tip.contains(m_shown) && tip.contains(u"text direction"_s), qPrintable(tip));
        QVERIFY(!ordinary.data(Qt::ToolTipRole).toString().contains(u"text direction"_s));

        // Exports keep the real name.
        const ListingExport::Table table = view->listingForExport({KDirModel::Name});
        QStringList exported;
        for (const QStringList &row : table.rows) {
            exported.append(row.constFirst());
        }
        QVERIFY2(exported.contains(m_spoof), qPrintable(exported.join(u", "_s)));
        QVERIFY(!exported.contains(m_shown));
    }

    void batchRenamePreviewShowsMarks()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(m_spoof);
        QVERIFY(touch(path));
        BatchRenameDialog dialog({path});
        dialog.findChild<QLineEdit *>(u"batchRenamePattern"_s)->setText(u"renamed"_s);
        auto *preview = dialog.findChild<QPushButton *>(u"batchRenamePreview"_s);
        auto *results = dialog.findChild<QTreeWidget *>(u"batchRenameResults"_s);
        QVERIFY(preview && results);
        preview->click();
        QTRY_VERIFY(preview->isEnabled());
        QCOMPARE(results->topLevelItemCount(), 1);
        QVERIFY2(results->topLevelItem(0)->text(0).endsWith(m_shown), qPrintable(results->topLevelItem(0)->text(0)));
        QVERIFY(results->topLevelItem(0)->toolTip(0).contains(u"text direction"_s));
        QVERIFY(!results->topLevelItem(0)->toolTip(1).contains(u"text direction"_s));
        QCOMPARE(results->textElideMode(), Qt::ElideMiddle);
    }

    void searchResultsShowMarks()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(touch(dir.filePath(m_spoof)));
        const auto config = KSharedConfig::openConfig(dir.filePath(u"searchrc"_s), KConfig::SimpleConfig);
        auto defaults = config->group(u"Search"_s);
        defaults.writeEntry("DefaultSearchResultPresentation", u"NamesAndFolders"_s);
        QVERIFY(defaults.syncNow());
        SearchWidget search(QUrl::fromLocalFile(dir.path()), nullptr, config);
        auto *results = search.findChild<QTreeWidget *>(u"searchResults"_s);
        auto *start = search.findChild<QPushButton *>(u"searchStart"_s);
        QVERIFY(results && start);
        search.findChild<QLineEdit *>(u"searchQuery"_s)->setText(u"photo"_s);
        start->click();
        QTRY_VERIFY(start->isEnabled());
        QTRY_COMPARE(results->topLevelItemCount(), 1);
        QCOMPARE(results->topLevelItem(0)->text(0), m_shown);
        QVERIFY(results->topLevelItem(0)->toolTip(0).contains(u"text direction"_s));
        QCOMPARE(results->textElideMode(), Qt::ElideMiddle);
    }
};

QTEST_MAIN(FileNameDisplayUiTest)

#include "filenamedisplayuitest.moc"
