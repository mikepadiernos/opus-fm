// SPDX-License-Identifier: GPL-3.0-or-later

#include "listingduplicates.h"

#include <KDirModel>

#include <QSet>
#include <QUrl>

namespace ListingDuplicates
{
bool hasDuplicates(const KDirModel *model, const QModelIndex &parent)
{
    QSet<QUrl> urls;
    const int rows = model->rowCount(parent);
    urls.reserve(rows);
    for (int row = 0; row < rows; ++row) {
        const QUrl url = model->itemForIndex(model->index(row, 0, parent)).url();
        if (urls.contains(url)) {
            return true;
        }
        urls.insert(url);
    }
    return false;
}
}
