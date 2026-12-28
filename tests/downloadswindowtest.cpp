// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadswindow.h"
#include "adddownloaddialog.h"
#include "mainwindow.h"
#include "pane.h"
#include "settings.h"

#include <KActionCollection>
#include <KSharedConfig>
#include <KUrlRequester>

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTreeView>
#include <QTreeWidget>

using namespace Qt::StringLiterals;
using State = DownloadManager::State;

namespace
{
const QString hash = u"c12fe1c06bba254a9dc9f519b335aa7c1367a88a"_s;

QAction *windowAction(const QWidget &window, const QString &name)
{
    return window.findChild<QAction *>(name, Qt::FindDirectChildrenOnly);
}

QPushButton *acceptButton(const AddDownloadDialog *dialog)
{
    return dialog->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
}
}

class DownloadsWindowTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_dir.isValid());
        Settings::self()->setDefaults();
        Settings::setStartupMode(Settings::EnumStartupMode::RestoreSession);
        Settings::self()->save();
        KSharedConfig::openStateConfig()->deleteGroup(u"Session"_s);
    }

    void addsTheCheckedLinksFromTheDialog()
    {
        auto config = KSharedConfig::openConfig(m_dir.filePath(u"add-state"_s), KConfig::SimpleConfig);
        DownloadManager manager(config);
        QList<QUrl> handedOff;
        manager.setHandOff([&handedOff](const QUrl &url) {
            handedOff.append(url);
            return QString();
        });
        DownloadsWindow window(&manager);
        AddDownloadDialog *dialog =
            window.showAndAdd(u"https://example.com/a.zip\nmagnet:?xt=urn:btih:"_s + hash
                                  + u"\nthunder://QUFodHRwOi8vZXhhbXBsZS5jb20vZmlsZS56aXBaWg==\nnot a link\nhttps://example.com/song.mp3"_s,
                              QUrl::fromLocalFile(m_dir.path()));
        QVERIFY(dialog);
        auto *list = dialog->findChild<QTreeWidget *>(u"addDownloadList"_s);
        QCOMPARE(list->topLevelItemCount(), 4);
        QCOMPARE(list->topLevelItem(2)->text(2), u"http://example.com/file.zip"_s);
        list->topLevelItem(3)->setCheckState(0, Qt::Unchecked);
        dialog->findChild<QCheckBox *>(u"addDownloadStart"_s)->setChecked(false);
        QVERIFY(acceptButton(dialog)->isEnabled());
        dialog->accept();

        QCOMPARE(manager.downloads().size(), 3);
        for (const DownloadManager::Download &download : manager.downloads()) {
            QCOMPARE(download.state, State::Paused);
            QCOMPARE(download.folder, QUrl::fromLocalFile(m_dir.path()));
        }
        QVERIFY(handedOff.isEmpty());
        auto *view = window.findChild<QTreeView *>(u"downloadsView"_s);
        QCOMPARE(view->model()->rowCount(), 3);

        // The category list and the text field filter the rows.
        auto *category = window.findChild<QComboBox *>(u"downloadsCategory"_s);
        category->setCurrentIndex(category->findData(DownloadCategories::id(DownloadCategories::Category::Archive)));
        QCOMPARE(view->model()->rowCount(), 2);
        category->setCurrentIndex(0);
        window.findChild<QLineEdit *>(u"downloadsFilter"_s)->setText(u"magnet"_s);
        QCOMPARE(view->model()->rowCount(), 1);

        // Actions follow the selection: a paused magnet link can be opened again, not paused.
        view->setCurrentIndex(view->model()->index(0, 0));
        QTest::qWait(200);
        QVERIFY(windowAction(window, u"resume_download"_s)->isEnabled());
        QVERIFY(!windowAction(window, u"pause_download"_s)->isEnabled());
        QVERIFY(!windowAction(window, u"open_download"_s)->isEnabled());
        QVERIFY(!windowAction(window, u"reveal_download"_s)->isEnabled());
        windowAction(window, u"resume_download"_s)->trigger();
        QCOMPARE(handedOff, QList<QUrl>({QUrl(u"magnet:?xt=urn:btih:"_s + hash)}));
        QTest::qWait(200);
        QVERIFY(windowAction(window, u"clear_completed_downloads"_s)->isEnabled());
        windowAction(window, u"clear_completed_downloads"_s)->trigger();
        QCOMPARE(manager.downloads().size(), 2);
        window.findChild<QLineEdit *>(u"downloadsFilter"_s)->clear();
        QCOMPARE(view->model()->rowCount(), 2);
        QVERIFY(windowAction(window, u"resume_all_downloads"_s)->isEnabled());
        QVERIFY(!windowAction(window, u"pause_all_downloads"_s)->isEnabled());
    }

    void refusesStreamsForRemoteFolders()
    {
        auto config = KSharedConfig::openConfig(m_dir.filePath(u"stream-state"_s), KConfig::SimpleConfig);
        DownloadManager manager(config);
        DownloadsWindow window(&manager);
        AddDownloadDialog *dialog = window.showAndAdd(u"https://cdn.example/live.m3u8"_s, QUrl(u"sftp://host.example/srv"_s));
        QVERIFY(!acceptButton(dialog)->isEnabled());
        QVERIFY(dialog->findChild<QLabel *>(u"addDownloadStatus"_s)->text().contains(u"local folders"_s));
        QVERIFY(!dialog->findChild<QCheckBox *>(u"addDownloadCategoryFolders"_s)->isEnabled());
        dialog->findChild<KUrlRequester *>(u"addDownloadFolder"_s)->setUrl(QUrl::fromLocalFile(m_dir.path()));
        QVERIFY(acceptButton(dialog)->isEnabled());
        dialog->reject();
    }

    void namesItsControlsForScreenReaders()
    {
        auto config = KSharedConfig::openConfig(m_dir.filePath(u"names-state"_s), KConfig::SimpleConfig);
        DownloadManager manager(config);
        DownloadsWindow window(&manager);
        QVERIFY(!window.findChild<QTreeView *>(u"downloadsView"_s)->accessibleName().isEmpty());
        QVERIFY(!window.findChild<QComboBox *>(u"downloadsCategory"_s)->accessibleName().isEmpty());
        QVERIFY(!window.findChild<QLineEdit *>(u"downloadsFilter"_s)->placeholderText().isEmpty());
        const auto actions = window.findChildren<QAction *>(Qt::FindDirectChildrenOnly);
        for (const QAction *action : actions) {
            QVERIFY2(!action->text().isEmpty() && !action->toolTip().isEmpty(), qPrintable(action->objectName()));
        }
    }

    void opensFromTheFileManagerWindow()
    {
        MainWindow window;
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        window.actionCollection()->action(u"downloads"_s)->trigger();
        DownloadsWindow *downloads = DownloadsWindow::shared();
        QVERIFY(downloads->isVisible());

        window.activePane()->setUrl(QUrl::fromLocalFile(m_dir.path()));
        window.actionCollection()->action(u"add_download"_s)->trigger();
        auto *dialog = downloads->findChild<AddDownloadDialog *>();
        QVERIFY(dialog);
        QCOMPARE(dialog->folder().adjusted(QUrl::StripTrailingSlash), QUrl::fromLocalFile(m_dir.path()));
        dialog->reject();
        downloads->hide();
    }

private:
    QTemporaryDir m_dir;
};

QTEST_MAIN(DownloadsWindowTest)

#include "downloadswindowtest.moc"
