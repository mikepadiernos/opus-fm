// SPDX-License-Identifier: GPL-3.0-or-later

#include "chooserdialog.h"
#include "filechooserportal.h"
#include "folderview.h"
#include "settings.h"
#include "yazicolumns.h"

#include <KConfigGroup>
#include <KDirModel>
#include <KSharedConfig>
#include <KUrlNavigator>

#include <QAbstractItemView>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCall>
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QPointer>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QToolButton>

using namespace FileChooser;

class ChooserDialogTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_root;

    QUrl url(const QString &relative = QString()) const
    {
        return QUrl::fromLocalFile(relative.isEmpty() ? m_root.path() : m_root.filePath(relative));
    }

    Request request(Mode mode) const
    {
        Request request;
        request.mode = mode;
        request.currentFolder = url();
        return request;
    }

    static Filter globFilter(const QString &name, const QString &glob)
    {
        return {name, {{0, glob}}};
    }

    static void waitForItems(ChooserDialog &dialog, int count)
    {
        QTRY_VERIFY(!dialog.view()->isLoading());
        QTRY_COMPARE(dialog.view()->itemCount(), count);
    }

    static QVariantMap replyResults(const QDBusMessage &reply)
    {
        return qdbus_cast<QVariantMap>(reply.arguments().at(1).value<QDBusArgument>());
    }

    static void addViewModes()
    {
        QTest::addColumn<QString>("modeAction");
        QTest::newRow("details") << QStringLiteral("fileChooserDetails");
        QTest::newRow("grid") << QStringLiteral("fileChooserGrid");
        QTest::newRow("yazi") << QStringLiteral("fileChooserYazi");
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        QVERIFY(QDir(m_root.path()).mkpath(QStringLiteral("sub")));
        for (const QString &name : {QStringLiteral("a.txt"), QStringLiteral("b.txt"), QStringLiteral("c.png")}) {
            QFile file(m_root.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write("x");
        }
        registerTypes();
    }

    void opensTheSelectedFile()
    {
        ChooserDialog dialog(request(Mode::Open));
        QCOMPARE(dialog.folder(), url());
        QVERIFY(!dialog.nameEdit());
        QVERIFY(!dialog.filterCombo());
        waitForItems(dialog, 4);
        dialog.view()->selectUrls({url(QStringLiteral("a.txt"))});
        dialog.accept();
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QCOMPARE(dialog.chooserResult().urls, QList<QUrl>{url(QStringLiteral("a.txt"))});
    }

    void viewModesKeepTheFilteredSelection()
    {
        Request filtered = request(Mode::Open);
        filtered.multiple = true;
        filtered.filters = {globFilter(QStringLiteral("Text"), QStringLiteral("*.txt"))};
        ChooserDialog dialog(filtered);
        waitForItems(dialog, 3);
        FolderView *view = dialog.view();
        QCOMPARE(view->viewMode(), FolderView::ViewMode::Details);
        const QList<QUrl> selected{url(QStringLiteral("a.txt")), url(QStringLiteral("b.txt"))};
        view->selectUrls(selected);
        for (const QString &name : {QStringLiteral("fileChooserGrid"), QStringLiteral("fileChooserYazi"), QStringLiteral("fileChooserDetails")}) {
            auto *mode = dialog.findChild<QAction *>(name);
            QVERIFY2(mode, qPrintable(name));
            mode->trigger();
            QCOMPARE(dialog.view(), view);
            QCOMPARE(view->viewMode(), name.endsWith(QLatin1String("Grid")) ? FolderView::ViewMode::Icons : FolderView::ViewMode::Details);
            waitForItems(dialog, 3);
            QCOMPARE(view->selectedItems().urlList(), selected);
            QVERIFY(mode->isChecked());
            if (name.endsWith(QLatin1String("Yazi"))) {
                auto *columns = dialog.findChild<YaziColumns *>();
                QVERIFY(columns);
                QCOMPARE(columns->currentView(), view);
                QVERIFY(columns->previewEnabled());
            }
        }
        dialog.accept();
        QCOMPARE(dialog.chooserResult().urls, selected);
        QCOMPARE(dialog.chooserResult().filter, 0);
    }

    void viewModeControlsFollowTheNameFilter()
    {
        ChooserDialog dialog(request(Mode::Open));
        dialog.show();
        auto *search = dialog.findChild<QLineEdit *>(QStringLiteral("fileChooserSearch"));
        auto *details = dialog.findChild<QToolButton *>(QStringLiteral("fileChooserDetailsButton"));
        auto *grid = dialog.findChild<QToolButton *>(QStringLiteral("fileChooserGridButton"));
        auto *yazi = dialog.findChild<QToolButton *>(QStringLiteral("fileChooserYaziButton"));
        QVERIFY(search);
        QVERIFY(details);
        QVERIFY(grid);
        QVERIFY(yazi);
        QCOMPARE(details->geometry().center().y(), search->geometry().center().y());
        QCOMPARE(grid->geometry().center().y(), search->geometry().center().y());
        QCOMPARE(yazi->geometry().center().y(), search->geometry().center().y());
        QVERIFY(details->geometry().left() > search->geometry().right());
        QVERIFY(grid->geometry().left() > details->geometry().right());
        QVERIFY(yazi->geometry().left() > grid->geometry().right());
    }

    void chooserModesDoNotOverwriteFolderFormats()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        FolderMetadata::Format saved;
        saved.view = QStringLiteral("grid");
        saved.sortKey = QStringLiteral("name");
        saved.group = QStringLiteral("none");
        QString error;
        QVERIFY2(FolderMetadata::setFormat(directory.path(), saved, &error), qPrintable(error));
        Request open = request(Mode::Open);
        open.currentFolder = QUrl::fromLocalFile(directory.path());
        ChooserDialog dialog(open);
        waitForItems(dialog, 0);
        QCOMPARE(dialog.view()->viewMode(), FolderView::ViewMode::Details);
        auto *grid = dialog.findChild<QAction *>(QStringLiteral("fileChooserGrid"));
        QVERIFY(grid);
        grid->trigger();
        dialog.setFolder(url(QStringLiteral("sub")));
        waitForItems(dialog, 0);
        QCOMPARE(dialog.view()->viewMode(), FolderView::ViewMode::Icons);
        auto *details = dialog.findChild<QAction *>(QStringLiteral("fileChooserDetails"));
        QVERIFY(details);
        details->trigger();
        dialog.setFolder(open.currentFolder);
        waitForItems(dialog, 0);
        FolderMetadata::Format unchanged;
        QVERIFY(FolderMetadata::findFormat(directory.path(), &unchanged, nullptr, &error));
        QCOMPARE(unchanged.view, saved.view);
        ChooserDialog another(open);
        waitForItems(another, 0);
        QCOMPARE(another.view()->viewMode(), FolderView::ViewMode::Details);
    }

    void hiddenFilesToggleInTheListingAndYaziParent()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QDir root(directory.path());
        QVERIFY(root.mkpath(QStringLiteral("current")));
        QVERIFY(root.mkdir(QStringLiteral(".hidden-parent")));
        for (const QString &name : {QStringLiteral("visible.txt"), QStringLiteral(".hidden.txt")}) {
            QFile file(root.filePath(QStringLiteral("current/") + name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        Request open = request(Mode::Open);
        open.currentFolder = QUrl::fromLocalFile(root.filePath(QStringLiteral("current")));
        ChooserDialog dialog(open);
        dialog.show();
        waitForItems(dialog, 1);
        auto *hidden = dialog.findChild<QAction *>(QStringLiteral("fileChooserShowHidden"));
        auto *yazi = dialog.findChild<QAction *>(QStringLiteral("fileChooserYazi"));
        QVERIFY(hidden && yazi);
        QVERIFY(hidden->isCheckable());
        QVERIFY(!hidden->isChecked());
        hidden->trigger();
        waitForItems(dialog, 2);
        yazi->trigger();
        auto *columns = dialog.findChild<YaziColumns *>();
        QVERIFY(columns);
        QTRY_COMPARE(columns->parentColumn()->model()->rowCount(), 2);
        auto *navigator = dialog.findChild<KUrlNavigator *>();
        QVERIFY(navigator->showHiddenFolders());
        dialog.activateWindow();
        dialog.view()->currentView()->setFocus();
        QTRY_VERIFY(dialog.isActiveWindow());
        QTest::keyClick(dialog.view()->currentView(), Qt::Key_H, Qt::ControlModifier);
        waitForItems(dialog, 1);
        QVERIFY(!hidden->isChecked());
        QVERIFY(!navigator->showHiddenFolders());
        QTRY_COMPARE(columns->parentColumn()->model()->rowCount(), 1);
    }

    void chooserStartsWithTheConfiguredSorting()
    {
        const auto column = Settings::sortColumn();
        const bool descending = Settings::sortDescending();
        const auto restore = qScopeGuard([column, descending] {
            Settings::setSortColumn(column);
            Settings::setSortDescending(descending);
        });
        Settings::setSortColumn(Settings::EnumSortColumn::ModifiedTime);
        Settings::setSortDescending(true);
        ChooserDialog dialog(request(Mode::Open));
        waitForItems(dialog, 4);
        QCOMPARE(dialog.view()->viewMode(), FolderView::ViewMode::Details);
        QCOMPARE(dialog.view()->sortColumn(), int(KDirModel::ModifiedTime));
        QCOMPARE(dialog.view()->sortOrder(), Qt::DescendingOrder);
    }

    void yaziNavigatesAndCanBeReentered()
    {
        ChooserDialog dialog(request(Mode::Open));
        dialog.show();
        dialog.activateWindow();
        waitForItems(dialog, 4);
        auto *yazi = dialog.findChild<QAction *>(QStringLiteral("fileChooserYazi"));
        auto *details = dialog.findChild<QAction *>(QStringLiteral("fileChooserDetails"));
        QVERIFY(yazi && details);
        yazi->trigger();
        FolderView *view = dialog.view();
        view->selectUrls({url(QStringLiteral("sub"))});
        view->currentView()->setFocus();
        QTRY_VERIFY(dialog.isActiveWindow());
        QTest::keyClick(view->currentView(), Qt::Key_Right);
        QTRY_COMPARE(dialog.folder(), url(QStringLiteral("sub")));
        waitForItems(dialog, 0);
        QTest::keyClick(view->currentView(), Qt::Key_Left);
        QTRY_VERIFY(dialog.folder().matches(url(), QUrl::StripTrailingSlash));
        waitForItems(dialog, 4);
        QCOMPARE(view->selectedItems().urlList(), QList<QUrl>{url(QStringLiteral("sub"))});
        auto *columns = dialog.findChild<YaziColumns *>();
        QVERIFY(columns);
        details->trigger();
        QVERIFY(columns->isHidden());
        QVERIFY(!columns->currentView());
        QVERIFY(!columns->previewEnabled());
        yazi->trigger();
        QCOMPARE(columns->currentView(), view);
        QVERIFY(columns->previewEnabled());
        QCOMPARE(view->selectedItems().urlList(), QList<QUrl>{url(QStringLiteral("sub"))});
    }

    void yaziEnterConfirmsTheSelectedFolder_data()
    {
        QTest::addColumn<int>("key");
        QTest::addColumn<bool>("saveFiles");
        QTest::addColumn<bool>("vim");
        QTest::newRow("return-folder") << int(Qt::Key_Return) << false << false;
        QTest::newRow("keypad-folder") << int(Qt::Key_Enter) << false << false;
        QTest::newRow("vim-folder") << int(Qt::Key_Return) << false << true;
        QTest::newRow("return-save-files") << int(Qt::Key_Return) << true << false;
    }

    void yaziEnterConfirmsTheSelectedFolder()
    {
        QFETCH(int, key);
        QFETCH(bool, saveFiles);
        QFETCH(bool, vim);
        const auto preset = Settings::yaziKeyPreset();
        const auto restore = qScopeGuard([preset] {
            Settings::setYaziKeyPreset(preset);
        });
        Settings::setYaziKeyPreset(vim ? Settings::EnumYaziKeyPreset::Vim : Settings::EnumYaziKeyPreset::Standard);
        Request folders = request(saveFiles ? Mode::SaveFiles : Mode::Open);
        folders.directory = !saveFiles;
        folders.files = {QStringLiteral("new.txt")};
        ChooserDialog dialog(folders);
        dialog.show();
        dialog.activateWindow();
        QTRY_VERIFY(!dialog.view()->isLoading());
        dialog.findChild<QAction *>(QStringLiteral("fileChooserYazi"))->trigger();
        dialog.view()->selectUrls({url(QStringLiteral("sub"))});
        dialog.view()->currentView()->setFocus();
        QTRY_VERIFY(dialog.isActiveWindow());
        QTest::keyClick(dialog.view()->currentView(), static_cast<Qt::Key>(key), key == Qt::Key_Enter ? Qt::KeypadModifier : Qt::NoModifier);
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QCOMPARE(dialog.chooserResult().urls, QList<QUrl>{url(saveFiles ? QStringLiteral("sub/new.txt") : QStringLiteral("sub"))});
        QCOMPARE(dialog.folder(), url());
    }

    void yaziEnterStillNavigatesInFileDialogs()
    {
        ChooserDialog dialog(request(Mode::Open));
        dialog.show();
        dialog.activateWindow();
        waitForItems(dialog, 4);
        dialog.findChild<QAction *>(QStringLiteral("fileChooserYazi"))->trigger();
        dialog.view()->selectUrls({url(QStringLiteral("sub"))});
        dialog.view()->currentView()->setFocus();
        QTRY_VERIFY(dialog.isActiveWindow());
        QTest::keyClick(dialog.view()->currentView(), Qt::Key_Return);
        QTRY_COMPARE(dialog.folder(), url(QStringLiteral("sub")));
        QVERIFY(dialog.isVisible());
        QVERIFY(dialog.chooserResult().urls.isEmpty());
    }

    void yaziFolderPickingKeepsRightAndParentColumnNavigation()
    {
        Request folders = request(Mode::Open);
        folders.directory = true;
        ChooserDialog dialog(folders);
        dialog.show();
        dialog.activateWindow();
        waitForItems(dialog, 1);
        dialog.findChild<QAction *>(QStringLiteral("fileChooserYazi"))->trigger();
        dialog.view()->selectUrls({url(QStringLiteral("sub"))});
        dialog.view()->currentView()->setFocus();
        QTRY_VERIFY(dialog.isActiveWindow());
        QTest::keyClick(dialog.view()->currentView(), Qt::Key_Right);
        QTRY_COMPARE(dialog.folder(), url(QStringLiteral("sub")));
        waitForItems(dialog, 0);
        QVERIFY(dialog.isVisible());
        auto *columns = dialog.findChild<YaziColumns *>();
        QVERIFY(columns);
        QTRY_COMPARE(columns->parentColumn()->model()->rowCount(), 4);
        columns->focusColumn(YaziColumns::Column::Parent);
        QTest::keyClick(columns->parentColumn(), Qt::Key_Return);
        QCOMPARE(dialog.result(), int(QDialog::Rejected));
        QVERIFY(dialog.isVisible());
        columns->focusColumn(YaziColumns::Column::Current);
        QTest::keyClick(dialog.view()->currentView(), Qt::Key_Return);
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QCOMPARE(dialog.chooserResult().urls, QList<QUrl>{url(QStringLiteral("sub"))});
    }

    void yaziEnterKeepsSaveFolderNavigationAndTypedNames()
    {
        Request save = request(Mode::Save);
        save.currentName = QStringLiteral("new.txt");
        ChooserDialog dialog(save);
        dialog.show();
        dialog.activateWindow();
        waitForItems(dialog, 4);
        dialog.findChild<QAction *>(QStringLiteral("fileChooserYazi"))->trigger();
        dialog.view()->selectUrls({url(QStringLiteral("sub"))});
        dialog.view()->currentView()->setFocus();
        QTRY_VERIFY(dialog.isActiveWindow());
        QTest::keyClick(dialog.view()->currentView(), Qt::Key_Return);
        QTRY_COMPARE(dialog.folder(), url(QStringLiteral("sub")));
        waitForItems(dialog, 0);
        QVERIFY(dialog.isVisible());
        QCOMPARE(dialog.nameEdit()->text(), QStringLiteral("new.txt"));
        dialog.nameEdit()->setFocus();
        QTest::keyClick(dialog.nameEdit(), Qt::Key_Return);
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QCOMPARE(dialog.chooserResult().urls, QList<QUrl>{url(QStringLiteral("sub/new.txt"))});
    }

    void createsAFolderFromTheMenu()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        Request folders = request(Mode::Open);
        folders.directory = true;
        folders.currentFolder = QUrl::fromLocalFile(directory.path());
        ChooserDialog dialog(folders);
        dialog.show();
        waitForItems(dialog, 0);
        auto *newFolder = dialog.findChild<QAction *>(QStringLiteral("fileChooserNewFolder"));
        QVERIFY(newFolder && newFolder->isEnabled());
        QTimer submit;
        bool submitted = false;
        connect(&submit, &QTimer::timeout, &dialog, [&] {
            auto *prompt = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (prompt && prompt != &dialog) {
                if (auto *name = prompt->findChild<QLineEdit *>()) {
                    submit.stop();
                    submitted = true;
                    name->setText(QStringLiteral("Created in chooser"));
                    QTest::keyClick(name, Qt::Key_Return);
                }
            }
        });
        submit.start(10);
        QTimer::singleShot(10000, &dialog, [&dialog] {
            auto *prompt = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (prompt && prompt != &dialog) {
                prompt->reject();
            }
        });
        newFolder->trigger();
        QTRY_VERIFY2(submitted, "The KDE New Folder prompt was not available");
        QTRY_VERIFY(QDir(directory.path()).exists(QStringLiteral("Created in chooser")));
        waitForItems(dialog, 1);
        dialog.view()->selectUrls({QUrl::fromLocalFile(directory.filePath(QStringLiteral("Created in chooser")))});
        dialog.accept();
        QCOMPARE(dialog.chooserResult().urls, QList<QUrl>{QUrl::fromLocalFile(directory.filePath(QStringLiteral("Created in chooser")))});
    }

    void contextMenuNavigatesSortsAndRefreshes()
    {
        ChooserDialog dialog(request(Mode::Open));
        dialog.show();
        waitForItems(dialog, 4);
        auto *menu = dialog.findChild<QMenu *>(QStringLiteral("fileChooserContextMenu"));
        auto *reverse = dialog.findChild<QAction *>(QStringLiteral("fileChooserReverseSort"));
        auto *back = dialog.findChild<QAction *>(QStringLiteral("fileChooserBack"));
        auto *forward = dialog.findChild<QAction *>(QStringLiteral("fileChooserForward"));
        auto *refresh = dialog.findChild<QAction *>(QStringLiteral("fileChooserRefresh"));
        auto *newFolder = dialog.findChild<QAction *>(QStringLiteral("fileChooserNewFolder"));
        QVERIFY(menu && reverse && back && forward && refresh && newFolder);
        QVERIFY(newFolder->isEnabled());
        QWidget *viewport = dialog.view()->currentView()->viewport();
        const QPoint pos(viewport->width() - 8, viewport->height() - 8);
        QContextMenuEvent context(QContextMenuEvent::Mouse, pos, viewport->mapToGlobal(pos));
        QApplication::sendEvent(viewport, &context);
        QTRY_VERIFY(menu->isVisible());
        QVERIFY(menu->actions().contains(dialog.findChild<QAction *>(QStringLiteral("fileChooserShowHidden"))));
        menu->hide();
        reverse->trigger();
        QTRY_COMPARE(dialog.view()->itemsInViewOrder().at(1).name(), QStringLiteral("c.png"));
        dialog.setFolder(url(QStringLiteral("sub")));
        waitForItems(dialog, 0);
        QVERIFY(back->isEnabled());
        back->trigger();
        QTRY_COMPARE(dialog.folder(), url());
        waitForItems(dialog, 4);
        QVERIFY(forward->isEnabled());
        forward->trigger();
        QTRY_COMPARE(dialog.folder(), url(QStringLiteral("sub")));
        waitForItems(dialog, 0);
        QSignalSpy listings(dialog.view(), &FolderView::listingReady);
        refresh->trigger();
        QTRY_VERIFY(!listings.isEmpty());
    }

    void opensAFolderInsteadOfAcceptingIt()
    {
        ChooserDialog dialog(request(Mode::Open));
        waitForItems(dialog, 4);
        dialog.view()->selectUrls({url(QStringLiteral("sub"))});
        dialog.accept();
        QCOMPARE(dialog.result(), int(QDialog::Rejected));
        QTRY_COMPARE(dialog.folder(), url(QStringLiteral("sub")));
    }

    void refusesSeveralFilesUnlessMultiple()
    {
        ChooserDialog single(request(Mode::Open));
        waitForItems(single, 4);
        single.view()->selectUrls({url(QStringLiteral("a.txt")), url(QStringLiteral("b.txt"))});
        single.accept();
        QCOMPARE(single.result(), int(QDialog::Rejected));
        QVERIFY(!single.errorText().isEmpty());

        Request multiple = request(Mode::Open);
        multiple.multiple = true;
        ChooserDialog dialog(multiple);
        waitForItems(dialog, 4);
        dialog.view()->selectUrls({url(QStringLiteral("a.txt")), url(QStringLiteral("b.txt")), url(QStringLiteral("sub"))});
        dialog.accept();
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QCOMPARE(dialog.chooserResult().urls.size(), 2);
    }

    void filtersByTypeAndName()
    {
        Request filtered = request(Mode::Open);
        filtered.filters = {globFilter(QStringLiteral("Images"), QStringLiteral("*.png")), globFilter(QStringLiteral("Text"), QStringLiteral("*.txt"))};
        filtered.currentFilter = 0;
        ChooserDialog dialog(filtered);
        QVERIFY(dialog.filterCombo());
        QCOMPARE(dialog.filterCombo()->currentText(), QStringLiteral("Images"));
        waitForItems(dialog, 2);
        dialog.filterCombo()->setCurrentIndex(1);
        waitForItems(dialog, 3);
        dialog.searchEdit()->setText(QStringLiteral("a."));
        waitForItems(dialog, 2);
        dialog.searchEdit()->clear();
        waitForItems(dialog, 3);

        dialog.view()->selectUrls({url(QStringLiteral("b.txt"))});
        dialog.accept();
        QCOMPARE(dialog.chooserResult().filter, 1);
    }

    void selectsFolders_data()
    {
        addViewModes();
    }

    void selectsFolders()
    {
        QFETCH(QString, modeAction);
        Request folders = request(Mode::Open);
        folders.directory = true;
        ChooserDialog dialog(folders);
        waitForItems(dialog, 1);
        dialog.findChild<QAction *>(modeAction)->trigger();
        dialog.accept();
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QCOMPARE(dialog.chooserResult().urls, QList<QUrl>{url()});

        ChooserDialog selected(folders);
        waitForItems(selected, 1);
        selected.findChild<QAction *>(modeAction)->trigger();
        selected.view()->selectUrls({url(QStringLiteral("sub"))});
        selected.accept();
        QCOMPARE(selected.chooserResult().urls, QList<QUrl>{url(QStringLiteral("sub"))});
    }

    void savesWithTheFilterExtensionAfterConfirmingOverwrite_data()
    {
        addViewModes();
    }

    void savesWithTheFilterExtensionAfterConfirmingOverwrite()
    {
        QFETCH(QString, modeAction);
        Request save = request(Mode::Save);
        save.currentName = QStringLiteral("a");
        save.filters = {globFilter(QStringLiteral("Text"), QStringLiteral("*.txt"))};
        save.currentFilter = 0;
        ChooserDialog dialog(save);
        dialog.findChild<QAction *>(modeAction)->trigger();
        QVERIFY(dialog.nameEdit());
        QCOMPARE(dialog.nameEdit()->text(), QStringLiteral("a"));
        QList<QUrl> asked;
        bool replace = false;
        dialog.setOverwriteConfirmation([&](const QList<QUrl> &existing) {
            asked = existing;
            return replace;
        });
        dialog.accept();
        QCOMPARE(asked, QList<QUrl>{url(QStringLiteral("a.txt"))});
        QCOMPARE(dialog.result(), int(QDialog::Rejected));

        replace = true;
        dialog.accept();
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QCOMPARE(dialog.chooserResult().urls, QList<QUrl>{url(QStringLiteral("a.txt"))});
    }

    void savesANewFileWithoutAsking()
    {
        Request save = request(Mode::Save);
        save.currentName = QStringLiteral("new.odt");
        ChooserDialog dialog(save);
        bool asked = false;
        dialog.setOverwriteConfirmation([&](const QList<QUrl> &) {
            asked = true;
            return false;
        });
        dialog.accept();
        QVERIFY(!asked);
        QCOMPARE(dialog.chooserResult().urls, QList<QUrl>{url(QStringLiteral("new.odt"))});
    }

    void enteringAFolderNameOpensIt()
    {
        Request save = request(Mode::Save);
        ChooserDialog dialog(save);
        dialog.nameEdit()->setText(QStringLiteral("sub"));
        dialog.accept();
        QCOMPARE(dialog.result(), int(QDialog::Rejected));
        QTRY_COMPARE(dialog.folder(), url(QStringLiteral("sub")));
        QVERIFY(dialog.nameEdit()->text().isEmpty());

        dialog.nameEdit()->setText(QStringLiteral("missing/file.txt"));
        dialog.accept();
        QCOMPARE(dialog.result(), int(QDialog::Rejected));
        QVERIFY(!dialog.errorText().isEmpty());
    }

    void savesSeveralFilesIntoAFolder()
    {
        Request save = request(Mode::SaveFiles);
        save.files = {QStringLiteral("a.txt"), QStringLiteral("new.txt")};
        ChooserDialog dialog(save);
        QList<QUrl> asked;
        dialog.setOverwriteConfirmation([&](const QList<QUrl> &existing) {
            asked = existing;
            return true;
        });
        dialog.accept();
        QCOMPARE(asked, QList<QUrl>{url(QStringLiteral("a.txt"))});
        QCOMPARE(dialog.chooserResult().urls, (QList<QUrl>{url(QStringLiteral("a.txt")), url(QStringLiteral("new.txt"))}));

        ChooserDialog intoFolder(save);
        waitForItems(intoFolder, 4);
        intoFolder.view()->selectUrls({url(QStringLiteral("sub"))});
        intoFolder.accept();
        QCOMPARE(intoFolder.chooserResult().urls, (QList<QUrl>{url(QStringLiteral("sub/a.txt")), url(QStringLiteral("sub/new.txt"))}));
    }

    void returnsChoices()
    {
        Request choices = request(Mode::Save);
        choices.currentName = QStringLiteral("choice.txt");
        choices.choices = {
            {QStringLiteral("encoding"),
             QStringLiteral("Encoding"),
             {{QStringLiteral("utf8"), QStringLiteral("UTF-8")}, {QStringLiteral("latin1"), QStringLiteral("Latin-1")}},
             QStringLiteral("latin1")},
            {QStringLiteral("bom"), QStringLiteral("Write a byte order mark"), {}, QStringLiteral("true")},
        };
        ChooserDialog dialog(choices);
        auto *encoding = dialog.findChild<QComboBox *>(QStringLiteral("fileChooserChoice-encoding"));
        auto *bom = dialog.findChild<QCheckBox *>(QStringLiteral("fileChooserChoice-bom"));
        QVERIFY(encoding && bom);
        QCOMPARE(encoding->currentData().toString(), QStringLiteral("latin1"));
        QVERIFY(bom->isChecked());
        encoding->setCurrentIndex(0);
        bom->setChecked(false);
        dialog.accept();
        QCOMPARE(dialog.chooserResult().choices,
                 (ChoiceValues{{QStringLiteral("encoding"), QStringLiteral("utf8")}, {QStringLiteral("bom"), QStringLiteral("false")}}));
    }

    void reportsALocationThatCannotBeListed()
    {
        ChooserDialog dialog(request(Mode::Open));
        waitForItems(dialog, 4);
        QVERIFY(dialog.errorText().isEmpty());
        dialog.setFolder(url(QStringLiteral("missing")));
        QTRY_VERIFY(!dialog.errorText().isEmpty());
        dialog.setFolder(url(QStringLiteral("sub")));
        QTRY_VERIFY(dialog.errorText().isEmpty());
    }

    void reportsSecondaryFolderErrorsWithoutAListingFailure()
    {
        // Unreadable folder metadata is reported, but the folder is still listed (#830).
        ChooserDialog dialog(request(Mode::Open));
        waitForItems(dialog, 4);
        QVERIFY(QDir(m_root.path()).mkpath(QStringLiteral("unreadable")));
        QFile metadata(m_root.filePath(QStringLiteral("unreadable/.mfm.json")));
        QVERIFY(metadata.open(QIODevice::WriteOnly));
        QCOMPARE(metadata.write("{invalid"), 8);
        metadata.close();
        QFile item(m_root.filePath(QStringLiteral("unreadable/item.txt")));
        QVERIFY(item.open(QIODevice::WriteOnly));
        item.close();
        const auto cleanup = qScopeGuard([this] {
            QDir(m_root.filePath(QStringLiteral("unreadable"))).removeRecursively();
        });
        dialog.setFolder(url(QStringLiteral("unreadable")));
        QTRY_VERIFY(!dialog.errorText().isEmpty());
        QVERIFY2(!dialog.errorText().contains(QStringLiteral("could not be listed")), qPrintable(dialog.errorText()));
        waitForItems(dialog, 1);
        QTest::qWait(100);
        QVERIFY2(!dialog.errorText().isEmpty(), "the report stays once the folder is listed");
        // Leaving the folder clears the report.
        dialog.setFolder(url(QStringLiteral("sub")));
        QTRY_VERIFY(dialog.errorText().isEmpty());
    }

    void startsInTheLastFolderWhenNoneIsSuggested()
    {
        Request open;
        open.lastFolder = url(QStringLiteral("sub"));
        ChooserDialog dialog(open);
        QCOMPARE(dialog.folder(), url(QStringLiteral("sub")));

        open.lastFolder = url(QStringLiteral("missing"));
        ChooserDialog home(open);
        QCOMPARE(home.folder(), QUrl::fromLocalFile(QDir::homePath()));

        open.currentFolder = url();
        open.lastFolder = url(QStringLiteral("sub"));
        ChooserDialog suggested(open);
        QCOMPARE(suggested.folder(), url());
    }

    void remembersTheLastFolderOnTheBus()
    {
        QDBusConnection bus = QDBusConnection::sessionBus();
        if (!bus.isConnected()) {
            QSKIP("No session bus");
        }
        const KSharedConfigPtr state = KSharedConfig::openStateConfig();
        state->deleteGroup(stateGroupName());
        QVERIFY(state->syncNow());
        Settings::self()->setDefaults();
        Settings::setFileChooserStartFolder(Settings::EnumFileChooserStartFolder::LastFolder);
        QVERIFY(Settings::self()->save());

        FileChooserPortal portal;
        QVERIFY(bus.registerObject(FileChooserPortal::objectPath(), &portal, QDBusConnection::ExportScriptableSlots));
        ChooserDialog *dialog = nullptr;
        connect(&portal, &FileChooserPortal::dialogShown, this, [&dialog](ChooserDialog *shown) {
            dialog = shown;
        });
        QDBusConnection client = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("chooser-folder-client"));
        QVERIFY(client.isConnected());
        const auto openFile = [&](const QString &appId, const QVariantMap &options) {
            dialog = nullptr;
            QDBusMessage call = QDBusMessage::createMethodCall(bus.baseService(),
                                                               FileChooserPortal::objectPath(),
                                                               QStringLiteral("org.freedesktop.impl.portal.FileChooser"),
                                                               QStringLiteral("OpenFile"));
            call << QVariant::fromValue(QDBusObjectPath(QStringLiteral("/org/freedesktop/portal/desktop/request/1_1/folder"))) << appId << QString()
                 << QStringLiteral("Open") << options;
            return client.asyncCall(call);
        };
        const QUrl home = QUrl::fromLocalFile(QDir::homePath());

        // Accepting a file in a suggested folder remembers that folder for the application.
        QDBusPendingCall pending = openFile(QStringLiteral("org.example.App"),
                                            {{QStringLiteral("current_folder"), QByteArray(QFile::encodeName(m_root.path()) + QByteArrayView("", 1))}});
        QTRY_VERIFY(dialog);
        waitForItems(*dialog, 4);
        dialog->view()->selectUrls({url(QStringLiteral("a.txt"))});
        dialog->accept();
        QTRY_VERIFY(pending.isFinished());
        QCOMPARE(pending.reply().arguments().at(0).toUInt(), uint(Accepted));
        state->reparseConfiguration();
        QCOMPARE(lastFolder(state->group(stateGroupName()), QStringLiteral("org.example.App")), url());

        pending = openFile(QStringLiteral("org.example.App"), {});
        QTRY_VERIFY(dialog);
        QCOMPARE(dialog->folder(), url());
        dialog->reject();
        QTRY_VERIFY(pending.isFinished());

        pending = openFile(QStringLiteral("org.example.Other"), {});
        QTRY_VERIFY(dialog);
        QCOMPARE(dialog->folder(), home);
        dialog->reject();
        QTRY_VERIFY(pending.isFinished());

        // The home folder setting neither uses nor remembers the last folder.
        Settings::setFileChooserStartFolder(Settings::EnumFileChooserStartFolder::Home);
        QVERIFY(Settings::self()->save());
        pending = openFile(QStringLiteral("org.example.App"), {});
        QTRY_VERIFY(dialog);
        QCOMPARE(dialog->folder(), home);
        dialog->reject();
        QTRY_VERIFY(pending.isFinished());

        bus.unregisterObject(FileChooserPortal::objectPath());
        QDBusConnection::disconnectFromBus(QStringLiteral("chooser-folder-client"));
        state->deleteGroup(stateGroupName());
        QVERIFY(state->syncNow());
    }

    void answersRequestsOnTheBus()
    {
        QDBusConnection bus = QDBusConnection::sessionBus();
        if (!bus.isConnected()) {
            QSKIP("No session bus");
        }
        FileChooserPortal portal;
        QVERIFY(bus.registerObject(FileChooserPortal::objectPath(), &portal, QDBusConnection::ExportScriptableSlots));
        ChooserDialog *dialog = nullptr;
        connect(&portal, &FileChooserPortal::dialogShown, this, [&dialog](ChooserDialog *shown) {
            dialog = shown;
        });
        QDBusConnection client = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("chooser-test-client"));
        QVERIFY(client.isConnected());

        const QString handle = QStringLiteral("/org/freedesktop/portal/desktop/request/1_1/test");
        QDBusMessage call = QDBusMessage::createMethodCall(bus.baseService(),
                                                           FileChooserPortal::objectPath(),
                                                           QStringLiteral("org.freedesktop.impl.portal.FileChooser"),
                                                           QStringLiteral("OpenFile"));
        const QVariantMap options{
            {QStringLiteral("current_folder"), QByteArray(QFile::encodeName(m_root.path()) + QByteArrayView("", 1))},
            {QStringLiteral("filters"), QVariant::fromValue(FilterList{globFilter(QStringLiteral("Text"), QStringLiteral("*.txt"))})},
        };
        call << QVariant::fromValue(QDBusObjectPath(handle)) << QStringLiteral("org.example.App") << QString() << QStringLiteral("Pick a text file") << options;
        QDBusPendingCall pending = client.asyncCall(call);
        QTRY_VERIFY(dialog);
        QCOMPARE(dialog->windowTitle(), QStringLiteral("Pick a text file"));
        QCOMPARE(portal.pendingRequests(), 1);
        waitForItems(*dialog, 3);
        dialog->view()->selectUrls({url(QStringLiteral("b.txt"))});
        dialog->accept();
        QTRY_VERIFY(pending.isFinished());
        QCOMPARE(pending.reply().type(), QDBusMessage::ReplyMessage);
        QCOMPARE(pending.reply().signature(), QStringLiteral("ua{sv}"));
        QCOMPARE(pending.reply().arguments().at(0).toUInt(), uint(Accepted));
        const QVariantMap results = replyResults(pending.reply());
        QCOMPARE(results.value(QStringLiteral("uris")).toStringList(), QStringList{url(QStringLiteral("b.txt")).toString()});
        QCOMPARE(qdbus_cast<Filter>(results.value(QStringLiteral("current_filter")).value<QDBusArgument>()).name, QStringLiteral("Text"));
        QCOMPARE(portal.pendingRequests(), 0);

        // Cancelling replies with the cancelled response.
        dialog = nullptr;
        pending = client.asyncCall(call);
        QTRY_VERIFY(dialog);
        dialog->reject();
        QTRY_VERIFY(pending.isFinished());
        QCOMPARE(pending.reply().arguments().at(0).toUInt(), uint(Cancelled));

        // Closing the request closes the dialog and ends the request.
        dialog = nullptr;
        pending = client.asyncCall(call);
        QTRY_VERIFY(dialog);
        QPointer<ChooserDialog> shown = dialog;
        const QDBusPendingCall close = client.asyncCall(
            QDBusMessage::createMethodCall(bus.baseService(), handle, QStringLiteral("org.freedesktop.impl.portal.Request"), QStringLiteral("Close")));
        QTRY_VERIFY(pending.isFinished());
        QCOMPARE(pending.reply().arguments().at(0).toUInt(), uint(Ended));
        QTRY_VERIFY(close.isFinished());
        QCOMPARE(close.reply().type(), QDBusMessage::ReplyMessage);
        QTRY_VERIFY(!shown);

        bus.unregisterObject(FileChooserPortal::objectPath());
        QDBusConnection::disconnectFromBus(QStringLiteral("chooser-test-client"));
    }
};

QTEST_MAIN(ChooserDialogTest)

#include "chooserdialogtest.moc"
