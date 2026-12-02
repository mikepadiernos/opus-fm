// SPDX-License-Identifier: GPL-3.0-or-later

#include "folderview.h"
#include "gallerywindow.h"
#include "imagecomparison.h"
#include "imagecomparisonview.h"
#include "mainwindow.h"
#include "pane.h"
#include "settings.h"

#include <KActionCollection>
#include <KSharedConfig>

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGraphicsView>
#include <QImage>
#include <QLabel>
#include <QListWidget>
#include <QMouseEvent>
#include <QPointer>
#include <QPushButton>
#include <QShortcut>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

class GalleryComparisonUiTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_root;
    QHash<QString, QByteArray> m_bytes;
    QHash<QString, QDateTime> m_modified;

    QString path(const QString &name) const
    {
        return QDir(m_root.path()).filePath(name);
    }

    QUrl url(const QString &name) const
    {
        return QUrl::fromLocalFile(path(name));
    }

    QList<QUrl> images() const
    {
        return {url(QStringLiteral("alpha.png")), url(QStringLiteral("beta.png")), url(QStringLiteral("gamma.png"))};
    }

    static ImageComparisonView *comparisonOf(GalleryWindow *gallery)
    {
        return gallery->findChild<ImageComparisonView *>(QStringLiteral("galleryComparison"));
    }

    static void trigger(GalleryWindow *gallery, const QString &name)
    {
        auto *shortcut = gallery->findChild<QShortcut *>(name);
        QVERIFY2(shortcut, qPrintable(name));
        Q_EMIT shortcut->activated();
    }

    static QPushButton *button(QWidget *parent, const QString &name)
    {
        return parent->findChild<QPushButton *>(name);
    }

    /// Opens a gallery over the three test images and waits until it is shown.
    static GalleryWindow *openGallery(const QList<QUrl> &urls, const QSet<QUrl> &videos, int index)
    {
        auto *gallery = new GalleryWindow(urls, videos, index);
        gallery->resize(1000, 700);
        gallery->show();
        if (!QTest::qWaitForWindowExposed(gallery)) {
            delete gallery;
            return nullptr;
        }
        return gallery;
    }

    static bool bothLoaded(ImageComparisonView *comparison)
    {
        return !comparison->image(ImageComparisonView::Left).isNull() && !comparison->image(ImageComparisonView::Right).isNull();
    }

    /// The image point at the centre of @p view, relative to the image's size.
    static QPointF shownCentre(QGraphicsView *view, const QImage &image)
    {
        const QPointF point = view->viewportTransform().inverted().map(QRectF(view->viewport()->rect()).center());
        return ImageComparison::relativeCentre(image.size(), point);
    }

    static void sendMouse(QWidget *widget, QEvent::Type type, const QPoint &pos, Qt::MouseButton button, Qt::MouseButtons buttons)
    {
        QMouseEvent event(type, QPointF(pos), QPointF(widget->mapToGlobal(pos)), button, buttons, Qt::NoModifier);
        QApplication::sendEvent(widget, &event);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        // Two sizes with the same aspect ratio, so linked views can be matched by position.
        const QList<std::tuple<QString, QSize, QColor>> files = {
            {QStringLiteral("alpha.png"), QSize(200, 100), Qt::red},
            {QStringLiteral("beta.png"), QSize(100, 50), Qt::blue},
            {QStringLiteral("gamma.png"), QSize(200, 100), Qt::green},
        };
        for (const auto &[name, size, colour] : files) {
            QImage image(size, QImage::Format_RGB32);
            image.fill(colour);
            // A gradient gives each pixel a distinct place, as in a photo.
            for (int x = 0; x < size.width(); ++x) {
                image.setPixelColor(x, size.height() / 2, QColor(x % 256, 0, 0));
            }
            QVERIFY(image.save(path(name)));
        }
        QFile text(path(QStringLiteral("notes.txt")));
        QVERIFY(text.open(QIODevice::WriteOnly));
        text.write("notes");
        text.close();
        for (const QString &name : {QStringLiteral("alpha.png"), QStringLiteral("beta.png"), QStringLiteral("gamma.png")}) {
            QFile file(path(name));
            QVERIFY(file.open(QIODevice::ReadOnly));
            m_bytes.insert(name, file.readAll());
            m_modified.insert(name, QFileInfo(path(name)).lastModified());
        }
    }

    void init()
    {
        Settings::self()->setDefaults();
        KSharedConfig::openStateConfig()->deleteGroup(QStringLiteral("Session"));
        KSharedConfig::openStateConfig()->sync();
    }

    void cleanupTestCase()
    {
        // Comparing only reads the images.
        for (auto it = m_bytes.cbegin(); it != m_bytes.cend(); ++it) {
            QFile file(path(it.key()));
            QVERIFY(file.open(QIODevice::ReadOnly));
            QCOMPARE(file.readAll(), it.value());
            QCOMPARE(QFileInfo(path(it.key())).lastModified(), m_modified.value(it.key()));
        }
    }

    void comparisonNeedsTwoImages()
    {
        QPointer<GalleryWindow> single = openGallery({url(QStringLiteral("alpha.png"))}, {}, 0);
        QVERIFY(single);
        auto *compare = button(single, QStringLiteral("galleryCompare"));
        QVERIFY(compare);
        QVERIFY(!compare->isEnabled());
        QVERIFY(!single->startComparison());
        QVERIFY(!single->isComparing());
        delete single;

        // A video is not compared; it does not exist, so no player is created.
        const QUrl video = url(QStringLiteral("missing.mp4"));
        QPointer<GalleryWindow> mixed = openGallery({url(QStringLiteral("alpha.png")), video}, {video}, 0);
        QVERIFY(mixed);
        QVERIFY(!button(mixed, QStringLiteral("galleryCompare"))->isEnabled());
        QVERIFY(!mixed->startComparison());
        QVERIFY(comparisonOf(mixed)->isHidden());
        delete mixed;
    }

    void comparesTheCurrentAndNextImages()
    {
        QPointer<GalleryWindow> gallery = openGallery(images(), {}, 1);
        QVERIFY(gallery);
        ImageComparisonView *comparison = comparisonOf(gallery);
        QVERIFY(comparison);
        QVERIFY(button(gallery, QStringLiteral("galleryCompare"))->isEnabled());
        QVERIFY(gallery->startComparison());
        QVERIFY(gallery->isComparing());
        QVERIFY(button(gallery, QStringLiteral("galleryCompare"))->isChecked());
        QCOMPARE(comparison->url(ImageComparisonView::Left), url(QStringLiteral("beta.png")));
        QCOMPARE(comparison->url(ImageComparisonView::Right), url(QStringLiteral("gamma.png")));
        QTRY_VERIFY(bothLoaded(comparison));
        QCOMPARE(comparison->image(ImageComparisonView::Left).size(), QSize(100, 50));
        QVERIFY(comparison->isVisible());
        QVERIFY(!gallery->findChild<QGraphicsView *>(QStringLiteral("galleryView"))->isVisible());
        QVERIFY(!gallery->findChild<QWidget *>(QStringLiteral("galleryEditsBar"))->isVisible());
        QVERIFY(!button(gallery, QStringLiteral("galleryInformation"))->isEnabled());
        QVERIFY(!button(gallery, QStringLiteral("gallerySlideshow"))->isEnabled());
        QVERIFY(comparison->isLinked());
        QCOMPARE(comparison->viewport(ImageComparisonView::Left), ImageComparison::Viewport());
        delete gallery;

        // The last image is compared with the one before it.
        gallery = openGallery(images(), {}, 2);
        QVERIFY(gallery);
        trigger(gallery, QStringLiteral("gallery_compare"));
        QVERIFY(gallery->isComparing());
        comparison = comparisonOf(gallery);
        QCOMPARE(comparison->url(ImageComparisonView::Left), url(QStringLiteral("gamma.png")));
        QCOMPARE(comparison->url(ImageComparisonView::Right), url(QStringLiteral("beta.png")));
        delete gallery;
    }

    void comparesTheTwoMarkedImages()
    {
        QPointer<GalleryWindow> gallery = openGallery(images(), {}, 1);
        QVERIFY(gallery);
        auto *filmstrip = gallery->findChild<QListWidget *>(QStringLiteral("galleryFilmstrip"));
        QVERIFY(filmstrip);
        filmstrip->item(0)->setCheckState(Qt::Checked);
        filmstrip->item(2)->setCheckState(Qt::Checked);
        QVERIFY(gallery->startComparison());
        ImageComparisonView *comparison = comparisonOf(gallery);
        QCOMPARE(comparison->url(ImageComparisonView::Left), url(QStringLiteral("alpha.png")));
        QCOMPARE(comparison->url(ImageComparisonView::Right), url(QStringLiteral("gamma.png")));
        QCOMPARE(filmstrip->currentRow(), 0);
        delete gallery;
    }

    void linkedViewsZoomRotateAndPanTogether()
    {
        QPointer<GalleryWindow> gallery = openGallery(images(), {}, 0);
        QVERIFY(gallery);
        QVERIFY(gallery->startComparison());
        ImageComparisonView *comparison = comparisonOf(gallery);
        QTRY_VERIFY(bothLoaded(comparison));
        auto *left = gallery->findChild<QGraphicsView *>(QStringLiteral("comparisonLeftView"));
        auto *right = gallery->findChild<QGraphicsView *>(QStringLiteral("comparisonRightView"));
        QVERIFY(left && right);
        QTRY_VERIFY(left->isVisible() && right->isVisible());

        // Each image is fitted to its own view, so both fill the same width.
        const qreal leftWidth = left->transform().map(QLineF(0, 0, 200, 0)).length();
        const qreal rightWidth = right->transform().map(QLineF(0, 0, 100, 0)).length();
        QVERIFY2(qAbs(leftWidth - rightWidth) < 2, qPrintable(QStringLiteral("%1 %2").arg(leftWidth).arg(rightWidth)));

        for (int i = 0; i < 6; ++i) {
            trigger(gallery, QStringLiteral("gallery_zoom_in"));
        }
        const ImageComparison::Viewport zoomed = comparison->viewport(ImageComparisonView::Left);
        QVERIFY(zoomed.zoom > 3.5 && zoomed.zoom < 4);
        QCOMPARE(comparison->viewport(ImageComparisonView::Right), zoomed);

        button(gallery, QStringLiteral("comparisonRotateRight"))->click();
        QCOMPARE(comparison->viewport(ImageComparisonView::Left).rotation, 90);
        QCOMPARE(comparison->viewport(ImageComparisonView::Right).rotation, 90);
        QVERIFY(qAbs(right->transform().m12()) > 0.01);
        trigger(gallery, QStringLiteral("gallery_rotate"));
        QCOMPARE(comparison->viewport(ImageComparisonView::Right).rotation, 180);
        button(gallery, QStringLiteral("comparisonRotateLeft"))->click();
        button(gallery, QStringLiteral("comparisonRotateLeft"))->click();
        QCOMPARE(comparison->viewport(ImageComparisonView::Left).rotation, 0);
        QCOMPARE(comparison->viewport(ImageComparisonView::Right).rotation, 0);

        // Dragging the left image moves the right one to the same relative place.
        QWidget *viewport = left->viewport();
        const QPoint start = viewport->rect().center();
        const QPoint end = start + QPoint(-150, -60);
        sendMouse(viewport, QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
        sendMouse(viewport, QEvent::MouseMove, (start + end) / 2, Qt::NoButton, Qt::LeftButton);
        sendMouse(viewport, QEvent::MouseMove, end, Qt::NoButton, Qt::LeftButton);
        sendMouse(viewport, QEvent::MouseButtonRelease, end, Qt::LeftButton, Qt::NoButton);
        const QPointF centre = comparison->viewport(ImageComparisonView::Left).centre;
        QVERIFY2(centre.x() > 0.55, qPrintable(QString::number(centre.x())));
        QCOMPARE(comparison->viewport(ImageComparisonView::Right).centre, centre);
        const QPointF shown = shownCentre(right, comparison->image(ImageComparisonView::Right));
        QVERIFY2(qAbs(shown.x() - centre.x()) < 0.02 && qAbs(shown.y() - centre.y()) < 0.02,
                 qPrintable(QStringLiteral("%1,%2 %3,%4").arg(shown.x()).arg(shown.y()).arg(centre.x()).arg(centre.y())));

        trigger(gallery, QStringLiteral("gallery_fit"));
        QCOMPARE(comparison->viewport(ImageComparisonView::Left), ImageComparison::Viewport());
        QCOMPARE(comparison->viewport(ImageComparisonView::Right), ImageComparison::Viewport());
        delete gallery;
    }

    void unlinkedViewsMoveOnTheirOwn()
    {
        QPointer<GalleryWindow> gallery = openGallery(images(), {}, 0);
        QVERIFY(gallery);
        QVERIFY(gallery->startComparison());
        ImageComparisonView *comparison = comparisonOf(gallery);
        QTRY_VERIFY(bothLoaded(comparison));
        auto *link = gallery->findChild<QCheckBox *>(QStringLiteral("comparisonLink"));
        QVERIFY(link && link->isChecked());
        link->setChecked(false);
        QVERIFY(!comparison->isLinked());

        trigger(gallery, QStringLiteral("gallery_zoom_in"));
        QCOMPARE(comparison->activeSide(), ImageComparisonView::Left);
        QCOMPARE(comparison->viewport(ImageComparisonView::Left).zoom, 1.25);
        QCOMPARE(comparison->viewport(ImageComparisonView::Right).zoom, 1.0);

        // Using the right view makes it the side the toolbar and keys act on.
        auto *right = gallery->findChild<QGraphicsView *>(QStringLiteral("comparisonRightView"));
        QTest::mouseClick(right->viewport(), Qt::LeftButton, Qt::NoModifier, right->viewport()->rect().center());
        QCOMPARE(comparison->activeSide(), ImageComparisonView::Right);
        QVERIFY(gallery->findChild<QLabel *>(QStringLiteral("comparisonRightTitle"))->font().bold());
        QVERIFY(!gallery->findChild<QLabel *>(QStringLiteral("comparisonLeftTitle"))->font().bold());
        trigger(gallery, QStringLiteral("gallery_zoom_in"));
        trigger(gallery, QStringLiteral("gallery_zoom_in"));
        trigger(gallery, QStringLiteral("gallery_rotate"));
        QCOMPARE(comparison->viewport(ImageComparisonView::Right).zoom, 1.25 * 1.25);
        QCOMPARE(comparison->viewport(ImageComparisonView::Right).rotation, 90);
        QCOMPARE(comparison->viewport(ImageComparisonView::Left).zoom, 1.25);
        QCOMPARE(comparison->viewport(ImageComparisonView::Left).rotation, 0);

        // Linking again matches the other side to the one last used.
        link->setChecked(true);
        QCOMPARE(comparison->viewport(ImageComparisonView::Left), comparison->viewport(ImageComparisonView::Right));
        QCOMPARE(comparison->viewport(ImageComparisonView::Left).rotation, 90);
        delete gallery;
    }

    void sidesStepIndependently()
    {
        QPointer<GalleryWindow> gallery = openGallery(images(), {}, 0);
        QVERIFY(gallery);
        QVERIFY(gallery->startComparison());
        ImageComparisonView *comparison = comparisonOf(gallery);
        QSignalSpy current(gallery.data(), &GalleryWindow::currentUrlChanged);
        auto *title = gallery->findChild<QLabel *>(QStringLiteral("galleryTitle"));
        auto *filmstrip = gallery->findChild<QListWidget *>(QStringLiteral("galleryFilmstrip"));
        QCOMPARE(comparison->index(ImageComparisonView::Left), 0);
        QCOMPARE(comparison->index(ImageComparisonView::Right), 1);
        QVERIFY(!button(gallery, QStringLiteral("comparisonLeftPrevious"))->isEnabled());

        // The right side moves without changing the gallery's current image.
        button(gallery, QStringLiteral("comparisonRightNext"))->click();
        QCOMPARE(comparison->index(ImageComparisonView::Right), 2);
        QCOMPARE(comparison->index(ImageComparisonView::Left), 0);
        QVERIFY(!button(gallery, QStringLiteral("comparisonRightNext"))->isEnabled());
        QCOMPARE(current.size(), 0);
        QCOMPARE(comparison->activeSide(), ImageComparisonView::Right);
        trigger(gallery, QStringLiteral("gallery_previous"));
        QCOMPARE(comparison->index(ImageComparisonView::Right), 1);
        trigger(gallery, QStringLiteral("gallery_first"));
        QCOMPARE(comparison->index(ImageComparisonView::Right), 0);
        trigger(gallery, QStringLiteral("gallery_last"));
        QCOMPARE(comparison->index(ImageComparisonView::Right), 2);
        QCOMPARE(comparison->index(ImageComparisonView::Left), 0);
        QCOMPARE(current.size(), 0);

        // The left side is the gallery's current image.
        button(gallery, QStringLiteral("comparisonLeftNext"))->click();
        QCOMPARE(comparison->index(ImageComparisonView::Left), 1);
        QCOMPARE(current.size(), 1);
        QCOMPARE(current.last().first().toUrl(), url(QStringLiteral("beta.png")));
        QCOMPARE(filmstrip->currentRow(), 1);
        QVERIFY(title->text().startsWith(QStringLiteral("beta.png")));
        trigger(gallery, QStringLiteral("gallery_next"));
        QCOMPARE(comparison->index(ImageComparisonView::Left), 2);
        QCOMPARE(current.last().first().toUrl(), url(QStringLiteral("gamma.png")));
        filmstrip->setCurrentRow(0);
        QCOMPARE(comparison->index(ImageComparisonView::Left), 0);
        QCOMPARE(comparison->index(ImageComparisonView::Right), 2);
        QCOMPARE(current.last().first().toUrl(), url(QStringLiteral("alpha.png")));
        QTRY_VERIFY(bothLoaded(comparison));
        QCOMPARE(comparison->image(ImageComparisonView::Left).pixelColor(0, 0), QColor(Qt::red));
        QCOMPARE(comparison->image(ImageComparisonView::Right).pixelColor(0, 0), QColor(Qt::green));
        delete gallery;
    }

    void leavingRestoresTheSingleImage()
    {
        QPointer<GalleryWindow> gallery = openGallery(images(), {}, 0);
        QVERIFY(gallery);
        QVERIFY(gallery->startComparison());
        button(gallery, QStringLiteral("comparisonLeftNext"))->click();
        auto *compare = button(gallery, QStringLiteral("galleryCompare"));
        compare->click();
        QVERIFY(!gallery->isComparing());
        QVERIFY(!compare->isChecked());
        QVERIFY(comparisonOf(gallery)->isHidden());
        QVERIFY(comparisonOf(gallery)->url(ImageComparisonView::Left).isEmpty());
        auto *view = gallery->findChild<QGraphicsView *>(QStringLiteral("galleryView"));
        QVERIFY(gallery->findChild<QWidget *>(QStringLiteral("galleryEditsBar"))->isVisible());
        QVERIFY(button(gallery, QStringLiteral("galleryInformation"))->isEnabled());
        QVERIFY(button(gallery, QStringLiteral("gallerySlideshow"))->isEnabled());
        QVERIFY(gallery->findChild<QLabel *>(QStringLiteral("galleryTitle"))->text().startsWith(QStringLiteral("beta.png")));
        QTRY_VERIFY(view->isVisible() && button(gallery, QStringLiteral("galleryRotate"))->isEnabled());

        // The key toggles comparison back on.
        trigger(gallery, QStringLiteral("gallery_compare"));
        QVERIFY(gallery->isComparing());
        QCOMPARE(comparisonOf(gallery)->url(ImageComparisonView::Left), url(QStringLiteral("beta.png")));
        delete gallery;
    }

    void mainWindowComparesSelectedImages()
    {
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(m_root.path())});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = window.activePane()->view();
        QTRY_VERIFY_WITH_TIMEOUT(!view->isLoading(), 10000);
        QTRY_COMPARE(view->itemCount(), 4);
        QAction *action = window.actionCollection()->action(QStringLiteral("compare_images"));
        QVERIFY(action);

        view->selectUrls({url(QStringLiteral("notes.txt"))});
        QTRY_VERIFY(!action->isEnabled());

        view->selectUrls({url(QStringLiteral("alpha.png")), url(QStringLiteral("gamma.png"))});
        QTRY_VERIFY(action->isEnabled());
        action->trigger();
        QPointer<GalleryWindow> gallery = window.findChild<GalleryWindow *>(QStringLiteral("galleryWindow"));
        QVERIFY(gallery);
        QVERIFY(gallery->isComparing());
        const QSet<QUrl> compared = {comparisonOf(gallery)->url(ImageComparisonView::Left), comparisonOf(gallery)->url(ImageComparisonView::Right)};
        QCOMPARE(compared, (QSet<QUrl>{url(QStringLiteral("alpha.png")), url(QStringLiteral("gamma.png"))}));
        gallery->close();
        QTRY_VERIFY(gallery.isNull());

        // One selected image opens the folder's images and is compared with the next.
        view->selectUrls({url(QStringLiteral("beta.png"))});
        QTRY_VERIFY(action->isEnabled());
        action->trigger();
        gallery = window.findChild<GalleryWindow *>(QStringLiteral("galleryWindow"));
        QVERIFY(gallery);
        QVERIFY(gallery->isComparing());
        QCOMPARE(comparisonOf(gallery)->url(ImageComparisonView::Left), url(QStringLiteral("beta.png")));
        QCOMPARE(comparisonOf(gallery)->url(ImageComparisonView::Right), url(QStringLiteral("gamma.png")));
        gallery->close();
        QTRY_VERIFY(gallery.isNull());
    }

    void mainWindowShowsALoneImageOnItsOwn()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QFile::copy(path(QStringLiteral("alpha.png")), dir.filePath(QStringLiteral("only.png"))));
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(dir.path())});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = window.activePane()->view();
        QTRY_COMPARE(view->itemCount(), 1);
        view->selectUrls({QUrl::fromLocalFile(dir.filePath(QStringLiteral("only.png")))});
        QAction *action = window.actionCollection()->action(QStringLiteral("compare_images"));
        QTRY_VERIFY(action->isEnabled());
        action->trigger();
        QPointer<GalleryWindow> gallery = window.findChild<GalleryWindow *>(QStringLiteral("galleryWindow"));
        QVERIFY(gallery);
        QVERIFY(!gallery->isComparing());
        QVERIFY(comparisonOf(gallery)->isHidden());
        gallery->close();
        QTRY_VERIFY(gallery.isNull());
    }
};

QTEST_MAIN(GalleryComparisonUiTest)
#include "gallerycomparisonuitest.moc"
