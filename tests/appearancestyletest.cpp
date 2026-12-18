// SPDX-License-Identifier: GPL-3.0-or-later

#include "appearancestyle.h"
#include "colorschemes.h"
#include "settingswidgets.h"

#include <QApplication>
#include <QColor>
#include <QDialog>
#include <QEvent>
#include <QFrame>
#include <QImage>
#include <QLayout>
#include <QMainWindow>
#include <QPainter>
#include <QPainterPath>
#include <QProxyStyle>
#include <QPushButton>
#include <QScopeGuard>
#include <QStyleFactory>
#include <QStyleOption>
#include <QStyleOptionComboBox>
#include <QStyleOptionFrame>
#include <QTabBar>
#include <QTest>
#include <QToolBar>
#include <QVBoxLayout>

#include <algorithm>

namespace
{
class SolidStyle : public QProxyStyle
{
public:
    SolidStyle()
        : QProxyStyle(QStyleFactory::create(QStringLiteral("Fusion")))
    {
    }

    void drawPrimitive(PrimitiveElement, const QStyleOption *option, QPainter *painter, const QWidget *) const override
    {
        painter->fillRect(option->rect, Qt::red);
    }

    void drawControl(ControlElement, const QStyleOption *option, QPainter *painter, const QWidget *) const override
    {
        painter->fillRect(option->rect, Qt::red);
    }
};

class RoundedStyle : public QProxyStyle
{
public:
    RoundedStyle()
        : QProxyStyle(QStyleFactory::create(QStringLiteral("Fusion")))
    {
    }

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override
    {
        if (element == PE_PanelButtonCommand) {
            painter->fillPath(roundedPath(option->rect), Qt::red);
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }

    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override
    {
        if (element == CE_ShapedFrame) {
            if (const auto *frame = qstyleoption_cast<const QStyleOptionFrame *>(option); frame && frame->frameShape == QFrame::NoFrame) {
                return;
            }
            painter->setPen(QPen(Qt::red, 1));
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(roundedPath(option->rect.adjusted(0.5, 0.5, -0.5, -0.5)));
            return;
        }
        QProxyStyle::drawControl(element, option, painter, widget);
    }

    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const override
    {
        if (control == CC_ComboBox) {
            const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
            if (combo && (combo->subControls & SC_ComboBoxFrame)) {
                painter->fillPath(roundedPath(combo->rect), Qt::red);
            }
            if (combo && (combo->subControls & SC_ComboBoxArrow)) {
                painter->fillRect(subControlRect(control, option, SC_ComboBoxArrow, widget), Qt::green);
            }
            return;
        }
        QProxyStyle::drawComplexControl(control, option, painter, widget);
    }

private:
    static QPainterPath roundedPath(const QRectF &rect)
    {
        QPainterPath path;
        path.addRoundedRect(rect, 8, 8);
        return path;
    }
};

class StyleChangeCounter : public QObject
{
public:
    int count = 0;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        Q_UNUSED(watched)
        if (event->type() == QEvent::StyleChange) {
            ++count;
        }
        return false;
    }
};

class InvalidationTrackingLayout : public QVBoxLayout
{
public:
    int invalidations = 0;

    explicit InvalidationTrackingLayout(QWidget *parent = nullptr)
        : QVBoxLayout(parent)
    {
    }

    void invalidate() override
    {
        ++invalidations;
        QVBoxLayout::invalidate();
    }
};

class TabLabelProbeStyle : public QProxyStyle
{
public:
    explicit TabLabelProbeStyle(QStyle *base = QStyleFactory::create(QStringLiteral("Fusion")))
        : QProxyStyle(base)
    {
    }

    mutable QColor labelColor;

    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override
    {
        if (element == CE_TabBarTabLabel) {
            const auto group = option->state & State_Active ? QPalette::Active : QPalette::Inactive;
            labelColor = option->palette.color(group, QPalette::WindowText);
        }
        QProxyStyle::drawControl(element, option, painter, widget);
    }
};
}

class AppearanceStyleTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void accentTabsFollowPaletteAndKeepDarkAccentStates_data()
    {
        QTest::addColumn<QColor>("accent");
        QTest::addColumn<QColor>("window");
        QTest::addColumn<QColor>("inactive");
        const QColor grey(QStringLiteral("#eff0f1"));
        const QColor dark(QStringLiteral("#232629"));
        QTest::newRow("light-blue") << QColor(QStringLiteral("#3daee9")) << grey << grey;
        QTest::newRow("light-black") << QColor(Qt::black) << grey << grey;
        QTest::newRow("light-white") << QColor(Qt::white) << grey << grey;
        QTest::newRow("dark-blue") << QColor(QStringLiteral("#3daee9")) << dark << QColor(Qt::black);
        QTest::newRow("dark-black") << QColor(Qt::black) << dark << QColor(Qt::black);
        QTest::newRow("dark-white") << QColor(Qt::white) << dark << QColor(Qt::black);
    }

    void accentTabsFollowPaletteAndKeepDarkAccentStates()
    {
        QFETCH(QColor, accent);
        QFETCH(QColor, window);
        QFETCH(QColor, inactive);
        AppearanceStyle style(QStyleFactory::create(QStringLiteral("Fusion")));
        AppearanceStyle::Options options;
        options.tabShape = AppearanceStyle::TabShape::Accent;
        options.tabIndicator = AppearanceStyle::TabIndicator::None;
        style.setOptions(options);
        QTabBar bar;
        bar.setObjectName(QStringLiteral("paneTabBar"));
        bar.addTab(QStringLiteral("Folder"));
        QStyleOptionTab tab;
        tab.rect = QRect(0, 0, 80, 30);
        tab.tabIndex = 0;
        tab.palette.setColor(QPalette::Window, window);
        tab.palette.setColor(QPalette::Highlight, accent);
        const auto background = [&](QStyle::State state) {
            tab.state = state | QStyle::State_Enabled | QStyle::State_Active;
            QImage image(tab.rect.size(), QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
            QPainter painter(&image);
            style.drawControl(QStyle::CE_TabBarTabShape, &tab, &painter, &bar);
            return image.pixelColor(40, 15);
        };
        const QColor normal = background({});
        const QColor hovered = background(QStyle::State_MouseOver);
        const QColor selected = background(QStyle::State_Selected);
        QCOMPARE(normal, inactive);
        QVERIFY(hovered != normal);
        QVERIFY(selected != normal);
        QVERIFY(selected != hovered);
        QCOMPARE(background(QStyle::State_Selected | QStyle::State_MouseOver), selected);
        QVERIFY(hovered.lightnessF() < 0.5);
        QVERIFY(selected.lightnessF() < 0.5);
        QVERIFY(ColorSchemes::contrastRatio(Qt::white, hovered) >= 4.5);
        QVERIFY(ColorSchemes::contrastRatio(Qt::white, selected) >= 4.5);
    }

    void lightAccentTabsUseMainToolbarPalette()
    {
        AppearanceStyle style(QStyleFactory::create(QStringLiteral("Fusion")));
        AppearanceStyle::Options options;
        options.tabShape = AppearanceStyle::TabShape::Accent;
        style.setOptions(options);
        QMainWindow window;
        window.resize(240, 80);
        QToolBar toolbar(&window);
        toolbar.setObjectName(QStringLiteral("mainToolBar"));
        window.addToolBar(&toolbar);
        toolbar.addAction(QStringLiteral("Action"));
        toolbar.setStyle(&style);
        QPalette palette = toolbar.palette();
        const QColor grey(QStringLiteral("#e1e4e8"));
        palette.setColor(QPalette::Window, grey);
        palette.setColor(QPalette::Button, grey);
        toolbar.setPalette(palette);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const QColor toolbarFill = toolbar.palette().color(QPalette::Active, QPalette::Window);
        QTabBar bar(&window);
        bar.setObjectName(QStringLiteral("paneTabBar"));
        QStyleOptionTab tab;
        tab.rect = QRect(0, 0, 80, 30);
        tab.palette.setColor(QPalette::Window, QColor(QStringLiteral("#eff0f1")));
        tab.state = QStyle::State_Enabled | QStyle::State_Active;
        QImage image(tab.rect.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        style.drawControl(QStyle::CE_TabBarTabShape, &tab, &painter, &bar);
        QCOMPARE(image.pixelColor(40, 15), toolbarFill);
    }

    void accentTabLabelsContrastWithTheirActualBackground_data()
    {
        QTest::addColumn<QColor>("windowText");
        QTest::addColumn<QColor>("folderText");
        QTest::addColumn<QColor>("accent");
        QTest::addColumn<QColor>("folderFill");
        QTest::newRow("light") << QColor(Qt::black) << QColor() << QColor(QStringLiteral("#3daee9")) << QColor();
        QTest::newRow("dark") << QColor(Qt::white) << QColor() << QColor(QStringLiteral("#f0c000")) << QColor();
        QTest::newRow("folder-colour") << QColor(Qt::white) << QColor(QStringLiteral("#a02020")) << QColor(QStringLiteral("#44aaff")) << QColor();
        QTest::newRow("light-folder-fill") << QColor(Qt::white) << QColor() << QColor(Qt::white) << QColor(Qt::white);
    }

    void accentTabLabelsContrastWithTheirActualBackground()
    {
        QFETCH(QColor, windowText);
        QFETCH(QColor, folderText);
        QFETCH(QColor, accent);
        QFETCH(QColor, folderFill);
        auto *base = new TabLabelProbeStyle;
        AppearanceStyle style(base);
        AppearanceStyle::Options options;
        options.tabShape = AppearanceStyle::TabShape::Accent;
        options.tabIndicator = AppearanceStyle::TabIndicator::None;
        if (folderFill.isValid()) {
            options.tabColorStrength = AppearanceStyle::TabColorStrength::Strong;
        }
        style.setOptions(options);
        QTabBar bar;
        bar.setObjectName(QStringLiteral("paneTabBar"));
        bar.addTab(QStringLiteral("Folder"));
        if (folderText.isValid()) {
            bar.setTabTextColor(0, folderText);
        }
        if (folderFill.isValid()) {
            bar.setTabData(0, folderFill);
        }
        QStyleOptionTab tab;
        tab.rect = QRect(0, 0, 80, 30);
        tab.text = QStringLiteral("Folder");
        tab.tabIndex = 0;
        tab.palette.setColor(QPalette::WindowText, windowText);
        tab.palette.setColor(QPalette::Highlight, accent);
        for (const QStyle::State state : {QStyle::State_None, QStyle::State_MouseOver, QStyle::State_Selected}) {
            tab.state = state | QStyle::State_Enabled | QStyle::State_Active;
            QImage image(tab.rect.size(), QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
            QPainter painter(&image);
            style.drawControl(QStyle::CE_TabBarTabShape, &tab, &painter, &bar);
            const QColor background = image.pixelColor(40, 15);
            style.drawControl(QStyle::CE_TabBarTabLabel, &tab, &painter, &bar);
            QVERIFY(ColorSchemes::contrastRatio(base->labelColor, background) >= 4.5);
        }
    }

    void accentStylePaintsRealPaneTabs_data()
    {
        QTest::addColumn<QString>("widgetStyle");
        QTest::addColumn<QColor>("window");
        QTest::addColumn<QColor>("inactive");
        const QColor grey(QStringLiteral("#eff0f1"));
        const QColor dark(QStringLiteral("#232629"));
        QTest::newRow("fusion-light") << QStringLiteral("Fusion") << grey << grey;
        QTest::newRow("fusion-dark") << QStringLiteral("Fusion") << dark << QColor(Qt::black);
        QTest::newRow("starkly-light") << QStringLiteral("Starkly") << grey << grey;
        QTest::newRow("starkly-dark") << QStringLiteral("Starkly") << dark << QColor(Qt::black);
    }

    void accentStylePaintsRealPaneTabs()
    {
        QFETCH(QString, widgetStyle);
        QFETCH(QColor, window);
        QFETCH(QColor, inactive);
        QStyle *widgetBase = QStyleFactory::create(widgetStyle);
        if (!widgetBase) {
            QSKIP("Widget style is not installed");
        }
        auto *base = new TabLabelProbeStyle(widgetBase);
        AppearanceStyle style(base);
        AppearanceStyle::Options options;
        options.tabShape = AppearanceStyle::TabShape::Accent;
        style.setOptions(options);
        QTabBar bar;
        bar.setObjectName(QStringLiteral("paneTabBar"));
        bar.setStyle(&style);
        bar.addTab(QStringLiteral("MMMMMMMM"));
        bar.addTab(QStringLiteral("Other"));
        QPalette palette = bar.palette();
        palette.setColor(QPalette::Window, window);
        palette.setColor(QPalette::WindowText, Qt::black);
        palette.setColor(QPalette::Highlight, QColor(QStringLiteral("#3daee9")));
        bar.setPalette(palette);
        bar.show();
        QVERIFY(QTest::qWaitForWindowExposed(&bar));
        const QImage image = bar.grab().toImage();
        QVERIFY(!image.isNull());
        QVERIFY(base->labelColor.isValid());
        const auto pixel = [&image](int x, int y) {
            return image.pixelColor(qRound(x * image.devicePixelRatio()), qRound(y * image.devicePixelRatio()));
        };
        const QRect other = bar.tabRect(1);
        QCOMPARE(pixel(other.left() + 3, other.center().y()), inactive);
        const QRect active = bar.tabRect(0);
        const QColor background = pixel(active.left() + 3, active.top() + 3);
        int readablePixels = 0;
        for (int y = active.top() + 4; y < active.bottom() - 4; ++y) {
            for (int x = active.left() + 12; x < active.right() - 12; ++x) {
                if (ColorSchemes::contrastRatio(pixel(x, y), background) >= 4.5) {
                    ++readablePixels;
                }
            }
        }
        QVERIFY(readablePixels > 3);
    }

    void accentStyleLeavesOtherTabBarsToWidgetStyle()
    {
        AppearanceStyle style(new SolidStyle);
        AppearanceStyle::Options options;
        options.tabShape = AppearanceStyle::TabShape::Accent;
        style.setOptions(options);
        QTabBar bar;
        QStyleOptionTab tab;
        tab.rect = QRect(0, 0, 80, 30);
        QImage image(tab.rect.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        style.drawControl(QStyle::CE_TabBarTabShape, &tab, &painter, &bar);
        QCOMPARE(image.pixelColor(40, 15), QColor(Qt::red));
    }

    void selectedStyleAppliesAndFollowRestoresTheSystemStyle()
    {
        const QString initial = QApplication::style()->objectName();
        const auto keys = AppearanceStyle::availableWidgetStyles();
        const auto selectedStyle = std::find_if(keys.cbegin(), keys.cend(), [&initial](const QString &key) {
            return key.compare(initial, Qt::CaseInsensitive) != 0;
        });
        QVERIFY(selectedStyle != keys.cend());
        const QString selected = *selectedStyle;
        QVERIFY(AppearanceStyle::availableWidgetStyles().contains(selected, Qt::CaseInsensitive));
        auto restore = qScopeGuard([] {
            AppearanceStyle::apply({}, QString());
        });
        QString error;
        AppearanceStyle::Options options;
        options.radius = 5;
        options.dividers = AppearanceStyle::Dividers::Hidden;

        QVERIFY2(AppearanceStyle::apply(options, selected, &error), qPrintable(error));
        auto *style = AppearanceStyle::installed();
        QVERIFY(style);
        QCOMPARE(style->baseStyle()->objectName().toLower(), selected.toLower());

        QVERIFY(AppearanceStyle::apply(options, QString(), &error));
        QCOMPARE(style->baseStyle()->objectName().toLower(), initial.toLower());
        QCOMPARE(style->options(), options);
    }

    void liveStyleSwitchUpdatesExistingControlsAndLayouts()
    {
        auto *current = AppearanceStyle::installed();
        const QString initial = current ? current->baseStyle()->objectName() : QApplication::style()->objectName();
        const auto keys = AppearanceStyle::availableWidgetStyles();
        const auto selectedStyle = std::find_if(keys.cbegin(), keys.cend(), [&initial](const QString &key) {
            return key.compare(initial, Qt::CaseInsensitive) != 0;
        });
        QVERIFY(selectedStyle != keys.cend());
        auto restore = qScopeGuard([] {
            AppearanceStyle::apply({}, QString());
        });
        AppearanceStyle::Options options;
        options.radius = 4;
        QVERIFY(AppearanceStyle::apply(options, QString()));

        QWidget host;
        auto *layout = new InvalidationTrackingLayout(&host);
        auto *existing = new QPushButton(QStringLiteral("Same"), &host);
        layout->addWidget(existing);
        host.ensurePolished();
        existing->ensurePolished();
        StyleChangeCounter changes;
        existing->installEventFilter(&changes);
        const int initialInvalidations = layout->invalidations;

        QVERIFY(AppearanceStyle::apply(options, *selectedStyle));
        QCoreApplication::processEvents();

        QPushButton fresh(QStringLiteral("Same"), &host);
        fresh.ensurePolished();
        QVERIFY(changes.count > 0);
        QVERIFY(layout->invalidations > initialInvalidations);
        QCOMPARE(existing->sizeHint(), fresh.sizeHint());
        QCOMPARE(existing->font(), fresh.font());
        QCOMPARE(existing->testAttribute(Qt::WA_Hover), fresh.testAttribute(Qt::WA_Hover));
    }

    void unavailableWidgetStyleLeavesTheCurrentStyleUntouched()
    {
        const QString initial = QApplication::style()->objectName();
        QString error;
        QVERIFY(!AppearanceStyle::apply({}, QStringLiteral("../style"), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(QApplication::style()->objectName(), initial);
    }

    void widgetStyleComboRetainsAnUnavailableSelection()
    {
        WidgetStyleCombo combo;
        const QString missing = QStringLiteral("UnavailableStyleGH904");
        combo.setWidgetStyle(missing);

        QCOMPARE(combo.widgetStyle(), missing);
        QVERIFY(combo.currentText().contains(QStringLiteral("Unavailable")));
    }

    void unavailableStyleAtStartupPreservesAppearanceOverrides()
    {
        const auto *previous = AppearanceStyle::installed();
        const QString original = previous ? previous->baseStyle()->objectName() : QApplication::style()->objectName();
        auto restore = qScopeGuard([original] {
            QApplication::setStyle(QStyleFactory::create(original));
            AppearanceStyle::apply({}, QString());
        });
        QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
        AppearanceStyle::Options options;
        options.radius = 7;
        options.dividers = AppearanceStyle::Dividers::Hidden;
        QString error;

        QVERIFY(!AppearanceStyle::apply(options, QStringLiteral("unavailable-startup-style"), &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(AppearanceStyle::installed());
        QCOMPARE(AppearanceStyle::installed()->options(), options);
    }

    void customRadiusReplacesNativeButtonGeometry()
    {
        for (const int radius : {0, 2}) {
            AppearanceStyle style(new RoundedStyle);
            AppearanceStyle::Options options;
            options.radius = radius;
            style.setOptions(options);
            QImage image(24, 24, QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
            QPainter painter(&image);
            QStyleOption option;
            option.rect = image.rect();
            option.state = QStyle::State_Enabled | QStyle::State_Active;
            option.palette.setColor(QPalette::Button, Qt::red);

            style.drawPrimitive(QStyle::PE_PanelButtonCommand, &option, &painter);
            painter.end();

            QCOMPARE(image.pixelColor(2, 2), QColor(Qt::red));
        }
    }

    void customRadiusReplacesNativeFrameGeometry()
    {
        for (const int radius : {0, 2}) {
            AppearanceStyle style(new RoundedStyle);
            AppearanceStyle::Options options;
            options.radius = radius;
            style.setOptions(options);
            QImage image(24, 24, QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
            QPainter painter(&image);
            QStyleOptionFrame option;
            option.rect = image.rect();
            option.frameShape = QFrame::StyledPanel;
            option.lineWidth = 1;
            option.palette.setColor(QPalette::Mid, Qt::red);

            style.drawControl(QStyle::CE_ShapedFrame, &option, &painter);
            painter.end();

            QCOMPARE(image.pixelColor(radius + 1, 0), QColor(Qt::red));
        }
    }

    void customRadiusLeavesNoFrameUnpainted()
    {
        AppearanceStyle style(new RoundedStyle);
        AppearanceStyle::Options options;
        options.radius = 2;
        style.setOptions(options);
        QImage image(24, 24, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        QStyleOptionFrame option;
        option.rect = image.rect();
        option.frameShape = QFrame::NoFrame;

        style.drawControl(QStyle::CE_ShapedFrame, &option, &painter);
        painter.end();

        QCOMPARE(qAlpha(image.pixel(12, 0)), 0);
    }

    void customRadiusReplacesNativeComboBoxGeometry()
    {
        for (const int radius : {0, 2}) {
            AppearanceStyle style(new RoundedStyle);
            AppearanceStyle::Options options;
            options.radius = radius;
            style.setOptions(options);
            QImage image(24, 24, QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
            QPainter painter(&image);
            QStyleOptionComboBox option;
            option.rect = image.rect();
            option.state = QStyle::State_Enabled | QStyle::State_Active;
            option.subControls = QStyle::SC_All;
            option.palette.setColor(QPalette::Button, Qt::red);

            style.drawComplexControl(QStyle::CC_ComboBox, &option, &painter);
            painter.end();

            QCOMPARE(image.pixelColor(2, 2), QColor(Qt::red));
        }
    }

    void hiddenDividersHideDecorativeFramesInDialogs()
    {
        AppearanceStyle style(new SolidStyle);
        AppearanceStyle::Options options;
        options.dividers = AppearanceStyle::Dividers::Hidden;
        style.setOptions(options);
        QDialog dialog;
        QFrame frame(&dialog);
        frame.setFrameShape(QFrame::StyledPanel);
        QImage image(24, 24, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        QStyleOptionFrame option;
        option.rect = image.rect();
        option.frameShape = QFrame::StyledPanel;

        style.drawControl(QStyle::CE_ShapedFrame, &option, &painter, &frame);
        painter.end();

        QVERIFY(image.pixelColor(12, 12).alpha() == 0);
    }
};

QTEST_MAIN(AppearanceStyleTest)

#include "appearancestyletest.moc"
