// SPDX-License-Identifier: GPL-3.0-or-later

#include "folderview.h"
#include "mainwindow.h"
#include "pane.h"

#include <KPropertiesDialog>
#include <KSharedConfig>

#include <QAbstractItemView>
#include <QDir>
#include <QFile>
#include <QProxyStyle>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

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
        KSharedConfig::openStateConfig()->sync();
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
};

QTEST_MAIN(AltPropertiesUiTest)
#include "altpropertiesuitest.moc"
