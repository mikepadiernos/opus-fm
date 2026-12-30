// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QPointer>
#include <QTimer>
#include <QWidget>

class DownloadManager;
class QGraphicsOpacityEffect;
class QLabel;
class QMimeData;
class QToolButton;

/**
 * The floating drop zone (M44): a small toolbar that stays above other
 * windows. Links dragged onto it from a browser start downloading, pointing at
 * it shows the latest download, and it fades to the opacity chosen in
 * Preferences while the pointer isn't over it.
 */
class DownloadDropZone : public QWidget
{
    Q_OBJECT

public:
    explicit DownloadDropZone(DownloadManager *manager, QWidget *parent = nullptr);
    ~DownloadDropZone() override;

    /// The drop zone of this process, created on first use.
    static DownloadDropZone *shared();
    /// Shows or hides the shared drop zone as Preferences says, now and whenever the settings change.
    static void followSettings();

    /**
     * Starts downloading the links in @p data.
     * @return the number of downloads started
     */
    int takeLinks(const QMimeData *data);
    /// The hover text: the latest download's name, status and folder, or how to use the drop zone.
    QString latestDownloadText() const;
    /// The opacity it is drawn with now: full while the pointer is over it or a link is dragged onto it.
    qreal currentOpacity() const;
    /// Reads the opacity setting again.
    void applySettings();

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void moveEvent(QMoveEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    QToolButton *addButton(const QString &name, const QString &icon, const QString &text, const QString &tooltip);
    void setHighlighted(bool hovered, bool dragging);
    void updateState();

    QPointer<DownloadManager> m_manager;
    QWidget *m_content;
    QGraphicsOpacityEffect *m_effect;
    QLabel *m_status;
    QToolButton *m_add;
    QToolButton *m_pauseResume;
    QToolButton *m_show;
    QTimer m_refresh;
    bool m_hovered = false;
    bool m_dragging = false;
    bool m_placed = false;
};
