// SPDX-License-Identifier: GPL-3.0-or-later

#include <KIconLoader>
#include <KIconTheme>
#include <QFile>
#include <QImage>
#include <QImageReader>
#include <QPalette>
#include <QStandardPaths>
#include <QTest>

class ApplicationIconTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        KIconTheme::forceThemeForTests(QStringLiteral("opusfm-accent-test"));
    }

    void keepsBrandColour()
    {
        KIconLoader loader;
        QPalette palette;
        palette.setColor(QPalette::Accent, QColor(210, 45, 50));
        palette.setColor(QPalette::Highlight, QColor(210, 45, 50));
        palette.setColor(QPalette::WindowText, QColor(210, 45, 50));
        loader.setCustomPalette(palette);
        const QImage red = loader.loadIcon(QStringLiteral("org.kde.opusfilemanager"), KIconLoader::NoGroup, 256).toImage();
        QVERIFY(!red.isNull());

        palette.setColor(QPalette::Accent, QColor(30, 180, 90));
        palette.setColor(QPalette::Highlight, QColor(30, 180, 90));
        palette.setColor(QPalette::WindowText, QColor(30, 180, 90));
        loader.setCustomPalette(palette);
        const QImage green = loader.loadIcon(QStringLiteral("org.kde.opusfilemanager"), KIconLoader::NoGroup, 256).toImage();
        QVERIFY(!green.isNull());

        // The folder is the brand blue whatever the accent or text colour.
        for (const QImage &image : {red, green}) {
            QVERIFY(isBrandBlue(image.pixelColor(30, 145)));
            // The lens: a ring cut out of the folder around a blue centre.
            QVERIFY(image.pixelColor(128, 120).alpha() == 0);
            QVERIFY(isBrandBlue(image.pixelColor(128, 160)));
            // The gap between the tab and the folder body.
            QVERIFY(image.pixelColor(128, 88).alpha() == 0);
        }
    }

    void occupiesDesktopIconSize()
    {
        KIconLoader loader;
        const QImage image = loader.loadIcon(QStringLiteral("org.kde.opusfilemanager"), KIconLoader::NoGroup, 48).toImage();
        QVERIFY(!image.isNull());
        const QRect bounds = opaqueBounds(image);
        QVERIFY(bounds.width() >= 40);
        QVERIFY(bounds.height() >= 35);
    }

    void smallSizesUseTheScalableIcon_data()
    {
        QTest::addColumn<int>("size");
        QTest::newRow("16") << 16;
        QTest::newRow("22") << 22;
        QTest::newRow("32") << 32;
    }

    void smallSizesUseTheScalableIcon()
    {
        QFETCH(int, size);
        KIconLoader loader;
        const QString path = loader.iconPath(QStringLiteral("org.kde.opusfilemanager"), -size);
        QVERIFY2(path.endsWith(QStringLiteral("/scalable/apps/org.kde.opusfilemanager.svg")), qPrintable(path));

        const QImage image = loader.loadIcon(QStringLiteral("org.kde.opusfilemanager"), KIconLoader::NoGroup, size).toImage();
        QCOMPARE(image.size(), QSize(size, size));
        const QRect bounds = opaqueBounds(image);
        QVERIFY(bounds.width() >= size * 7 / 8);
        QVERIFY(bounds.height() >= size * 3 / 4);
        QVERIFY(isBrandBlue(image.pixelColor(size * 2 / 16, size * 12 / 16)));

        // The ring stays open at small sizes.
        bool hasHole = false;
        for (int y = size * 7 / 16; y < size * 13 / 16; ++y) {
            for (int x = size * 5 / 16; x < size * 11 / 16; ++x) {
                hasHole |= image.pixelColor(x, y).alpha() < 64;
            }
        }
        QVERIFY(hasHole);
    }

    void symbolicIconFollowsTextColour()
    {
        KIconLoader loader;
        const QString path = loader.iconPath(QStringLiteral("org.kde.opusfilemanager-symbolic"), -16);
        QVERIFY2(path.endsWith(QStringLiteral("/symbolic/apps/org.kde.opusfilemanager-symbolic.svg")), qPrintable(path));

        QPalette palette;
        palette.setColor(QPalette::WindowText, QColor(200, 30, 40));
        palette.setColor(QPalette::Text, QColor(200, 30, 40));
        loader.setCustomPalette(palette);
        const QImage image = loader.loadIcon(QStringLiteral("org.kde.opusfilemanager-symbolic"), KIconLoader::NoGroup, 16).toImage();
        QVERIFY(!image.isNull());
        // The tray uses the symbolic icon, so it follows the panel's text colour
        // rather than the blue of the application icon.
        const QColor body = image.pixelColor(2, 12);
        QCOMPARE(body.alpha(), 255);
        QVERIFY(body.red() > 180 && body.green() < 60);
        // The ring is cut out of the body, so the background shows through.
        QVERIFY(image.pixelColor(8, 7).alpha() < 128);
    }

    void logosDrawTheMarkInBrandBlue_data()
    {
        QTest::addColumn<QString>("file");
        QTest::newRow("light") << QStringLiteral(":/branding/plasma-opus-logo.svg");
        QTest::newRow("dark") << QStringLiteral(":/branding/plasma-opus-logo-dark.svg");
    }

    void logosDrawTheMarkInBrandBlue()
    {
        QFETCH(QString, file);
        const QImage image = QImageReader(file).read();
        QVERIFY(!image.isNull());
        // The folder body beside the lens.
        QVERIFY(isBrandBlue(image.pixelColor(20, 120)));
    }

    void logosSuitTheirBackgrounds_data()
    {
        QTest::addColumn<QString>("file");
        QTest::addColumn<bool>("dark");
        QTest::newRow("light") << QStringLiteral(":/branding/plasma-opus-logo.svg") << false;
        QTest::newRow("dark") << QStringLiteral(":/branding/plasma-opus-logo-dark.svg") << true;
    }

    void logosSuitTheirBackgrounds()
    {
        QFETCH(QString, file);
        QFETCH(bool, dark);

        QFile source(file);
        QVERIFY(source.open(QIODevice::ReadOnly));
        const QByteArray svg = source.readAll();
        QVERIFY(svg.contains("SPDX-License-Identifier: GPL-3.0-or-later"));
        QVERIFY(svg.contains("<title>Plasma Opus File Manager</title>"));
        // The wordmark is outlined, so it renders without the font installed.
        QVERIFY(!svg.contains("<text"));

        QImageReader reader(file);
        QCOMPARE(reader.size(), QSize(768, 160));
        const QImage image = reader.read();
        QVERIFY2(!image.isNull(), qPrintable(reader.errorString()));

        // "Plasma" and "File Manager" use the variant's text colour.
        qreal lightness = 0;
        int count = 0;
        int qualifierPixels = 0;
        for (int y = 30; y < 151; ++y) {
            for (int x = 180; x < 495; ++x) {
                const QColor c = image.pixelColor(x, y);
                qualifierPixels += y >= 120 && c.alpha() > 128;
                if (c.alpha() == 255) {
                    lightness += c.lightnessF();
                    ++count;
                }
            }
        }
        QVERIFY(count > 1000);
        QVERIFY(qualifierPixels > 250);
        lightness /= count;
        QVERIFY2(dark ? lightness > 0.9 : lightness < 0.2, qPrintable(QString::number(lightness)));
    }

private:
    static bool isBrandBlue(const QColor &c)
    {
        const QColor blue(0x3d, 0xae, 0xe9);
        return c.alpha() == 255 && qAbs(c.red() - blue.red()) <= 2 && qAbs(c.green() - blue.green()) <= 2 && qAbs(c.blue() - blue.blue()) <= 2;
    }

    static QRect opaqueBounds(const QImage &image)
    {
        QRect bounds;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                if (image.pixelColor(x, y).alpha() > 0) {
                    bounds |= QRect(x, y, 1, 1);
                }
            }
        }
        return bounds;
    }
};

QTEST_MAIN(ApplicationIconTest)

#include "applicationicontest.moc"
