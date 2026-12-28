// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadswindow.h"
#include "adddownloaddialog.h"
#include "downloadsettings.h"
#include "downloadswindow.h"
#include "mainwindow.h"
#include "pane.h"
#include "settings.h"
#include "settingsdialog.h"

#include <KActionCollection>
#include <KFilePlacesModel>
#include <KFilePlacesView>
#include <KSharedConfig>
#include <KUrlRequester>

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTabWidget>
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

    void preferencesConfigureDownloads()
    {
        MainWindow window;
        SettingsDialog dialog(qobject_cast<KFilePlacesModel *>(window.findChild<KFilePlacesView *>()->model()), &window);
        auto *concurrency = dialog.findChild<QSpinBox *>(u"kcfg_DownloadConcurrency"_s);
        auto *folder = dialog.findChild<KUrlRequester *>(u"kcfg_DownloadFolder"_s);
        auto *categories = dialog.findChild<QCheckBox *>(u"kcfg_DownloadCategoryFolders"_s);
        QVERIFY(concurrency && folder && categories);
        QCOMPARE(concurrency->value(), DownloadSettings::defaultConcurrency);
        QCOMPARE(concurrency->maximum(), DownloadSettings::maximumConcurrency);
        QVERIFY(!folder->placeholderText().isEmpty());
        // The options are the last tab of Tools.
        QString tabTitle;
        for (const QWidget *ancestor = concurrency->parentWidget(); ancestor && tabTitle.isEmpty(); ancestor = ancestor->parentWidget()) {
            if (const auto *tabs = qobject_cast<const QTabWidget *>(ancestor)) {
                for (int i = 0; i < tabs->count(); ++i) {
                    if (tabs->widget(i)->isAncestorOf(concurrency)) {
                        tabTitle = tabs->tabText(i);
                    }
                }
            }
        }
        QCOMPARE(tabTitle, u"Downloads"_s);

        concurrency->setValue(7);
        folder->setUrl(QUrl::fromLocalFile(m_dir.path()));
        categories->setChecked(true);
        dialog.button(QDialogButtonBox::Apply)->click();
        QCOMPARE(Settings::downloadConcurrency(), 7);
        QCOMPARE(Settings::downloadFolder().adjusted(QUrl::StripTrailingSlash), QUrl::fromLocalFile(m_dir.path()));
        QVERIFY(Settings::downloadCategoryFolders());

        // The list and the Downloads window follow at once.
        DownloadsWindow *downloads = DownloadsWindow::shared();
        QCOMPARE(DownloadsWindow::sharedManager()->concurrency(), 7);
        auto *windowConcurrency = downloads->findChild<QSpinBox *>(u"downloadsConcurrency"_s);
        QCOMPARE(windowConcurrency->value(), 7);
        AddDownloadDialog *add = downloads->showAndAdd(u"https://example.com/x.zip"_s);
        QCOMPARE(add->folder().adjusted(QUrl::StripTrailingSlash), QUrl::fromLocalFile(m_dir.path()));
        QVERIFY(add->findChild<QCheckBox *>(u"addDownloadCategoryFolders"_s)->isChecked());
        add->reject();
        downloads->hide();

        // The window's spin box changes the same setting, and Preferences shows it.
        windowConcurrency->setValue(2);
        QCOMPARE(Settings::downloadConcurrency(), 2);
        QCOMPARE(DownloadsWindow::sharedManager()->concurrency(), 2);
        SettingsDialog reopened(qobject_cast<KFilePlacesModel *>(window.findChild<KFilePlacesView *>()->model()), &window);
        QCOMPARE(reopened.findChild<QSpinBox *>(u"kcfg_DownloadConcurrency"_s)->value(), 2);

        Settings::self()->setDefaults();
        Settings::self()->save();
    }

private:
    QTemporaryDir m_dir;
};

QTEST_MAIN(DownloadsWindowTest)

#include "downloadswindowtest.moc"
