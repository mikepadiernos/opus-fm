// SPDX-License-Identifier: GPL-3.0-or-later

#include "listingstate.h"

#include <KLocalizedString>

namespace ListingState
{
Message describe(const Input &input)
{
    if (input.shown > 0) {
        return {};
    }
    if (input.locked) {
        return {i18nc("@info:status", "This folder is locked"), i18nc("@info", "Unlock it to see its contents.")};
    }
    if (!input.error.isEmpty()) {
        return {i18nc("@info:status", "Could not open this folder"), i18nc("@info %1 is the error", "%1\nUse Reload to try again.", input.error)};
    }
    if (input.loading) {
        return {i18nc("@info:status", "Loading…"), {}};
    }
    if (input.listed > 0 && !input.filter.isEmpty()) {
        return {i18nc("@info:status %1 is the filter text", "No items match “%1”", input.filter),
                i18nc("@info", "Clear the filter to see the other items in this folder.")};
    }
    if (input.flat) {
        return {i18nc("@info:status", "No files in this folder or its subfolders"), {}};
    }
    if (input.listed > 0) {
        return {i18ncp("@info:status", "The only item here is hidden", "All %1 items here are hidden", input.listed),
                i18nc("@info", "Ignored names in Preferences, the Hide in parent folder option or a locked password-protected folder hides them.")};
    }
    return {i18nc("@info:status", "This folder is empty"), input.hiddenFilesShown ? QString() : i18nc("@info", "Hidden files aren't shown.")};
}
}
