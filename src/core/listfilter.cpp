// SPDX-License-Identifier: GPL-3.0-or-later

#include "listfilter.h"
#include "textmatch.h"

#include <QAbstractItemModel>

namespace
{
struct Walk {
    const QAbstractItemModel &model;
    const QStringList &terms;
    const ListFilter::Excluded &excluded;
    ListFilter::Result result;

    bool matches(const QModelIndex &index) const
    {
        QStringList texts;
        for (int column = 0; column < model.columnCount(index.parent()); ++column) {
            texts.append(TextMatch::folded(model.index(index.row(), column, index.parent()).data(Qt::DisplayRole).toString()));
        }
        return TextMatch::containsAll(texts, terms);
    }

    // Whether any row below parent is shown.
    bool visit(const QModelIndex &parent, bool ancestorMatched)
    {
        bool anyShown = false;
        for (int row = 0; row < model.rowCount(parent); ++row) {
            const QModelIndex index = model.index(row, 0, parent);
            if (excluded && excluded(index)) {
                // Its descendants are hidden with it.
                result.hidden.append(index);
                continue;
            }
            const bool self = !terms.isEmpty() && matches(index);
            if (self) {
                result.matches.append(index);
            }
            const bool below = visit(index, ancestorMatched || self);
            const bool shown = terms.isEmpty() || self || ancestorMatched || below;
            if (!shown) {
                result.hidden.append(index);
            }
            anyShown = anyShown || shown;
        }
        return anyShown;
    }
};
}

namespace ListFilter
{
Result apply(const QAbstractItemModel &model, const QString &query, const Excluded &excluded)
{
    const QStringList terms = TextMatch::terms(query);
    Walk walk{model, terms, excluded, {}};
    walk.visit({}, false);
    return walk.result;
}
}
