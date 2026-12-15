// SPDX-License-Identifier: GPL-3.0-or-later

#include "removalselection.h"

#include <QSet>

namespace
{
QUrl normalized(const QUrl &url)
{
    return url.adjusted(QUrl::StripTrailingSlash | QUrl::NormalizePathSegments);
}
}

QList<QUrl> RemovalSelection::successors(const QList<QUrl> &order, const QList<QUrl> &removed)
{
    QSet<QUrl> gone;
    for (const QUrl &url : removed) {
        gone.insert(normalized(url));
    }
    const auto leaves = [&gone](const QUrl &url) {
        if (gone.contains(url)) {
            return true;
        }
        for (const QUrl &folder : gone) {
            if (folder.isParentOf(url)) {
                return true;
            }
        }
        return false;
    };

    QList<QUrl> before;
    QList<QUrl> after;
    bool seenRemoved = false;
    for (const QUrl &url : order) {
        if (leaves(normalized(url))) {
            seenRemoved = true;
        } else if (seenRemoved) {
            after.append(url);
        } else {
            before.append(url);
        }
    }
    if (!seenRemoved) {
        return {};
    }
    QList<QUrl> result = after;
    result.reserve(after.size() + before.size());
    for (auto it = before.crbegin(); it != before.crend(); ++it) {
        result.append(*it);
    }
    return result;
}
