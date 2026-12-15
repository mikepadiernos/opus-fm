// SPDX-License-Identifier: GPL-3.0-or-later

#include "appearancestyle.h"
#include "settingswidgets.h"

#include <QApplication>
#include <QColor>
#include <QDialog>
#include <QFrame>
#include <QImage>
#include <QPainter>
#include <QProxyStyle>
#include <QScopeGuard>
#include <QStyleFactory>
#include <QStyleOption>
#include <QStyleOptionFrame>
#include <QTest>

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
}

class AppearanceStyleTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void selectedStyleAppliesAndFollowRestoresTheSystemStyle()
    {
        const QString initial = QApplication::style()->objectName();
        const QString selected = QStringLiteral("Fusion");
        QVERIFY(AppearanceStyle::availableWidgetStyles().contains(selected, Qt::CaseInsensitive));
        auto restore = qScopeGuard([] {
            AppearanceStyle::apply({}, QString());
        });
        QString error;

        QVERIFY2(AppearanceStyle::apply({}, selected, &error), qPrintable(error));
        auto *style = AppearanceStyle::installed();
        QVERIFY(style);
        QCOMPARE(style->baseStyle()->objectName().toLower(), selected.toLower());

        QVERIFY(AppearanceStyle::apply({}, QString(), &error));
        QCOMPARE(style->baseStyle()->objectName().toLower(), initial.toLower());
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

    void customRadiusRoundsButtonBackgrounds()
    {
        AppearanceStyle style(new SolidStyle);
        AppearanceStyle::Options options;
        options.radius = 8;
        style.setOptions(options);
        QImage image(24, 24, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        QStyleOption option;
        option.rect = image.rect();

        style.drawPrimitive(QStyle::PE_PanelButtonCommand, &option, &painter);
        painter.end();

        QVERIFY(image.pixelColor(0, 0).alpha() == 0);
        QCOMPARE(image.pixelColor(12, 12), QColor(Qt::red));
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
