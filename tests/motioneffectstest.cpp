// SPDX-License-Identifier: GPL-3.0-or-later

#include "motioneffects.h"
#include "appearancestyle.h"
#include "filterbar.h"

#include <KConfigGroup>
#include <KMessageWidget>
#include <KSharedConfig>

#include <QLineEdit>
#include <QStandardPaths>
#include <QTest>
#include <QVBoxLayout>

class MotionEffectsTest : public QObject
{
    Q_OBJECT

private:
    struct Window {
        QWidget widget;
        QLineEdit *bar = new QLineEdit(&widget);
        KMessageWidget *message = new KMessageWidget(QStringLiteral("Saved."), &widget);
        FilterBar *filter = new FilterBar(&widget);

        Window()
        {
            auto *layout = new QVBoxLayout(&widget);
            layout->addWidget(bar);
            layout->addWidget(message);
            layout->addWidget(filter);
            layout->addStretch();
            bar->hide();
            message->hide();
            widget.resize(400, 300);
        }
    };

    static void setAnimations(AppearanceStyle::Animations animations)
    {
        AppearanceStyle::Options options;
        options.animations = animations;
        AppearanceStyle::apply(options);
    }

    static KConfigGroup plasma()
    {
        return KSharedConfig::openConfig(QStringLiteral("kdeglobals"))->group(QStringLiteral("KDE"));
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void cleanup()
    {
        plasma().deleteEntry("AnimationDurationFactor");
        AppearanceStyle::apply(AppearanceStyle::Options());
    }

    void followsTheAnimationsSettingAndPlasma()
    {
        Window window;
        setAnimations(AppearanceStyle::Animations::FollowPlasma);
        const int movement = MotionEffects::duration(&window.widget, Motion::Kind::Movement);
        QVERIFY(movement > 0);
        QVERIFY(MotionEffects::duration(&window.widget, Motion::Kind::Fade) > 0);

        // Reduced keeps shorter fades but no movement.
        setAnimations(AppearanceStyle::Animations::Reduced);
        QCOMPARE(MotionEffects::duration(&window.widget, Motion::Kind::Movement), 0);
        const int fade = MotionEffects::duration(&window.widget, Motion::Kind::Fade);
        QVERIFY(fade > 0);
        QVERIFY(fade < movement);

        setAnimations(AppearanceStyle::Animations::Off);
        QCOMPARE(MotionEffects::duration(&window.widget, Motion::Kind::Movement), 0);
        QCOMPARE(MotionEffects::duration(&window.widget, Motion::Kind::Fade), 0);

        // Plasma's instant animation speed turns motion off whatever the setting.
        setAnimations(AppearanceStyle::Animations::FollowPlasma);
        plasma().writeEntry("AnimationDurationFactor", 0.0);
        QCOMPARE(MotionEffects::duration(&window.widget, Motion::Kind::Movement), 0);
        QCOMPARE(MotionEffects::duration(&window.widget, Motion::Kind::Fade), 0);
        plasma().writeEntry("AnimationDurationFactor", 0.5);
        QVERIFY(MotionEffects::duration(&window.widget, Motion::Kind::Movement) > 0);
    }

    void revealGrowsOpen()
    {
        setAnimations(AppearanceStyle::Animations::FollowPlasma);
        Window window;
        window.widget.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window.widget));
        window.bar->setMaximumHeight(200);

        MotionEffects::reveal(window.bar);
        QVERIFY(window.bar->isVisible());
        QVERIFY(MotionEffects::isRevealing(window.bar));
        QVERIFY(window.bar->maximumHeight() < window.bar->sizeHint().height());
        // The bar is usable while it opens.
        window.bar->setFocus();
        QTRY_VERIFY(window.bar->hasFocus());
        QTRY_VERIFY(!MotionEffects::isRevealing(window.bar));
        QCOMPARE(window.bar->maximumHeight(), 200);
        QTRY_COMPARE(window.bar->height(), window.bar->sizeHint().height());

        // Revealing a shown bar changes nothing.
        MotionEffects::reveal(window.bar);
        QVERIFY(!MotionEffects::isRevealing(window.bar));
    }

    void hidingIsImmediate()
    {
        setAnimations(AppearanceStyle::Animations::FollowPlasma);
        Window window;
        window.widget.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window.widget));

        MotionEffects::reveal(window.bar);
        QVERIFY(MotionEffects::isRevealing(window.bar));
        MotionEffects::conceal(window.bar);
        QVERIFY(window.bar->isHidden());
        QVERIFY(!MotionEffects::isRevealing(window.bar));
        QCOMPARE(window.bar->maximumHeight(), QWIDGETSIZE_MAX);

        // Opened again at once, it reveals from the start.
        MotionEffects::reveal(window.bar);
        QVERIFY(MotionEffects::isRevealing(window.bar));
        MotionEffects::reveal(window.bar);
        QTRY_VERIFY(!MotionEffects::isRevealing(window.bar));
        QCOMPARE(window.bar->maximumHeight(), QWIDGETSIZE_MAX);
    }

    void showsAtOnceWithoutMotion_data()
    {
        QTest::addColumn<int>("animations");
        QTest::addColumn<bool>("windowShown");
        QTest::newRow("reduced") << int(AppearanceStyle::Animations::Reduced) << true;
        QTest::newRow("off") << int(AppearanceStyle::Animations::Off) << true;
        QTest::newRow("hidden window") << int(AppearanceStyle::Animations::FollowPlasma) << false;
    }

    void showsAtOnceWithoutMotion()
    {
        QFETCH(int, animations);
        QFETCH(bool, windowShown);
        setAnimations(AppearanceStyle::Animations(animations));
        Window window;
        if (windowShown) {
            window.widget.show();
            QVERIFY(QTest::qWaitForWindowExposed(&window.widget));
        }
        MotionEffects::reveal(window.bar);
        QVERIFY(!window.bar->isHidden());
        QVERIFY(!MotionEffects::isRevealing(window.bar));
        QCOMPARE(window.bar->maximumHeight(), QWIDGETSIZE_MAX);
    }

    void messagesSlideOnlyWithMovement()
    {
        setAnimations(AppearanceStyle::Animations::Reduced);
        Window window;
        window.widget.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window.widget));
        MotionEffects::showMessage(window.message);
        QVERIFY(window.message->isVisible());
        QVERIFY(!window.message->isShowAnimationRunning());
        MotionEffects::hideMessage(window.message);
        QVERIFY(window.message->isHidden());
        QVERIFY(!window.message->isHideAnimationRunning());

        setAnimations(AppearanceStyle::Animations::FollowPlasma);
        MotionEffects::showMessage(window.message);
        QVERIFY(window.message->isShowAnimationRunning());
        QTRY_VERIFY(!window.message->isShowAnimationRunning());
        QVERIFY(window.message->isVisible());
    }

    void filterBarGrowsOpenAndClosesAtOnce()
    {
        setAnimations(AppearanceStyle::Animations::FollowPlasma);
        Window window;
        window.widget.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window.widget));
        auto *text = window.filter->findChild<QLineEdit *>();
        QVERIFY(text);

        window.filter->open(QStringLiteral("a"));
        QVERIFY(window.filter->isVisible());
        QVERIFY(MotionEffects::isRevealing(window.filter));
        QCOMPARE(text->text(), QStringLiteral("a"));
        QTRY_VERIFY(text->hasFocus());
        window.filter->close();
        QVERIFY(window.filter->isHidden());
        QVERIFY(!MotionEffects::isRevealing(window.filter));
        QVERIFY(text->text().isEmpty());

        setAnimations(AppearanceStyle::Animations::Off);
        window.filter->open();
        QVERIFY(window.filter->isVisible());
        QVERIFY(!MotionEffects::isRevealing(window.filter));
    }
};

QTEST_MAIN(MotionEffectsTest)

#include "motioneffectstest.moc"
