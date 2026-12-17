// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QScrollArea>

/**
 * A frameless scroll area for content that may not fit a small window, such
 * as a settings page in a long translation or with large text.
 *
 * Its minimum size is the content's minimum size, bounded to a few dozen
 * characters by a few lines, so a window can shrink below the content and
 * scroll it in both directions instead of being held at the content's minimum
 * size. Content whose height depends on its width, such as wrapped text in a
 * tab widget, gets the height it needs at the width it is given.
 */
class AdaptiveScrollArea : public QScrollArea
{
    Q_OBJECT

public:
    /// The minimum visible width, in average character widths.
    static constexpr int MinimumColumns = 40;
    /// The minimum visible height, in lines.
    static constexpr int MinimumLines = 10;

    explicit AdaptiveScrollArea(QWidget *content, QWidget *parent = nullptr);

    QSize minimumSizeHint() const override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void followHeightForWidth();
};
