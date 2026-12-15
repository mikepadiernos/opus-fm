// SPDX-License-Identifier: GPL-3.0-or-later

#include "imagecomparisonview.h"

#include "imagebackground.h"
#include "localizednumbers.h"

#include <KLocalizedString>

#include <QCheckBox>
#include <QFutureWatcher>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QtConcurrentRun>

#include <functional>

// A side's view. It reports only what the user does, so programmatic
// changes to one linked side never feed back into the other.
class ComparisonSideView : public QGraphicsView
{
public:
    using QGraphicsView::QGraphicsView;
    std::function<void()> panned;
    std::function<void()> resized;
    std::function<void()> used;
    std::function<void()> doubleClicked;
    std::function<void(int)> wheelZoomed;

protected:
    void focusInEvent(QFocusEvent *event) override
    {
        QGraphicsView::focusInEvent(event);
        used();
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        QGraphicsView::keyPressEvent(event);
        switch (event->key()) {
        case Qt::Key_Up:
        case Qt::Key_Down:
        case Qt::Key_Left:
        case Qt::Key_Right:
        case Qt::Key_PageUp:
        case Qt::Key_PageDown:
            panned();
            break;
        default:
            break;
        }
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        used();
        QGraphicsView::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        QGraphicsView::mouseMoveEvent(event);
        if (event->buttons() & Qt::LeftButton) {
            panned();
        }
    }

    void mouseDoubleClickEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            used();
            doubleClicked();
            event->accept();
            return;
        }
        QGraphicsView::mouseDoubleClickEvent(event);
    }

    void resizeEvent(QResizeEvent *event) override
    {
        QGraphicsView::resizeEvent(event);
        resized();
    }

    void wheelEvent(QWheelEvent *event) override
    {
        const int delta = event->angleDelta().y() ? event->angleDelta().y() : event->pixelDelta().y();
        if (!delta) {
            QGraphicsView::wheelEvent(event);
            return;
        }
        used();
        wheelZoomed(delta);
        event->accept();
    }
};

ImageComparisonView::ImageComparisonView(QWidget *parent)
    : QWidget(parent)
    , m_link(new QCheckBox(i18nc("@option:check", "Link Views"), this))
{
    setObjectName(QStringLiteral("galleryComparison"));
    m_link->setObjectName(QStringLiteral("comparisonLink"));
    m_link->setChecked(true);
    m_link->setToolTip(i18nc("@info:tooltip", "Zoom, pan and rotate both images together."));
    auto *rotateLeft = new QPushButton(i18nc("@action:button", "Rotate View Left"), this);
    auto *rotateRight = new QPushButton(i18nc("@action:button", "Rotate View Right"), this);
    rotateLeft->setObjectName(QStringLiteral("comparisonRotateLeft"));
    rotateRight->setObjectName(QStringLiteral("comparisonRotateRight"));
    rotateLeft->setToolTip(i18nc("@info:tooltip", "Turn the view without changing the image."));
    rotateRight->setToolTip(rotateLeft->toolTip());
    connect(rotateLeft, &QPushButton::clicked, this, [this] {
        rotate(-90);
    });
    connect(rotateRight, &QPushButton::clicked, this, [this] {
        rotate(90);
    });
    connect(m_link, &QCheckBox::toggled, this, [this](bool linked) {
        if (linked) {
            setViewport(m_active, m_panels[m_active].viewport);
        }
    });

    auto *sides = new QHBoxLayout;
    sides->addWidget(createPanel(Left), 1);
    sides->addWidget(createPanel(Right), 1);
    auto *controls = new QHBoxLayout;
    controls->addWidget(rotateLeft);
    controls->addWidget(rotateRight);
    controls->addWidget(m_link);
    controls->addStretch();
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(sides, 1);
    layout->addLayout(controls);
    applyPresentationSettings();
    setActive(Left);
}

ImageComparisonView::~ImageComparisonView() = default;

QWidget *ImageComparisonView::createPanel(Side side)
{
    Panel &panel = m_panels[side];
    const QString prefix = side == Left ? QStringLiteral("comparisonLeft") : QStringLiteral("comparisonRight");
    auto *widget = new QWidget(this);
    panel.title = new QLabel(widget);
    panel.title->setObjectName(prefix + QStringLiteral("Title"));
    panel.title->setTextFormat(Qt::PlainText);
    panel.title->setAlignment(Qt::AlignCenter);
    panel.title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    panel.previous = new QPushButton(i18nc("@action:button", "Previous"), widget);
    panel.next = new QPushButton(i18nc("@action:button", "Next"), widget);
    panel.previous->setObjectName(prefix + QStringLiteral("Previous"));
    panel.next->setObjectName(prefix + QStringLiteral("Next"));
    if (side == Left) {
        panel.previous->setToolTip(i18nc("@info:tooltip", "Show the previous image on the left"));
        panel.next->setToolTip(i18nc("@info:tooltip", "Show the next image on the left"));
    } else {
        panel.previous->setToolTip(i18nc("@info:tooltip", "Show the previous image on the right"));
        panel.next->setToolTip(i18nc("@info:tooltip", "Show the next image on the right"));
    }
    panel.previous->setAccessibleName(panel.previous->toolTip());
    panel.next->setAccessibleName(panel.next->toolTip());
    connect(panel.previous, &QPushButton::clicked, this, [this, side] {
        step(side, -1);
    });
    connect(panel.next, &QPushButton::clicked, this, [this, side] {
        step(side, 1);
    });

    panel.message = new QLabel(widget);
    panel.message->setObjectName(prefix + QStringLiteral("Message"));
    panel.message->setTextFormat(Qt::PlainText);
    panel.message->setAlignment(Qt::AlignCenter);
    panel.message->setWordWrap(true);
    panel.scene = new QGraphicsScene(this);
    panel.pixmap = panel.scene->addPixmap(QPixmap());
    panel.pixmap->setTransformationMode(Qt::SmoothTransformation);
    panel.view = new ComparisonSideView(panel.scene, widget);
    panel.view->setObjectName(prefix + QStringLiteral("View"));
    panel.view->setAccessibleName(side == Left ? i18nc("@info", "Left image") : i18nc("@info", "Right image"));
    panel.view->setDragMode(QGraphicsView::ScrollHandDrag);
    panel.view->setRenderHint(QPainter::SmoothPixmapTransform);
    panel.view->setAlignment(Qt::AlignCenter);
    // Fixed viewports keep the fitted scale stable as scroll bars come and go.
    panel.view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    panel.view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    panel.view->setFocusPolicy(Qt::StrongFocus);
    panel.view->panned = [this, side] {
        readPan(side);
    };
    panel.view->resized = [this, side] {
        apply(side);
    };
    panel.view->used = [this, side] {
        setActive(side);
    };
    panel.view->doubleClicked = [this, side] {
        ImageComparison::Viewport viewport = m_panels[side].viewport;
        if (qFuzzyCompare(viewport.zoom, 1.0)) {
            viewport.zoom = 2;
        } else {
            viewport.zoom = 1;
            viewport.centre = QPointF(0.5, 0.5);
        }
        setViewport(side, viewport);
    };
    panel.view->wheelZoomed = [this, side](int delta) {
        setViewport(side, ImageComparison::zoomed(m_panels[side].viewport, delta > 0 ? 1.25 : 1.0 / 1.25));
    };
    panel.stage = new QStackedWidget(widget);
    panel.stage->addWidget(panel.message);
    panel.stage->addWidget(panel.view);

    auto *header = new QHBoxLayout;
    header->addWidget(panel.previous);
    header->addWidget(panel.title, 1);
    header->addWidget(panel.next);
    auto *layout = new QVBoxLayout(widget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(header);
    layout->addWidget(panel.stage, 1);
    updatePanel(side);
    return widget;
}

void ImageComparisonView::setImages(const QList<QUrl> &urls, int left, int right)
{
    clear();
    m_urls = urls;
    for (Panel &panel : m_panels) {
        panel.viewport = {};
    }
    m_link->setChecked(true);
    setActive(Left);
    load(Left, left);
    load(Right, right);
}

void ImageComparisonView::showLeft(int index)
{
    if (index >= 0 && index < m_urls.size() && index != m_panels[Left].index) {
        load(Left, index);
    }
}

void ImageComparisonView::clear()
{
    m_urls.clear();
    for (int side : {Left, Right}) {
        Panel &panel = m_panels[side];
        ++panel.generation;
        panel.pending = -1;
        panel.index = -1;
        panel.image = {};
        panel.pixmap->setPixmap({});
        panel.message->clear();
        panel.stage->setCurrentWidget(panel.message);
        updatePanel(Side(side));
    }
}

int ImageComparisonView::index(Side side) const
{
    return m_panels[side].index;
}

QUrl ImageComparisonView::url(Side side) const
{
    return m_urls.value(m_panels[side].index);
}

QImage ImageComparisonView::image(Side side) const
{
    return m_panels[side].image;
}

ImageComparisonView::Side ImageComparisonView::activeSide() const
{
    return m_active;
}

bool ImageComparisonView::isLinked() const
{
    return m_link->isChecked();
}

ImageComparison::Viewport ImageComparisonView::viewport(Side side) const
{
    return m_panels[side].viewport;
}

void ImageComparisonView::step(Side side, int delta)
{
    const int target = m_panels[side].index + delta;
    if (!delta || target < 0 || target >= m_urls.size()) {
        return;
    }
    setActive(side);
    load(side, target);
    if (side == Left) {
        Q_EMIT leftChanged(m_urls.at(target));
    }
}

void ImageComparisonView::zoom(qreal factor)
{
    setViewport(m_active, ImageComparison::zoomed(m_panels[m_active].viewport, factor));
}

void ImageComparisonView::fit()
{
    ImageComparison::Viewport viewport = m_panels[m_active].viewport;
    viewport.zoom = 1;
    viewport.centre = QPointF(0.5, 0.5);
    setViewport(m_active, viewport);
}

void ImageComparisonView::rotate(int degrees)
{
    setViewport(m_active, ImageComparison::rotated(m_panels[m_active].viewport, degrees));
}

void ImageComparisonView::applyPresentationSettings()
{
    for (Panel &panel : m_panels) {
        panel.view->setBackgroundBrush(imageBackgroundBrush());
    }
}

void ImageComparisonView::load(Side side, int index)
{
    Panel &panel = m_panels[side];
    panel.index = index;
    ++panel.generation;
    panel.image = {};
    panel.pixmap->setPixmap({});
    panel.message->setText(i18nc("@info", "Loading image…"));
    panel.stage->setCurrentWidget(panel.message);
    updatePanel(side);
    if (panel.loading) {
        // One load per side at a time; stepping quickly loads only the last.
        panel.pending = index;
        return;
    }
    panel.pending = -1;
    panel.loading = true;
    const quint64 generation = panel.generation;
    const QUrl url = m_urls.at(index);
    auto *watcher = new QFutureWatcher<PreviewContent>(this);
    connect(watcher, &QFutureWatcher<PreviewContent>::finished, this, [this, watcher, side, generation] {
        const PreviewContent content = watcher->result();
        watcher->deleteLater();
        Panel &panel = m_panels[side];
        panel.loading = false;
        if (generation == panel.generation) {
            showContent(side, content);
        } else if (panel.pending >= 0) {
            load(side, panel.pending);
        }
    });
    watcher->setFuture(QtConcurrent::run([url] {
        return Preview::loadImage(url, 0);
    }));
}

void ImageComparisonView::showContent(Side side, const PreviewContent &content)
{
    Panel &panel = m_panels[side];
    if (content.kind != PreviewContent::Kind::Image) {
        panel.message->setText(content.kind == PreviewContent::Kind::TooLarge    ? i18nc("@info", "This image is too large to open in the gallery.")
                                   : content.kind == PreviewContent::Kind::Error ? i18nc("@info", "Could not load image: %1", content.text)
                                                                                 : i18nc("@info", "This image cannot be opened in the gallery."));
        updatePanel(side);
        return;
    }
    // Animations show their first frame, so both sides stay comparable.
    panel.image = content.image;
    panel.pixmap->setPixmap(QPixmap::fromImage(panel.image));
    panel.scene->setSceneRect(panel.pixmap->boundingRect());
    panel.stage->setCurrentWidget(panel.view);
    apply(side);
    updatePanel(side);
}

void ImageComparisonView::setActive(Side side)
{
    m_active = side;
    for (int other : {Left, Right}) {
        QFont font = m_panels[other].title->font();
        font.setBold(other == side);
        m_panels[other].title->setFont(font);
    }
}

void ImageComparisonView::setViewport(Side side, const ImageComparison::Viewport &viewport)
{
    m_panels[side].viewport = viewport;
    apply(side);
    if (isLinked()) {
        const Side other = side == Left ? Right : Left;
        m_panels[other].viewport = viewport;
        apply(other);
    }
}

void ImageComparisonView::apply(Side side)
{
    Panel &panel = m_panels[side];
    if (panel.image.isNull()) {
        return;
    }
    const QSizeF size = panel.image.size();
    m_applying = true;
    panel.view->setTransform(ImageComparison::transform(size, panel.view->viewport()->size(), panel.viewport));
    panel.view->centerOn(ImageComparison::scenePoint(size, panel.viewport));
    m_applying = false;
}

void ImageComparisonView::readPan(Side side)
{
    Panel &panel = m_panels[side];
    if (m_applying || panel.image.isNull()) {
        return;
    }
    const QPointF centre = panel.view->viewportTransform().inverted().map(QRectF(panel.view->viewport()->rect()).center());
    ImageComparison::Viewport viewport = panel.viewport;
    viewport.centre = ImageComparison::relativeCentre(panel.image.size(), centre);
    panel.viewport = viewport;
    if (isLinked()) {
        const Side other = side == Left ? Right : Left;
        m_panels[other].viewport = viewport;
        apply(other);
    }
}

void ImageComparisonView::updatePanel(Side side)
{
    Panel &panel = m_panels[side];
    const bool valid = panel.index >= 0 && panel.index < m_urls.size();
    panel.previous->setEnabled(valid && panel.index > 0);
    panel.next->setEnabled(valid && panel.index + 1 < m_urls.size());
    if (!valid) {
        panel.title->clear();
        return;
    }
    const QString name = m_urls.at(panel.index).fileName();
    const QString position = QLocale().toString(panel.index + 1);
    const QString count = QLocale().toString(m_urls.size());
    panel.title->setText(panel.image.isNull()
                             ? i18nc("@title file name and position", "%1 (%2 of %3)", name, LocalizedNumbers::shape(position), LocalizedNumbers::shape(count))
                             : i18nc("@title file name, position and dimensions",
                                     "%1 (%2 of %3), %4 × %5",
                                     name,
                                     LocalizedNumbers::shape(position),
                                     LocalizedNumbers::shape(count),
                                     LocalizedNumbers::shape(QLocale().toString(panel.image.width())),
                                     LocalizedNumbers::shape(QLocale().toString(panel.image.height()))));
    panel.title->setToolTip(m_urls.at(panel.index).toDisplayString(QUrl::PreferLocalFile));
}
