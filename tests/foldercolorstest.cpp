// SPDX-License-Identifier: GPL-3.0-or-later

#include "foldercolors.h"
#include "colorschemes.h"
#include "effectiveappearance.h"
#include "foldercolorrules.h"
#include "foldermetadata.h"
#include "labelcolor.h"
#include "settings.h"
#include "symbolicicon.h"
#include "testicontheme.h"

#include <KFileItem>
#include <KIconUtils>
#include <QDir>
#include <QGuiApplication>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QScopeGuard>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include <cstdlib>
#include <sys/stat.h>

using namespace TestIconTheme;

namespace
{
const QColor VariantColor = Qt::yellow;
const QColor Accent(0x2e, 0xcc, 0x71);

/// Sets the application palette's accent for the rest of the scope.
auto withAccent(const QColor &accent)
{
    const QPalette original = QGuiApplication::palette();
    QPalette palette = original;
    palette.setColor(QPalette::Accent, accent);
    QGuiApplication::setPalette(palette);
    return qScopeGuard([original] {
        QGuiApplication::setPalette(original);
    });
}

QColor pixelAt(const QIcon &icon, int size, int x, int y, QIcon::Mode mode)
{
    return icon.pixmap(QSize(size, size), mode).toImage().pixelColor(x, y);
}

QColor pixelAt(const QIcon &icon, int size, int x, int y)
{
    return pixelAt(icon, size, x, y, QIcon::Normal);
}
}

class FolderColorsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_themeDir.isValid());
        QVERIFY(writeIcon(m_themeDir.path(), 16, QStringLiteral("folder-red"), VariantColor));
        QVERIFY(writeIcon(m_themeDir.path(), 48, QStringLiteral("folder-red"), VariantColor));
        QVERIFY(install(m_themeDir.path(),
                        {QStringLiteral("folder-documents"), QStringLiteral("text-plain"), QStringLiteral("user-home")},
                        {QStringLiteral("folder")},
                        {QStringLiteral("emblem")}));
    }

    void init()
    {
        // Most tests check the theme's own colours; the accent tests turn this back on.
        Settings::setFolderIconsFollowAccent(false);
    }

    void cleanup()
    {
        Settings::self()->setDefaults();
        FolderColors::clearCache();
    }

    void recognisesFolderIconNames()
    {
        for (const char *name : {"folder", "folder-documents", "folder-locked", "inode-directory", "user-home", "user-desktop"}) {
            QVERIFY2(FolderColors::isFolderIconName(QString::fromLatin1(name)), name);
        }
        for (const char *name : {"", "text-plain", "user-trash", "network-workgroup", "drive-harddisk"}) {
            QVERIFY2(!FolderColors::isFolderIconName(QString::fromLatin1(name)), name);
        }
    }

    void folderIconsFollowAccent()
    {
        Settings::setFolderIconsFollowAccent(true);
        const auto restore = withAccent(Accent);
        const QIcon folder = QIcon::fromTheme(QStringLiteral("folder"));
        QCOMPARE(colorAt(FolderColors::followAccent(folder, QStringLiteral("folder")), 48), Accent);
        QCOMPARE(colorAt(FolderColors::followAccent(folder, QStringLiteral("folder")), 48, 2.0), Accent);
        const QIcon home = QIcon::fromTheme(QStringLiteral("user-home"));
        QCOMPARE(colorAt(FolderColors::followAccent(home, QStringLiteral("user-home")), 48), Accent);
        for (const FolderColors::Style style :
             {FolderColors::Style::Icon, FolderColors::Style::Badge, FolderColors::Style::Name, FolderColors::Style::Hidden}) {
            QCOMPARE(colorAt(FolderColors::decorate(folder, QStringLiteral("folder"), {}, QColor(), style), 48), Accent);
        }
        QCOMPARE(colorAt(FolderColors::decorate(folder, QStringLiteral("folder"), {}, Qt::magenta, FolderColors::Style::Name), 48), Accent);

        const QIcon symbolic = SymbolicIcon::fromTheme(QStringLiteral("folder"));
        QCOMPARE(colorAt(FolderColors::decorate(symbolic, QStringLiteral("folder"), {}, QColor(), FolderColors::Style::Icon), 16), Accent);

        const QIcon overlay = KIconUtils::addOverlays(folder, {QStringLiteral("emblem")});
        const QIcon emblems = FolderColors::decorate(overlay, QStringLiteral("folder"), {QStringLiteral("emblem")}, QColor(), FolderColors::Style::Icon);
        QCOMPARE(pixelAt(emblems, 48, 2, 2), Accent);
        bool emblemVisible = false;
        const QImage image = emblems.pixmap(48).toImage();
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                emblemVisible |= image.pixelColor(x, y) == EmblemColor;
            }
        }
        QVERIFY2(emblemVisible, "emblems keep their own colour");

        const auto changed = withAccent(Qt::darkMagenta);
        QCOMPARE(colorAt(FolderColors::followAccent(folder, QStringLiteral("folder")), 48), QColor(Qt::darkMagenta));
    }

    void accentLeavesOtherIconsAlone()
    {
        Settings::setFolderIconsFollowAccent(true);
        const auto restore = withAccent(Accent);
        const QIcon text = QIcon::fromTheme(QStringLiteral("text-plain"));
        QCOMPARE(FolderColors::followAccent(text, QStringLiteral("text-plain")).cacheKey(), text.cacheKey());
        QVERIFY(FolderColors::followAccent(QIcon(), QStringLiteral("folder")).isNull());

        QPixmap thumbnail(48, 48);
        thumbnail.fill(Qt::cyan);
        const QIcon preview(thumbnail);
        QCOMPARE(FolderColors::decorate(preview, QStringLiteral("folder"), {}, QColor(), FolderColors::Style::Icon).cacheKey(), preview.cacheKey());

        const QIcon folder = QIcon::fromTheme(QStringLiteral("folder"));
        const auto clearLayer = qScopeGuard([] {
            EffectiveAppearance::setLayer({});
        });
        EffectiveAppearance::setLayer({{QStringLiteral("FolderIconsFollowAccent"), false}});
        QVERIFY2(FolderColors::followAccent(folder, QStringLiteral("folder")).cacheKey() == folder.cacheKey(), "a workspace's appearance can turn it off");
        EffectiveAppearance::setLayer({});

        Settings::setFolderIconsFollowAccent(false);
        QCOMPARE(FolderColors::followAccent(folder, QStringLiteral("folder")).cacheKey(), folder.cacheKey());
        QCOMPARE(FolderColors::decorate(folder, QStringLiteral("folder"), {}, QColor(), FolderColors::Style::Icon).cacheKey(), folder.cacheKey());
    }

    void accentKeepsGreysAndTransparency()
    {
        Settings::setFolderIconsFollowAccent(true);
        const auto restore = withAccent(Accent);
        QPixmap source(16, 16);
        source.fill(Qt::transparent);
        QPainter painter(&source);
        painter.fillRect(QRect(0, 0, 8, 16), QColor(200, 40, 50));
        painter.fillRect(QRect(8, 0, 4, 16), QColor(128, 128, 128));
        painter.end();
        const QIcon accented = FolderColors::followAccent(QIcon(source), QStringLiteral("folder"));
        QCOMPARE(pixelAt(accented, 16, 2, 2), Accent);
        QCOMPARE(pixelAt(accented, 16, 9, 2), QColor(128, 128, 128));
        QCOMPARE(pixelAt(accented, 16, 14, 2).alpha(), 0);
    }

    void accentFollowsSelectionAndDisabledModes()
    {
        Settings::setFolderIconsFollowAccent(true);
        const auto restore = withAccent(Accent);
        const QIcon folder = QIcon::fromTheme(QStringLiteral("folder"));
        const QIcon accented = FolderColors::followAccent(folder, QStringLiteral("folder"));
        const QColor text = QGuiApplication::palette().color(QPalette::HighlightedText);
        const QColor selected = pixelAt(accented, 48, 2, 2, QIcon::Selected);
        const auto blend = [](int accent, int text) {
            return qRound(accent * 0.85 + text * 0.15);
        };
        QVERIFY(std::abs(selected.red() - blend(Accent.red(), text.red())) <= 2);
        QVERIFY(std::abs(selected.green() - blend(Accent.green(), text.green())) <= 2);
        QVERIFY(std::abs(selected.blue() - blend(Accent.blue(), text.blue())) <= 2);
        QCOMPARE(accented.pixmap(48, QIcon::Disabled).toImage(), folder.pixmap(48, QIcon::Disabled).toImage());
    }

    void badgeIsDrawnOnAccentFolder()
    {
        Settings::setFolderIconsFollowAccent(true);
        const auto restore = withAccent(Accent);
        const QColor green = LabelColors::rgb(LabelColor::Green);
        const QIcon folder = QIcon::fromTheme(QStringLiteral("folder"));
        const QIcon badged = FolderColors::decorate(folder, QStringLiteral("folder"), {}, green, FolderColors::Style::Badge);
        QCOMPARE(pixelAt(badged, 48, 2, 2), Accent);
        QCOMPARE(pixelAt(badged, 48, 38, 38), green);

        const QColor red = LabelColors::rgb(LabelColor::Red);
        QCOMPARE(colorAt(FolderColors::decorate(folder, QStringLiteral("folder"), {}, red, FolderColors::Style::Icon), 48), VariantColor);
    }

    void itemsFollowAccentWithoutOwnColour()
    {
        Settings::setFolderIconsFollowAccent(true);
        const auto restore = withAccent(Accent);
        const QIcon icon = QIcon::fromTheme(QStringLiteral("folder"));
        const KFileItem visible(QUrl(QStringLiteral("sftp://host/records/")), QStringLiteral("inode/directory"), S_IFDIR);
        const KFileItem hidden(QUrl(QStringLiteral("sftp://host/.records/")), QStringLiteral("inode/directory"), S_IFDIR);
        const KFileItem file(QUrl(QStringLiteral("sftp://host/records.txt")), QStringLiteral("text/plain"), S_IFREG);
        QCOMPARE(colorAt(FolderColors::decorate(icon, visible), 48), Accent);
        const QColor shaded = colorAt(FolderColors::decorate(icon, hidden), 48);
        QVERIFY(shaded.green() < Accent.green());
        QVERIFY(shaded.green() > shaded.red());
        QCOMPARE(FolderColors::decorate(icon, file).cacheKey(), icon.cacheKey());
    }

    void readsAndCachesFolderColours()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        FolderColors::clearCache();
        QVERIFY(!FolderColors::color(folder.path()).isValid());
        QVERIFY(!FolderColors::color(QString()).isValid());
        QVERIFY(!FolderColors::color(QUrl(QStringLiteral("sftp://host/folder"))).isValid());

        const QColor red = LabelColors::rgb(LabelColor::Red);
        QVERIFY(FolderMetadata::setFolderColor(folder.path(), red.name()));
        QVERIFY2(!FolderColors::color(folder.path()).isValid(), "a cached colour is reused until the cache is cleared or expires");
        FolderColors::clearCache();
        QCOMPARE(FolderColors::color(folder.path()), red);
        QCOMPARE(FolderColors::color(QUrl::fromLocalFile(folder.path())), red);
    }

    void ownColourTakesPrecedenceOverRules()
    {
        const auto restore = qScopeGuard([] {
            Settings::self()->setDefaults();
            FolderColors::clearCache();
        });
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("own/child")));
        QVERIFY(QDir(root.path()).mkpath(QStringLiteral("plain/child")));
        const QColor green = LabelColors::rgb(LabelColor::Green);
        const QColor red = LabelColors::rgb(LabelColor::Red);
        QVERIFY(FolderMetadata::setFolderColor(root.filePath(QStringLiteral("own")), red.name()));
        Settings::setFolderColorRules({FolderColorRules::entry({FolderColorRules::Match::Path, root.path(), green, true})});
        FolderColors::clearCache();
        QCOMPARE(FolderColors::color(root.filePath(QStringLiteral("own"))), red);
        QCOMPARE(FolderColors::color(root.filePath(QStringLiteral("own/child"))), green);
        QCOMPARE(FolderColors::color(root.filePath(QStringLiteral("plain/child"))), green);
        Settings::setFolderColorRules({});
        QCOMPARE(FolderColors::color(root.filePath(QStringLiteral("plain"))), green);
        FolderColors::clearCache();
        QVERIFY2(!FolderColors::color(root.filePath(QStringLiteral("plain"))).isValid(), "rules are read again when the cache is cleared");
        QVERIFY(FolderMetadata::read(root.filePath(QStringLiteral("plain"))).isEmpty());
    }

    void findsThemedFolderVariants()
    {
        const QColor red = LabelColors::rgb(LabelColor::Red);
        QCOMPARE(FolderColors::themedIconName(QStringLiteral("folder"), red), QStringLiteral("folder-red"));
        QCOMPARE(FolderColors::themedIconName(QStringLiteral("inode-directory"), QColor(0xe0, 0x40, 0x50)), QStringLiteral("folder-red"));
        QVERIFY(FolderColors::themedIconName(QStringLiteral("folder"), LabelColors::rgb(LabelColor::Blue)).isEmpty());
        QVERIFY(FolderColors::themedIconName(QStringLiteral("folder-documents"), red).isEmpty());
        QVERIFY(FolderColors::themedIconName(QStringLiteral("folder"), QColor()).isEmpty());
    }

    void iconStyleUsesVariantOrTint()
    {
        const QColor red = LabelColors::rgb(LabelColor::Red);
        const QIcon folder = SymbolicIcon::fromTheme(QStringLiteral("folder"));
        const QIcon colored = FolderColors::decorate(folder, QStringLiteral("folder"), {}, red, FolderColors::Style::Icon);
        QCOMPARE(colorAt(colored, 48), VariantColor);
        QCOMPARE(colorAt(colored, 16), red);
        QCOMPARE(colorAt(colored, 16, 2.0), red);

        const QColor blue = LabelColors::rgb(LabelColor::Blue);
        const QIcon tinted = FolderColors::decorate(folder, QStringLiteral("folder"), {}, blue, FolderColors::Style::Icon);
        const QColor large = colorAt(tinted, 48);
        QVERIFY2(large != RegularColor && large != blue, "full colour icons are partly tinted");
        QCOMPARE(colorAt(tinted, 16), blue);

        const QIcon documents = QIcon::fromTheme(QStringLiteral("folder-documents"));
        QVERIFY(colorAt(FolderColors::decorate(documents, QStringLiteral("folder-documents"), {}, red, FolderColors::Style::Icon), 48) != RegularColor);
    }

    void badgeStyleKeepsIconAndAddsDot()
    {
        const QColor green = LabelColors::rgb(LabelColor::Green);
        const QIcon folder = QIcon::fromTheme(QStringLiteral("folder"));
        const QIcon badged = FolderColors::decorate(folder, QStringLiteral("folder"), {}, green, FolderColors::Style::Badge);
        QCOMPARE(colorAt(badged, 48), RegularColor);
        QCOMPARE(pixelAt(badged, 48, 38, 38), green);
        QCOMPARE(pixelAt(badged, 48, 2, 2), RegularColor);
    }

    void leavesIconsUnchangedWhenNotShown()
    {
        const QColor red = LabelColors::rgb(LabelColor::Red);
        const QIcon folder = QIcon::fromTheme(QStringLiteral("folder"));
        QCOMPARE(FolderColors::decorate(folder, QStringLiteral("folder"), {}, red, FolderColors::Style::Name).cacheKey(), folder.cacheKey());
        QCOMPARE(FolderColors::decorate(folder, QStringLiteral("folder"), {}, red, FolderColors::Style::Hidden).cacheKey(), folder.cacheKey());
        QCOMPARE(FolderColors::decorate(folder, QStringLiteral("folder"), {}, QColor(), FolderColors::Style::Icon).cacheKey(), folder.cacheKey());

        QPixmap thumbnail(48, 48);
        thumbnail.fill(Qt::cyan);
        const QIcon preview(thumbnail);
        QCOMPARE(FolderColors::decorate(preview, QStringLiteral("folder"), {}, red, FolderColors::Style::Icon).cacheKey(), preview.cacheKey());
    }

    void dotIsFilledWithColour()
    {
        const QColor purple = LabelColors::rgb(LabelColor::Purple);
        const QIcon dot = FolderColors::dot(purple);
        QVERIFY(!dot.isNull());
        QCOMPARE(colorAt(dot, 16), purple);
        QVERIFY(FolderColors::dot(QColor()).isNull());
    }

    void shadesDotFoldersButNotFiles()
    {
        const auto restore = qScopeGuard([] {
            Settings::self()->setDefaults();
        });
        const QIcon icon = QIcon::fromTheme(QStringLiteral("folder"));
        const KFileItem hidden(QUrl(QStringLiteral("sftp://host/.records/")), QStringLiteral("inode/directory"), S_IFDIR);
        const KFileItem visible(QUrl(QStringLiteral("sftp://host/records")), QStringLiteral("inode/directory"), S_IFDIR);
        const KFileItem file(QUrl(QStringLiteral("sftp://host/.records")), QStringLiteral("text/plain"), S_IFREG);
        Settings::setFolderColorStyle(Settings::EnumFolderColorStyle::Hidden);
        const QColor original = colorAt(icon, 48);
        const QColor shaded = colorAt(FolderColors::decorate(icon, hidden), 48);
        QVERIFY(shaded.red() < original.red());
        QCOMPARE(shaded.alpha(), original.alpha());
        QCOMPARE(FolderColors::decorate(icon, visible).cacheKey(), icon.cacheKey());
        QCOMPARE(FolderColors::decorate(icon, file).cacheKey(), icon.cacheKey());
        QCOMPARE(FolderColors::shadeHidden(icon, QUrl(QStringLiteral("sftp://host/records/"))).cacheKey(), icon.cacheKey());
        QVERIFY(colorAt(FolderColors::shadeHidden(icon, QUrl(QStringLiteral("sftp://host/.records/"))), 16) != colorAt(icon, 16));
    }

    void shadingKeepsCustomColorAndEmblems()
    {
        const QColor green = LabelColors::rgb(LabelColor::Green);
        const QIcon icon = SymbolicIcon::fromTheme(QStringLiteral("folder"));
        const QIcon badged = FolderColors::decorate(icon, QStringLiteral("folder"), {}, green, FolderColors::Style::Badge);
        const QIcon shaded = FolderColors::shadeHidden(badged, QUrl(QStringLiteral("file:///tmp/.records")));
        const QColor originalBadge = pixelAt(badged, 48, 38, 38);
        const QColor shadedBadge = pixelAt(shaded, 48, 38, 38);
        QVERIFY(shadedBadge.green() > shadedBadge.red());
        QVERIFY(shadedBadge.green() < originalBadge.green());
        const QIcon overlay = KIconUtils::addOverlays(QIcon::fromTheme(QStringLiteral("folder")), {QStringLiteral("emblem")});
        const QIcon hidden = FolderColors::shadeHidden(overlay, QUrl(QStringLiteral("file:///tmp/.records")));
        const QImage original = overlay.pixmap(48).toImage();
        const QImage result = hidden.pixmap(48).toImage();
        QCOMPARE(result.size(), original.size());
        bool emblemVisible = false;
        for (int y = 0; y < result.height(); ++y) {
            for (int x = 0; x < result.width(); ++x) {
                QCOMPARE(result.pixelColor(x, y).alpha(), original.pixelColor(x, y).alpha());
                const QColor pixel = result.pixelColor(x, y);
                emblemVisible |= pixel.green() > pixel.red() && pixel.green() > pixel.blue();
            }
        }
        QVERIFY(emblemVisible);
    }

    void shadingPreservesTransparencyAndModes()
    {
        QPixmap source(16, 16);
        source.fill(Qt::transparent);
        QPainter painter(&source);
        painter.fillRect(QRect(4, 4, 8, 8), QColor(220, 180, 120, 128));
        painter.end();
        const QIcon icon(source);
        const QIcon shaded = FolderColors::shadeHidden(icon, QUrl(QStringLiteral("sftp://host/.cache")));
        for (const QIcon::Mode mode : {QIcon::Normal, QIcon::Disabled, QIcon::Selected}) {
            const QImage original = icon.pixmap(QSize(16, 16), 2.0, mode).toImage();
            const QImage result = shaded.pixmap(QSize(16, 16), 2.0, mode).toImage();
            QCOMPARE(result.size(), original.size());
            for (int y = 0; y < result.height(); ++y) {
                for (int x = 0; x < result.width(); ++x) {
                    QCOMPARE(result.pixelColor(x, y).alpha(), original.pixelColor(x, y).alpha());
                }
            }
        }
    }

    void dotFoldersHaveConsistentDarkerIconsAtAllSizes()
    {
        QPixmap source(48, 48);
        source.fill(QColor(240, 240, 240));
        const QIcon icon(source);
        const QIcon shaded = FolderColors::shadeHidden(icon, QUrl(QStringLiteral("file:///tmp/.records")));
        const QColor small = colorAt(shaded, 16);
        const QColor large = colorAt(shaded, 48);
        QVERIFY(small.red() <= 144);
        QVERIFY(small.red() >= 120);
        QCOMPARE(small, large);
        QCOMPARE(small.red(), small.green());
        QCOMPARE(small.green(), small.blue());
        QVERIFY(ColorSchemes::contrastRatio(small, QColor(35, 38, 41)) >= 3.0);
    }

    void followsConfiguredStyleForItems()
    {
        const auto restore = qScopeGuard([] {
            Settings::self()->setDefaults();
        });
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        const QColor yellow = LabelColors::rgb(LabelColor::Yellow);
        QVERIFY(FolderMetadata::setFolderColor(folder.path(), yellow.name()));
        FolderColors::clearCache();
        const KFileItem item(QUrl::fromLocalFile(folder.path()), QStringLiteral("inode/directory"), S_IFDIR);
        QVERIFY(item.isDir());
        const QIcon icon = QIcon::fromTheme(QStringLiteral("folder"));

        Settings::setFolderColorStyle(Settings::EnumFolderColorStyle::Hidden);
        QCOMPARE(FolderColors::configured(), FolderColors::Style::Hidden);
        QCOMPARE(FolderColors::decorate(icon, item).cacheKey(), icon.cacheKey());
        QVERIFY(!FolderColors::nameColor(item, Qt::white).isValid());

        Settings::setFolderColorStyle(Settings::EnumFolderColorStyle::Badge);
        QVERIFY(FolderColors::decorate(icon, item).cacheKey() != icon.cacheKey());
        QVERIFY(!FolderColors::nameColor(item, Qt::white).isValid());

        Settings::setFolderColorStyle(Settings::EnumFolderColorStyle::Name);
        QCOMPARE(FolderColors::decorate(icon, item).cacheKey(), icon.cacheKey());
        const QColor name = FolderColors::nameColor(item, Qt::white);
        QVERIFY(name.isValid());
        QVERIFY2(name != yellow, "light folder colours are darkened to stay readable on a light background");

        const KFileItem file(QUrl::fromLocalFile(folder.filePath(QStringLiteral("file.txt"))), QStringLiteral("text/plain"), S_IFREG);
        QVERIFY(!FolderColors::nameColor(file, Qt::white).isValid());
    }

private:
    QTemporaryDir m_themeDir;
};

QTEST_MAIN(FolderColorsTest)
#include "foldercolorstest.moc"
