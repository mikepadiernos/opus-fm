// SPDX-License-Identifier: GPL-3.0-or-later

#include "appearancestyle.h"
#include "settingswidgets.h"

#include <QApplication>
#include <QColor>
#include <QDialog>
#include <QEvent>
#include <QFrame>
#include <QImage>
#include <QLayout>
#include <QPainter>
#include <QPainterPath>
#include <QProxyStyle>
#include <QPushButton>
#include <QScopeGuard>
#include <QStyleFactory>
#include <QStyleOption>
#include <QStyleOptionComboBox>
#include <QStyleOptionFrame>
#include <QTest>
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
}

class AppearanceStyleTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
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
