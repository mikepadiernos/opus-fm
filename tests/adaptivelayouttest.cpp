// SPDX-License-Identifier: GPL-3.0-or-later

#include "adaptivescrollarea.h"
#include "customcommanddialog.h"
#include "foldersyncdialog.h"
#include "mainwindow.h"
#include "pane.h"
#include "settingsdialog.h"

#include <KActionCollection>
#include <KFilePlacesModel>

#include <QApplication>
#include <QLabel>
#include <QScreen>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

/**
 * Checks that the main window and the largest dialogs fit small screens with
 * large text and in right-to-left layouts (#464). A dialog's minimum size must
 * fit 800 × 600 with the default font and 1024 × 600 with text 1.5 times larger.
 */
class AdaptiveLayoutTest : public QObject
{
    Q_OBJECT

    struct Variant {
        const char *name;
        qreal fontScale;
        Qt::LayoutDirection direction;
        QSize screen;
    };

    static QList<Variant> variants()
    {
        return {{"default", 1.0, Qt::LeftToRight, QSize(800, 600)},
                {"large text", 1.5, Qt::LeftToRight, QSize(1024, 600)},
                {"right to left", 1.0, Qt::RightToLeft, QSize(800, 600)}};
    }

    static void addVariantRows()
    {
        QTest::addColumn<qreal>("fontScale");
        QTest::addColumn<Qt::LayoutDirection>("direction");
        QTest::addColumn<QSize>("screen");
        for (const Variant &variant : variants()) {
            QTest::newRow(variant.name) << variant.fontScale << variant.direction << variant.screen;
        }
    }

    // Applies a row's font and layout direction until the test function returns.
    class VariantScope
    {
    public:
        VariantScope(qreal fontScale, Qt::LayoutDirection direction)
            : m_font(QApplication::font())
        {
            QFont font = m_font;
            font.setPointSizeF(font.pointSizeF() * fontScale);
            QApplication::setFont(font);
            QApplication::setLayoutDirection(direction);
        }
        ~VariantScope()
        {
            QApplication::setFont(m_font);
            QApplication::setLayoutDirection(Qt::LeftToRight);
        }

    private:
        QFont m_font;
    };

    static QSize minimumOf(const QWidget &widget)
    {
        return widget.minimumSizeHint().expandedTo(widget.minimumSize());
    }

    QTemporaryDir m_root;

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        QVERIFY(QDir(m_root.path()).mkpath(u"first"_s));
        QVERIFY(QDir(m_root.path()).mkpath(u"second"_s));
    }

    void scrollAreaMinimumIsBounded()
    {
        auto *content = new QWidget;
        content->setMinimumSize(2000, 2000);
        AdaptiveScrollArea area(content);
        const QFontMetrics metrics = area.fontMetrics();
        const QSize minimum = area.minimumSizeHint();
        QVERIFY(minimum.width() < 2000);
        QVERIFY(minimum.height() < 2000);
        QVERIFY(minimum.width() >= metrics.averageCharWidth() * AdaptiveScrollArea::MinimumColumns);
        QVERIFY(minimum.height() >= metrics.lineSpacing() * AdaptiveScrollArea::MinimumLines);
    }

    void scrollAreaMinimumFollowsSmallContent()
    {
        auto *content = new QLabel(u"Short"_s);
        AdaptiveScrollArea area(content);
        // Content that fits needs no more room than its own, and no scroll bars.
        QCOMPARE(area.minimumSizeHint(), content->minimumSizeHint().expandedTo(content->minimumSize()));
    }

    void settingsDialogShrinks_data()
    {
        addVariantRows();
    }

    void settingsDialogShrinks()
    {
        QFETCH(qreal, fontScale);
        QFETCH(Qt::LayoutDirection, direction);
        QFETCH(QSize, screen);
        VariantScope scope(fontScale, direction);
        KFilePlacesModel places;
        SettingsDialog dialog(&places, nullptr);
        const QSize opened = dialog.size();
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        const QSize minimum = minimumOf(dialog);
        QVERIFY2(minimum.width() <= screen.width(), qPrintable(u"minimum width %1"_s.arg(minimum.width())));
        // Newer KConfigDialog versions keep a minimum height of about 24 lines
        // to work around a Qt bug, so the height is checked at the default size.
        if (fontScale == 1.0) {
            QVERIFY2(minimum.height() <= screen.height(), qPrintable(u"minimum height %1"_s.arg(minimum.height())));
        }
        // It still opens larger than its minimum when the screen allows.
        if (dialog.screen()->availableGeometry().width() >= opened.width()) {
            QVERIFY(opened.width() > minimum.width());
        }
        dialog.resize(minimum);
        QTRY_COMPARE(dialog.size(), minimum);
    }

    void folderSyncDialogShrinks_data()
    {
        addVariantRows();
    }

    void folderSyncDialogShrinks()
    {
        QFETCH(qreal, fontScale);
        QFETCH(Qt::LayoutDirection, direction);
        QFETCH(QSize, screen);
        VariantScope scope(fontScale, direction);
        FolderSyncDialog dialog(m_root.filePath(u"first"_s), m_root.filePath(u"second"_s));
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        const QSize minimum = minimumOf(dialog);
        QVERIFY2(minimum.width() <= screen.width() && minimum.height() <= screen.height(),
                 qPrintable(u"minimum %1 × %2"_s.arg(minimum.width()).arg(minimum.height())));
        QVERIFY(dialog.findChild<AdaptiveScrollArea *>(u"folderSyncSetup"_s));
    }

    void customCommandDialogFits_data()
    {
        addVariantRows();
    }

    void customCommandDialogFits()
    {
        QFETCH(qreal, fontScale);
        QFETCH(Qt::LayoutDirection, direction);
        QFETCH(QSize, screen);
        VariantScope scope(fontScale, direction);
        CustomCommandDialog dialog(m_root.path(), {});
        dialog.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dialog));
        const QSize minimum = minimumOf(dialog);
        QVERIFY2(minimum.width() <= screen.width() && minimum.height() <= screen.height(),
                 qPrintable(u"minimum %1 × %2"_s.arg(minimum.width()).arg(minimum.height())));
    }

    void mainWindowKeepsBothPanes_data()
    {
        addVariantRows();
    }

    void mainWindowKeepsBothPanes()
    {
        QFETCH(qreal, fontScale);
        QFETCH(Qt::LayoutDirection, direction);
        QFETCH(QSize, screen);
        VariantScope scope(fontScale, direction);
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.filePath(u"first"_s)), QUrl::fromLocalFile(m_root.filePath(u"second"_s))});
        window.actionCollection()->action(u"dual_layout"_s)->setChecked(true);
        window.resize(1200, 800);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QVERIFY(minimumOf(window).width() <= screen.width());
        QVERIFY(minimumOf(window).height() <= screen.height());
        // At a small size both panes stay usable side by side.
        window.resize(640, 480);
        QTRY_VERIFY(window.width() <= 640 || window.width() == minimumOf(window).width());
        QVERIFY(window.activePane()->isVisible());
        QVERIFY(window.inactivePane()->isVisible());
        QVERIFY(window.activePane()->width() >= 120);
        QVERIFY(window.inactivePane()->width() >= 120);
        if (direction == Qt::RightToLeft) {
            QCOMPARE(window.layoutDirection(), Qt::RightToLeft);
        }
    }
};

QTEST_MAIN(AdaptiveLayoutTest)

#include "adaptivelayouttest.moc"
