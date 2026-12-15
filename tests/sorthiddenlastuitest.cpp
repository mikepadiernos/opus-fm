// SPDX-License-Identifier: GPL-3.0-or-later

#include "foldermetadata.h"
#include "folderview.h"
#include "hiddenfolders.h"
#include "pane.h"
#include "settings.h"
#include "tabcolors.h"

#include <KDirModel>
#include <KFilePlacesModel>
#include <KSharedConfig>

#include <QAbstractItemView>
#include <QAction>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

class SortHiddenLastUiTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir *m_dir = nullptr;
    QString m_root;

    QUrl rootUrl() const
    {
        return QUrl::fromLocalFile(m_root);
    }

    /// The listed names in view order, leaving out the folder's own metadata file.
    static QStringList names(const FolderView &view)
    {
        QStringList result;
        const QAbstractItemModel *model = view.currentView()->model();
        for (int row = 0; row < model->rowCount(); ++row) {
            const QString name = model->index(row, 0).data().toString();
            if (name != QLatin1String(".mfm.json")) {
                result.append(name);
            }
        }
        return result;
    }

    void openView(FolderView &view)
    {
        view.setUrl(rootUrl());
        QTRY_VERIFY(!view.isLoading());
        // A folder format leaves showing hidden files to the pane.
        view.setShowHiddenFiles(true);
        QTRY_VERIFY2(names(view).size() == 6, qPrintable(names(view).join(QLatin1Char(','))));
    }

    static FolderMetadata::Format savedFormat(const QString &folder)
    {
        FolderMetadata::Format format;
        FolderMetadata::format(FolderMetadata::read(folder), &format);
        return format;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        Settings::self()->setDefaults();
        // Listing a folder without a format applies this setting.
        Settings::setShowHiddenFiles(true);
        Settings::self()->save();
        HiddenFolders::instance()->clear();
        m_dir = new QTemporaryDir;
        QVERIFY(m_dir->isValid());
        m_root = QDir(m_dir->path()).canonicalPath();
        QDir root(m_root);
        for (const QString &folder : {QStringLiteral("beta"), QStringLiteral(".alpha"), QStringLiteral("flagged")}) {
            QVERIFY(root.mkdir(folder));
        }
        QVERIFY(FolderMetadata::setHidden(root.filePath(QStringLiteral("flagged")), true));
        for (const QString &file : {QStringLiteral("a.txt"), QStringLiteral(".b.txt"), QStringLiteral("c.txt")}) {
            QFile out(root.filePath(file));
            QVERIFY(out.open(QIODevice::WriteOnly));
            out.write("text\n");
        }
    }

    void cleanup()
    {
        delete m_dir;
        m_dir = nullptr;
    }

    void listsHiddenItemsLastWithFoldersFirstInEachPart()
    {
        FolderView view;
        openView(view);
        QVERIFY(!view.sortHiddenLast());
        // Without the option hidden folders stay among the folders.
        QVERIFY(names(view).indexOf(QStringLiteral(".alpha")) < names(view).indexOf(QStringLiteral("a.txt")));

        view.setSortHiddenLast(true);
        QTRY_COMPARE(names(view),
                     QStringList({QStringLiteral("beta"),
                                  QStringLiteral("a.txt"),
                                  QStringLiteral("c.txt"),
                                  QStringLiteral(".alpha"),
                                  QStringLiteral("flagged"),
                                  QStringLiteral(".b.txt")}));

        view.setSorting(KDirModel::Name, Qt::DescendingOrder);
        QTRY_COMPARE(names(view),
                     QStringList({QStringLiteral("beta"),
                                  QStringLiteral("c.txt"),
                                  QStringLiteral("a.txt"),
                                  QStringLiteral("flagged"),
                                  QStringLiteral(".alpha"),
                                  QStringLiteral(".b.txt")}));

        view.setSorting(KDirModel::Name, Qt::AscendingOrder);
        view.setSortFoldersFirst(false);
        QTRY_COMPARE(names(view),
                     QStringList({QStringLiteral("a.txt"),
                                  QStringLiteral("beta"),
                                  QStringLiteral("c.txt"),
                                  QStringLiteral(".alpha"),
                                  QStringLiteral(".b.txt"),
                                  QStringLiteral("flagged")}));
    }

    void keepsHiddenItemsLastWhenSortedBySize()
    {
        FolderView view;
        openView(view);
        view.setSortHiddenLast(true);
        view.setSorting(KDirModel::Size, Qt::AscendingOrder);
        const QStringList hidden{QStringLiteral(".alpha"), QStringLiteral("flagged"), QStringLiteral(".b.txt")};
        QTRY_VERIFY(!hidden.contains(names(view).at(0)) && !hidden.contains(names(view).at(1)) && !hidden.contains(names(view).at(2)));
        QCOMPARE(names(view).first(), QStringLiteral("beta"));
        QCOMPARE(names(view).last(), QStringLiteral(".b.txt"));
    }

    void keepsHiddenItemsLastWithinEachGroup()
    {
        FolderView view;
        openView(view);
        view.setGroupBy(QStringLiteral("type"));
        view.setSortHiddenLast(true);
        QTRY_COMPARE(names(view),
                     QStringList({QStringLiteral("beta"),
                                  QStringLiteral(".alpha"),
                                  QStringLiteral("flagged"),
                                  QStringLiteral("a.txt"),
                                  QStringLiteral("c.txt"),
                                  QStringLiteral(".b.txt")}));
    }

    void remembersTheChoiceInTheFolderFormat()
    {
        {
            FolderView view;
            openView(view);
            view.setSortHiddenLast(true);
        }
        FolderMetadata::Format format = savedFormat(m_root);
        QVERIFY(format.hasHiddenLast);
        QVERIFY(format.hiddenLast);

        FolderView reopened;
        openView(reopened);
        QVERIFY(reopened.sortHiddenLast());
        QCOMPARE(names(reopened).last(), QStringLiteral(".b.txt"));

        reopened.setSortHiddenLast(false);
        format = savedFormat(m_root);
        QVERIFY(format.hasHiddenLast);
        QVERIFY(!format.hiddenLast);
    }

    void followsTheSettingUnlessTheFormatSetsIt()
    {
        Settings::setHiddenLast(true);
        FolderView view;
        openView(view);
        QVERIFY(view.sortHiddenLast());
        QVERIFY(!QFile::exists(m_root + QStringLiteral("/.mfm.json")));

        Settings::setHiddenLast(false);
        view.reloadSortHiddenLast();
        QVERIFY(!view.sortHiddenLast());

        view.setSortHiddenLast(true);
        Settings::setHiddenLast(false);
        view.reloadSortHiddenLast();
        QVERIFY(view.sortHiddenLast());
        view.reload();
        QTRY_COMPARE(names(view).size(), 6);
        QCOMPARE(names(view).last(), QStringLiteral(".b.txt"));
        QVERIFY(view.sortHiddenLast());
    }

    void keepsTheChoiceWhereNoFormatIsSaved()
    {
        FolderView view;
        openView(view);
        view.setFlat(true);
        QTRY_VERIFY(!view.isLoading());
        view.setSortHiddenLast(true);
        QVERIFY(!QFile::exists(m_root + QStringLiteral("/.mfm.json")));
        // Applying Preferences keeps the choice for this listing.
        view.reloadSortHiddenLast();
        QVERIFY(view.sortHiddenLast());
    }

    void paneSortMenuTogglesAndFollowsTheView()
    {
        KFilePlacesModel places;
        TabColors colors(KSharedConfig::openConfig()->group(QStringLiteral("SortHiddenLastTabColors")));
        Pane pane(&places, &colors);
        auto *action = pane.findChild<QAction *>(QStringLiteral("paneSortHiddenLast"));
        QVERIFY(action);
        QVERIFY(action->isCheckable());
        QVERIFY(!action->isChecked());
        pane.view()->setUrl(rootUrl());
        QTRY_COMPARE(names(*pane.view()).size(), 6);

        action->trigger();
        QVERIFY(pane.view()->sortHiddenLast());
        QTRY_COMPARE(names(*pane.view()).last(), QStringLiteral(".b.txt"));

        pane.view()->setSortHiddenLast(false);
        QVERIFY(!action->isChecked());
    }
};

QTEST_MAIN(SortHiddenLastUiTest)

#include "sorthiddenlastuitest.moc"
