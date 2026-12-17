// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QUrl>

namespace UrlPrivacy
{
/**
 * Removes user information, fragments and credential-like query parameters.
 * @param url The URL to sanitize.
 * @returns The sanitized URL.
 */
QUrl withoutCredentials(const QUrl &url);
}
