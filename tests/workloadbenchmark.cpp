// SPDX-License-Identifier: GPL-3.0-or-later

// Realistic-workload measurements for M32.01 (#807). They are opt-in: set
// OPUSFM_WORKLOADS=1 to run them, and optionally OPUSFM_WORKLOAD_SCALE to
// multiply the item counts. Results are reported, not compared with
// hardware-dependent thresholds; the functional checks still fail the test.
// See docs/acceptance/workloads.md.

#include "cloudsyncrunner.h"
#include "combinedpanel.h"
#include "foldermetadata.h"
#include "foldertree.h"
#include "folderview.h"
#include "livesearch.h"
#include "mainwindow.h"
#include "pane.h"
#include "selectionquery.h"
#include "settings.h"
#include "settingsdialog.h"
#include "tabmodel.h"

#include <KActionCollection>
#include <KDirLister>
#include <KDirModel>
#include <KFileItem>
#include <KFilePlacesModel>
#include <KProtocolInfo>
#include <KSharedConfig>

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QImage>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QTreeView>

using namespace Qt::StringLiterals;

namespace
{
int scaled(int count)
{
    bool ok = false;
    const double scale = qEnvironmentVariable("OPUSFM_WORKLOAD_SCALE").toDouble(&ok);
    return ok && scale > 0 ? qMax(1, int(count * scale)) : count;
}

/// The resident set size in KiB, from /proc on Linux.
qint64 residentKiB()
{
    QFile status(u"/proc/self/status"_s);
    if (!status.open(QIODevice::ReadOnly)) {
        return -1;
    }
    const QList<QByteArray> lines = status.readAll().split('\n');
    for (const QByteArray &line : lines) {
        if (line.startsWith("VmRSS:")) {
            return line.mid(6).trimmed().split(' ').first().toLongLong();
        }
    }
    return -1;
}

/// Measures the longest gap between event-loop iterations, which is how long
/// the window could not respond to input.
class StallMeter
{
public:
    StallMeter()
    {
        m_timer.setInterval(5);
        QObject::connect(&m_timer, &QTimer::timeout, [this] {
            const qint64 now = m_clock.elapsed();
            m_max = qMax(m_max, now - m_last);
            m_last = now;
        });
        m_clock.start();
        m_timer.start();
    }
    qint64 maxStallMs()
    {
        // Count a stall still in progress.
        return qMax(m_max, m_clock.elapsed() - m_last);
    }

private:
    QElapsedTimer m_clock;
    QTimer m_timer;
    qint64 m_last = 0;
    qint64 m_max = 0;
};

void makeFiles(const QString &folder, int count, const QString &pattern = u"file%1.txt"_s)
{
    QDir().mkpath(folder);
    for (int i = 0; i < count; ++i) {
        QFile file(folder + u'/' + pattern.arg(i, 6, 10, QLatin1Char('0')));
        if (file.open(QIODevice::WriteOnly)) {
            file.write("x");
        }
    }
}
}

class WorkloadBenchmark : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        if (qEnvironmentVariableIntValue("OPUSFM_WORKLOADS") != 1) {
            QSKIP("Set OPUSFM_WORKLOADS=1 to run the workload measurements.");
        }
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        Settings::self()->setDefaults();
        Settings::setStartupMode(Settings::EnumStartupMode::RestoreSession);
        Settings::setConfirmClosingMultipleTabs(false);
        Settings::self()->save();
        KSharedConfig::openStateConfig()->deleteGroup(u"Session"_s);
        QDir().mkpath(m_root.filePath(u"start"_s));
    }

    void cleanupTestCase()
    {
        if (m_rows.isEmpty()) {
            return;
        }
        QString table = u"\n| Workload | Measure | Value |\n| --- | --- | --- |\n"_s;
        for (const QString &row : std::as_const(m_rows)) {
            table += row + u'\n';
        }
        qInfo().noquote() << table;
        const QString out = qEnvironmentVariable("OPUSFM_WORKLOADS_OUT");
        if (!out.isEmpty()) {
            QFile file(out);
            if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                file.write(table.toUtf8());
            }
        }
    }

    void windowAndSettingsReadiness()
    {
        const qint64 before = residentKiB();
        QElapsedTimer clock;
        clock.start();
        auto window = std::make_unique<MainWindow>();
        window->openUrls({QUrl::fromLocalFile(m_root.filePath(u"start"_s))});
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window.get()));
        const qint64 shown = clock.elapsed();
        QTRY_VERIFY(!window->activePane()->view()->isLoading());
        record(u"Window (warm, in process)"_s, u"construct and show"_s, ms(shown));
        record(u"Window (warm, in process)"_s, u"first folder listed"_s, ms(clock.elapsed()));
        record(u"Window (warm, in process)"_s, u"resident memory added"_s, kib(residentKiB() - before));

        KFilePlacesModel places;
        clock.restart();
        auto dialog = std::make_unique<SettingsDialog>(&places, nullptr);
        dialog->show();
        QVERIFY(QTest::qWaitForWindowExposed(dialog.get()));
        record(u"Preferences"_s, u"construct and show"_s, ms(clock.elapsed()));
    }

    void largeFolder()
    {
        const int count = scaled(20000);
        const QString folder = m_root.filePath(u"large"_s);
        makeFiles(folder, count);
        const QString name = QString::number(count) + u" files"_s;
        QElapsedTimer clock;
        {
            // Baselines: KIO's own model, then a folder view outside the window.
            KDirModel model;
            QSignalSpy completed(model.dirLister(), qOverload<>(&KCoreDirLister::completed));
            clock.start();
            model.dirLister()->openUrl(QUrl::fromLocalFile(folder));
            QVERIFY(completed.wait(120000));
            record(name, u"baseline: KDirModel alone"_s, ms(clock.elapsed()));
            FolderView view;
            view.resize(800, 600);
            view.show();
            QSignalSpy viewReady(&view, &FolderView::listingReady);
            clock.restart();
            view.setUrl(QUrl::fromLocalFile(folder));
            QVERIFY(viewReady.wait(120000));
            QTRY_COMPARE_WITH_TIMEOUT(view.itemCount(), count, 120000);
            record(name, u"baseline: FolderView alone, all items"_s, ms(clock.elapsed()));
        }

        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"start"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        Pane *pane = window.activePane();
        QTRY_VERIFY(!pane->view()->isLoading());

        const qint64 before = residentKiB();
        StallMeter stalls;
        clock.restart();
        QSignalSpy ready(pane->view(), &FolderView::listingReady);
        pane->setUrl(QUrl::fromLocalFile(folder));
        QVERIFY(ready.wait(120000));
        record(name, u"window pane: listing ready"_s, ms(clock.elapsed()));
        QTRY_COMPARE_WITH_TIMEOUT(pane->view()->itemCount(), count, 60000);
        record(name, u"window pane: all items shown"_s, ms(clock.elapsed()));
        record(name, u"longest window stall while listing"_s, ms(stalls.maxStallMs()));
        record(name, u"resident memory added"_s, kib(residentKiB() - before));

        clock.restart();
        pane->view()->setNameFilter(NameFilter(u"*file00012*"_s));
        QTRY_VERIFY(pane->view()->itemCount() < count);
        record(name, u"apply a name filter"_s, ms(clock.elapsed()));
        pane->view()->setNameFilter(NameFilter());

        const QList<std::pair<FolderView::ViewMode, QString>> modes{
            {FolderView::ViewMode::Icons, u"Icons"_s},
            {FolderView::ViewMode::Compact, u"Compact"_s},
            {FolderView::ViewMode::Cards, u"Cards"_s},
            {FolderView::ViewMode::Details, u"Details"_s},
        };
        for (const auto &[mode, label] : modes) {
            StallMeter switchStalls;
            clock.restart();
            pane->view()->setViewMode(mode);
            QCoreApplication::processEvents();
            record(name, u"switch to the "_s + label + u" view"_s, ms(clock.elapsed()));
            // Layout may continue in batches; the window must stay responsive meanwhile.
            QTest::qWait(2000);
            record(name, u"longest stall switching to the "_s + label + u" view"_s, ms(switchStalls.maxStallMs()));
        }
        clock.restart();
        pane->view()->setSorting(KDirModel::Size, Qt::DescendingOrder);
        QCoreApplication::processEvents();
        record(name, u"sort by size"_s, ms(clock.elapsed()));

        // Grouped details views keep per-row heights for their group headers.
        {
            StallMeter groupStalls;
            clock.restart();
            pane->view()->setGroupBy(u"type"_s);
            QCoreApplication::processEvents();
            record(name, u"group the details view by type"_s, ms(clock.elapsed()));
            QTest::qWait(1000);
            record(name, u"longest stall grouping by type"_s, ms(groupStalls.maxStallMs()));
            pane->view()->setGroupBy(u"none"_s);
            QCoreApplication::processEvents();
        }

        // Each selection change updates the window's actions synchronously.
        pane->view()->setViewMode(FolderView::ViewMode::Details);
        QCoreApplication::processEvents();
        QAbstractItemView *itemView = pane->view()->currentView();
        itemView->setFocus();
        itemView->setCurrentIndex(itemView->model()->index(0, 0));
        const int steps = 200;
        clock.restart();
        for (int i = 0; i < steps; ++i) {
            QTest::keyClick(itemView, Qt::Key_Down);
        }
        QCoreApplication::processEvents();
        record(name, QString::number(steps) + u" selection moves"_s, ms(clock.elapsed()));
        clock.restart();
        pane->view()->selectAll();
        QCoreApplication::processEvents();
        record(name, u"select all"_s, ms(clock.elapsed()));
    }

    void coldWindowListing()
    {
        // The large folder listed for the first time inside the window, with
        // no earlier listing in KIO's cache.
        const int count = scaled(20000);
        const QString folder = m_root.filePath(u"cold"_s);
        makeFiles(folder, count);
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"start"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        Pane *pane = window.activePane();
        QTRY_VERIFY(!pane->view()->isLoading());
        StallMeter stalls;
        QElapsedTimer clock;
        clock.start();
        pane->setUrl(QUrl::fromLocalFile(folder));
        QTRY_COMPARE_WITH_TIMEOUT(pane->view()->itemCount(), count, 120000);
        const QString name = QString::number(count) + u" files, first listing"_s;
        record(name, u"window pane: all items shown"_s, ms(clock.elapsed()));
        record(name, u"longest window stall"_s, ms(stalls.maxStallMs()));
    }

    void deepFolder()
    {
        const int depth = scaled(64);
        QString path = m_root.filePath(u"deep"_s);
        for (int i = 0; i < depth; ++i) {
            path += u"/level"_s + QString::number(i);
        }
        QVERIFY(QDir().mkpath(path));
        const QUrl deepest = QUrl::fromLocalFile(path);
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"start"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTRY_VERIFY(!window.activePane()->view()->isLoading());
        const auto trees = window.findChild<CombinedPanel *>()->folderTree()->findChildren<QTreeView *>();
        QVERIFY(trees.size() >= 2);

        StallMeter stalls;
        QElapsedTimer clock;
        clock.start();
        window.activePane()->setUrl(deepest);
        QTRY_VERIFY(!window.activePane()->view()->isLoading());
        const QString name = QString::number(depth) + u" nested folders"_s;
        record(name, u"open the deepest folder"_s, ms(clock.elapsed()));
        // The temporary folder is below Root, so the Root tree reveals it.
        QTRY_COMPARE_WITH_TIMEOUT(trees.at(1)->currentIndex().data(KDirModel::FileItemRole).value<KFileItem>().url(), deepest, 60000);
        record(name, u"folder tree reveals it"_s, ms(clock.elapsed()));
        record(name, u"longest window stall"_s, ms(stalls.maxStallMs()));
    }

    void folderWithMetadata()
    {
        // Pins, labels and ratings in the folder's .mfm.json take part in
        // every sort comparison and filtered row.
        const int count = scaled(20000);
        const QString folder = m_root.filePath(u"metadata"_s);
        makeFiles(folder, count);
        for (int i = 0; i < 20; ++i) {
            const QString file = u"file%1.txt"_s.arg(i * 997 % count, 6, 10, QLatin1Char('0'));
            QVERIFY(FolderMetadata::togglePin(folder, file));
            QVERIFY(FolderMetadata::setLabel(folder, file, i % 2 ? u"red"_s : u"blue"_s));
            QVERIFY(FolderMetadata::setRating(folder, file, 1 + i % 5));
        }
        FolderView view;
        view.setPreviewsEnabled(false);
        view.resize(800, 600);
        view.show();
        QSignalSpy ready(&view, &FolderView::listingReady);
        view.setUrl(QUrl::fromLocalFile(folder));
        QVERIFY(ready.wait(120000));
        QTRY_COMPARE_WITH_TIMEOUT(view.itemCount(), count, 120000);
        const QString name = QString::number(count) + u" files with metadata"_s;
        QElapsedTimer clock;
        clock.start();
        view.setSorting(KDirModel::Name, Qt::DescendingOrder);
        QCoreApplication::processEvents();
        record(name, u"sort by name"_s, ms(clock.elapsed()));
        clock.restart();
        view.setNameFilter(NameFilter(u"#red"_s));
        QTRY_COMPARE(view.itemCount(), 10);
        record(name, u"filter by label"_s, ms(clock.elapsed()));
        clock.restart();
        view.setNameFilter(NameFilter(u"*3"_s));
        QTRY_VERIFY(view.itemCount() > 0 && view.itemCount() < 20);
        record(name, u"filter by rating"_s, ms(clock.elapsed()));

        // Select by Query collects the listed paths on the GUI thread and reads
        // each file's embedded metadata off it.
        view.setNameFilter(NameFilter());
        QTRY_COMPARE(view.itemCount(), count);
        QStringList candidates;
        QString error;
        clock.restart();
        QCOMPARE(view.selectionQueryCandidates(&candidates, &error), int(view.itemCount()));
        record(name, u"Select by Query: collect paths (GUI thread)"_s, ms(clock.elapsed()));
        clock.restart();
        const SelectionQuery::Result matched = SelectionQuery::match(SearchQuery::Query::parse(u"meta:canon"_s), candidates, {}, {}, {});
        QVERIFY2(matched.error.isEmpty(), qPrintable(matched.error));
        record(name, u"Select by Query: meta: criterion (worker thread)"_s, ms(clock.elapsed()));

        // Each subfolder's own metadata may hide it, so a first listing reads
        // one metadata file per subfolder.
        const int folders = scaled(5000);
        const QString parent = m_root.filePath(u"subfolders"_s);
        for (int i = 0; i < folders; ++i) {
            QVERIFY(QDir().mkpath(parent + u"/folder"_s + QString::number(i)));
        }
        QVERIFY(FolderMetadata::setHidden(parent + u"/folder7"_s, true));
        FolderView folderView;
        folderView.setPreviewsEnabled(false);
        folderView.resize(800, 600);
        folderView.show();
        StallMeter stalls;
        clock.restart();
        folderView.setUrl(QUrl::fromLocalFile(parent));
        QTRY_COMPARE_WITH_TIMEOUT(folderView.itemCount(), folders - 1, 120000);
        const QString subfolders = QString::number(folders) + u" subfolders"_s;
        record(subfolders, u"all shown, one hidden by its metadata"_s, ms(clock.elapsed()));
        record(subfolders, u"longest stall"_s, ms(stalls.maxStallMs()));
    }

    void manyTabs()
    {
        const int tabs = scaled(40);
        for (int i = 0; i < tabs; ++i) {
            makeFiles(m_root.filePath(u"tabs/t%1"_s.arg(i)), 200);
        }
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"start"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        Pane *pane = window.activePane();
        QTRY_VERIFY(!pane->view()->isLoading());

        const int tabsBefore = pane->tabs()->count();
        const qint64 before = residentKiB();
        StallMeter stalls;
        QElapsedTimer clock;
        clock.start();
        for (int i = 0; i < tabs; ++i) {
            pane->openInNewTab(QUrl::fromLocalFile(m_root.filePath(u"tabs/t%1"_s.arg(i))), true);
        }
        QCOMPARE(pane->tabs()->count(), tabs + tabsBefore);
        QTRY_VERIFY_WITH_TIMEOUT(!pane->view()->isLoading(), 60000);
        const QString name = QString::number(tabs) + u" tabs of 200 files"_s;
        record(name, u"open and list"_s, ms(clock.elapsed()));
        record(name, u"longest window stall"_s, ms(stalls.maxStallMs()));
        record(name, u"resident memory added"_s, kib(residentKiB() - before));

        clock.restart();
        for (int i = 0; i < tabs; ++i) {
            pane->tabs()->setCurrentIndex(i % pane->tabs()->count());
        }
        QCoreApplication::processEvents();
        record(name, u"switch through every tab"_s, ms(clock.elapsed()));
    }

    void thumbnailHeavyFolder()
    {
        const int count = scaled(600);
        const QString folder = m_root.filePath(u"images"_s);
        QDir().mkpath(folder);
        QImage image(256, 256, QImage::Format_RGB32);
        for (int i = 0; i < count; ++i) {
            image.fill(QColor::fromHsv(i % 360, 200, 200));
            QVERIFY(image.save(folder + u"/image%1.png"_s.arg(i, 4, 10, QLatin1Char('0'))));
        }
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(folder)});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        Pane *pane = window.activePane();
        QTRY_VERIFY(!pane->view()->isLoading());
        pane->view()->setViewMode(FolderView::ViewMode::Icons);

        const qint64 before = residentKiB();
        StallMeter stalls;
        pane->view()->setPreviewsEnabled(true);
        QTest::qWait(5000);
        const QString name = QString::number(count) + u" images, Icons view"_s;
        record(name, u"previews shown"_s, pane->view()->previewsShown() ? u"yes"_s : u"no"_s);
        record(name, u"longest window stall in 5 s of previews"_s, ms(stalls.maxStallMs()));
        record(name, u"resident memory added after 5 s"_s, kib(residentKiB() - before));
    }

    void unreachableAndHungRemotes()
    {
        if (!KProtocolInfo::isKnownProtocol(u"webdav"_s)) {
            QSKIP("The webdav KIO worker is not installed.");
        }
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"start"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        Pane *pane = window.activePane();
        QTRY_VERIFY(!pane->view()->isLoading());

        // A refused connection, as when a server is down.
        QTcpServer closed;
        QVERIFY(closed.listen(QHostAddress::LocalHost));
        const quint16 closedPort = closed.serverPort();
        closed.close();
        StallMeter refusedStalls;
        QElapsedTimer clock;
        clock.start();
        QSignalSpy failed(pane->view(), &FolderView::listingFailed);
        pane->setUrl(QUrl(u"webdav://127.0.0.1:%1/"_s.arg(closedPort)));
        QVERIFY(failed.wait(60000));
        record(u"Unreachable WebDAV server"_s, u"time to report the failure"_s, ms(clock.elapsed()));
        record(u"Unreachable WebDAV server"_s, u"longest window stall"_s, ms(refusedStalls.maxStallMs()));

        // A server that accepts the connection and never answers.
        QTcpServer hung;
        QList<QTcpSocket *> held;
        QObject::connect(&hung, &QTcpServer::newConnection, [&hung, &held] {
            while (QTcpSocket *socket = hung.nextPendingConnection()) {
                held.append(socket);
            }
        });
        QVERIFY(hung.listen(QHostAddress::LocalHost));
        StallMeter hungStalls;
        pane->setUrl(QUrl(u"webdav://127.0.0.1:%1/"_s.arg(hung.serverPort())));
        QTRY_VERIFY(!held.isEmpty());
        QTest::qWait(2000);
        QVERIFY(pane->view()->isLoading());
        clock.restart();
        pane->setUrl(QUrl::fromLocalFile(m_root.filePath(u"start"_s)));
        QTRY_VERIFY_WITH_TIMEOUT(!pane->view()->isLoading(), 30000);
        record(u"Unanswering WebDAV server"_s, u"navigate away to a local folder"_s, ms(clock.elapsed()));
        record(u"Unanswering WebDAV server"_s, u"longest window stall"_s, ms(hungStalls.maxStallMs()));
    }

    void longTransfer()
    {
        const qint64 megabytes = scaled(256);
        const QString source = m_root.filePath(u"transfer/source.bin"_s);
        QDir().mkpath(m_root.filePath(u"transfer/target"_s));
        {
            QFile file(source);
            QVERIFY(file.open(QIODevice::WriteOnly));
            const QByteArray chunk(1024 * 1024, 'x');
            for (qint64 i = 0; i < megabytes; ++i) {
                file.write(chunk);
            }
        }
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"transfer"_s)), QUrl::fromLocalFile(m_root.filePath(u"transfer/target"_s))});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTRY_VERIFY(!window.activePane()->view()->isLoading());

        StallMeter stalls;
        QElapsedTimer clock;
        clock.start();
        window.activePane()->view()->selectUrls({QUrl::fromLocalFile(source)});
        window.actionCollection()->action(u"copy_to_other_pane"_s)->trigger();
        const QString target = m_root.filePath(u"transfer/target/source.bin"_s);
        QTRY_VERIFY_WITH_TIMEOUT(QFileInfo(target).size() == megabytes * 1024 * 1024, 300000);
        const QString name = QString::number(megabytes) + u" MB copy to the other pane"_s;
        record(name, u"time to complete"_s, ms(clock.elapsed()));
        record(name, u"longest window stall"_s, ms(stalls.maxStallMs()));
    }

    void nameAndContentSearch()
    {
        const int folders = scaled(100);
        for (int i = 0; i < folders; ++i) {
            makeFiles(m_root.filePath(u"search/f%1"_s.arg(i)), 200);
        }
        QElapsedTimer clock;
        clock.start();
        const LiveSearch::Result byName = LiveSearch::find(m_root.filePath(u"search"_s), u"file000123"_s, LiveSearch::Field::FileName);
        const QString name = QString::number(folders * 200) + u" files in "_s + QString::number(folders) + u" folders"_s;
        QCOMPARE(byName.paths.size(), folders);
        record(name, u"file-name search, no index"_s, ms(clock.elapsed()));
        clock.restart();
        const LiveSearch::Result byContents = LiveSearch::find(m_root.filePath(u"search"_s), u"x"_s, LiveSearch::Field::Contents);
        // Searches stop listing results at 5000 matches.
        QCOMPARE(byContents.paths.size(), qMin(folders * 200, 5000));
        QCOMPARE(byContents.limited, folders * 200 > 5000);
        record(name, u"contents search, no index"_s, ms(clock.elapsed()));
    }

    void cloudSyncPlan()
    {
        const int count = scaled(5000);
        const QString local = m_root.filePath(u"sync/local"_s);
        const QString remote = m_root.filePath(u"sync/remote"_s);
        for (int i = 0; i < 50; ++i) {
            makeFiles(local + u"/d%1"_s.arg(i), count / 50);
        }
        QVERIFY(QDir().mkpath(remote));
        CloudSync::Pair pair;
        pair.id = u"workload"_s;
        pair.localPath = local;
        pair.remote = QUrl::fromLocalFile(remote);
        CloudSync::Runner preview(pair);
        preview.setSnapshotPath(m_root.filePath(u"sync/snapshot.json"_s));
        QSignalSpy previewed(&preview, &CloudSync::Runner::finished);
        StallMeter stalls;
        QElapsedTimer clock;
        clock.start();
        preview.start(CloudSync::Runner::Run::Preview);
        QVERIFY(previewed.wait(300000));
        const QString name = QString::number(count) + u" files, local KIO pair"_s;
        record(name, u"plan the first run (preview)"_s, ms(clock.elapsed()));
        record(name, u"longest window stall while planning"_s, ms(stalls.maxStallMs()));
        QCOMPARE(preview.report().outcome, CloudSync::Report::Outcome::NeedsReview);
        record(name, u"outcome"_s, u"stops for review, as expected"_s);
    }

private:
    static QString ms(qint64 value)
    {
        return QString::number(value) + u" ms"_s;
    }
    static QString kib(qint64 value)
    {
        return QString::number(value / 1024) + u" MiB"_s;
    }
    void record(const QString &workload, const QString &measure, const QString &value)
    {
        qInfo().noquote() << "WORKLOAD" << workload << "|" << measure << "|" << value;
        m_rows.append(u"| "_s + workload + u" | "_s + measure + u" | "_s + value + u" |"_s);
    }

    QTemporaryDir m_root;
    QStringList m_rows;
};

QTEST_MAIN(WorkloadBenchmark)
#include "workloadbenchmark.moc"
