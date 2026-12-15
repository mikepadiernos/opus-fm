// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "imagecomparison.h"
#include "previewcontent.h"

#include <QImage>
#include <QList>
#include <QUrl>
#include <QWidget>

#include <array>

class ComparisonSideView;
class QCheckBox;
class QGraphicsPixmapItem;
class QGraphicsScene;
class QLabel;
class QPushButton;
class QStackedWidget;

/**
 * Two images side by side for the gallery's comparison. Each side steps
 * through the same list of images independently. With **Link Views** on,
 * zooming, panning and rotating one side does the same to the other; see
 * ImageComparison for how differently sized images are matched. The images
 * are loaded read-only and never changed.
 */
class ImageComparisonView : public QWidget
{
    Q_OBJECT

public:
    enum Side {
        Left = 0,
        Right = 1
    };

    explicit ImageComparisonView(QWidget *parent = nullptr);
    ~ImageComparisonView() override;

    /// Shows @p urls at @p left and @p right, fitted and linked.
    void setImages(const QList<QUrl> &urls, int left, int right);
    /// Shows the image at @p index on the left without emitting leftChanged().
    void showLeft(int index);
    /// Drops the images and any loads still running.
    void clear();

    int index(Side side) const;
    QUrl url(Side side) const;
    /// The loaded image on @p side, or a null image while it loads or failed.
    QImage image(Side side) const;
    /// The side the user last used, which the gallery's keys step through.
    Side activeSide() const;
    bool isLinked() const;
    ImageComparison::Viewport viewport(Side side) const;

    void step(Side side, int delta);
    void zoom(qreal factor);
    void fit();
    void rotate(int degrees);
    void applyPresentationSettings();

Q_SIGNALS:
    /// The user moved the left side to @p url.
    void leftChanged(const QUrl &url);

private:
    struct Panel {
        QLabel *title = nullptr;
        QPushButton *previous = nullptr;
        QPushButton *next = nullptr;
        QStackedWidget *stage = nullptr;
        QLabel *message = nullptr;
        QGraphicsScene *scene = nullptr;
        ComparisonSideView *view = nullptr;
        QGraphicsPixmapItem *pixmap = nullptr;
        QImage image;
        int index = -1;
        quint64 generation = 0;
        bool loading = false;
        int pending = -1;
        ImageComparison::Viewport viewport;
    };

    QWidget *createPanel(Side side);
    void load(Side side, int index);
    void showContent(Side side, const PreviewContent &content);
    void setActive(Side side);
    void setViewport(Side side, const ImageComparison::Viewport &viewport);
    void apply(Side side);
    void readPan(Side side);
    void updatePanel(Side side);

    QList<QUrl> m_urls;
    std::array<Panel, 2> m_panels;
    Side m_active = Left;
    bool m_applying = false;
    QCheckBox *m_link = nullptr;
};
