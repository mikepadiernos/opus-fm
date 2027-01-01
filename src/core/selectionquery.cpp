// SPDX-License-Identifier: GPL-3.0-or-later

#include "selectionquery.h"

#include "embeddedmetadata.h"

#include <KLocalizedString>

#include <QFileInfo>

namespace
{
/// How many paths are checked between progress reports.
constexpr int ProgressInterval = 25;
}

QString SelectionQuery::validate(const SearchQuery::Query &query)
{
    if (!query.isValid()) {
        return query.error();
    }
    if (query.usesContent()) {
        return i18nc("@info", "Selection queries can't use content criteria. Use Search to find text within files.");
    }
    return {};
}

SelectionQuery::Result SelectionQuery::match(const SearchQuery::Query &query,
                                             const QStringList &paths,
                                             const QStringList &tagLibraries,
                                             const TagSearch::Options &tagOptions,
                                             const QStringList &metadataKeys,
                                             const Cancel &cancel,
                                             const Progress &progress)
{
    Result result;
    result.error = validate(query);
    if (!result.error.isEmpty()) {
        return result;
    }
    TagSearch::Context tags(tagLibraries, tagOptions);
    for (int i = 0; i < paths.size(); ++i) {
        if (cancel && cancel()) {
            result.matches.clear();
            result.canceled = true;
            return result;
        }
        if (progress && i % ProgressInterval == 0) {
            progress(i);
        }
        const QString &path = paths.at(i);
        if (query.matches(QFileInfo(path), {}, tags.matcher(path), EmbeddedMetadata::lazySearchTexts(path, metadataKeys))) {
            result.matches.append(i);
        }
    }
    if (progress) {
        progress(int(paths.size()));
    }
    if (!tags.errors().isEmpty()) {
        result.matches.clear();
        result.error = tags.errors().join(QLatin1Char('\n'));
    }
    return result;
}
