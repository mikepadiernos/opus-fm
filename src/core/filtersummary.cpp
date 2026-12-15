// SPDX-License-Identifier: GPL-3.0-or-later

#include "filtersummary.h"

#include <KLocalizedString>

#include <QStringList>

namespace FilterSummary
{
QString scopeText(NameFilter::Scope scope)
{
    switch (scope) {
    case NameFilter::Scope::Folders:
        return i18nc("@option:radio filter applies to", "Folders");
    case NameFilter::Scope::FilesAndFolders:
        return i18nc("@option:radio filter applies to", "Files and Folders");
    case NameFilter::Scope::Files:
        break;
    }
    return i18nc("@option:radio filter applies to", "Files");
}

QString countText(const Input &input)
{
    if (input.filter.isEmpty()) {
        return {};
    }
    return i18nc("@info:status %1 items the filter shows, %2 items without it", "%1 of %2", input.shown, qMax(input.shown, input.unfiltered));
}

QString statusText(const Input &input)
{
    if (input.filter.isEmpty()) {
        return {};
    }
    const int unfiltered = qMax(input.shown, input.unfiltered);
    return i18ncp("@info:status %1 items without the filter, %2 items it shows", "%2 of %1 item shown", "%2 of %1 items shown", unfiltered, input.shown);
}

QString description(const Input &input)
{
    if (input.filter.isEmpty()) {
        return {};
    }
    const int unfiltered = qMax(input.shown, input.unfiltered);
    QStringList sentences;
    sentences.append(i18ncp("@info %1 items without the filter, %2 items it shows, %3 the filter text",
                            "%2 of %1 item in this folder matches “%3”.",
                            "%2 of %1 items in this folder match “%3”.",
                            unfiltered,
                            input.shown,
                            input.filter.text()));
    switch (input.filter.scope()) {
    case NameFilter::Scope::Files:
        sentences.append(i18nc("@info", "The filter applies to file names; folders stay shown."));
        break;
    case NameFilter::Scope::Folders:
        sentences.append(i18nc("@info", "The filter applies to folder names; files stay shown."));
        break;
    case NameFilter::Scope::FilesAndFolders:
        sentences.append(i18nc("@info", "The filter applies to file and folder names."));
        break;
    }
    const int otherwiseHidden = input.flat ? 0 : input.listed - unfiltered;
    if (otherwiseHidden > 0) {
        sentences.append(i18ncp("@info",
                                "Ignored names in Preferences, the Hide in parent folder option or a locked password-protected folder hide 1 more "
                                "item; clearing the filter doesn't show it.",
                                "Ignored names in Preferences, the Hide in parent folder option or a locked password-protected folder hide %1 more "
                                "items; clearing the filter doesn't show them.",
                                otherwiseHidden));
    }
    if (!input.hiddenFilesShown) {
        sentences.append(i18nc("@info", "Hidden files aren't shown."));
    }
    sentences.append(i18nc("@info", "The filter doesn't look in subfolders or other locations; use Search for that."));
    return sentences.join(QLatin1Char(' '));
}
}
