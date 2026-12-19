// SPDX-License-Identifier: GPL-3.0-or-later

#include "urlprivacy.h"

#include <QRegularExpression>
#include <QUrlQuery>

QUrl UrlPrivacy::withoutCredentials(const QUrl &url)
{
    if (!url.isValid()) {
        return url;
    }
    QUrl sanitized = url.adjusted(QUrl::RemoveUserInfo | QUrl::RemoveFragment);
    QUrlQuery query(sanitized);
    static const QRegularExpression credentialParameter(QStringLiteral(R"((?:password|username|credential|secret|token|api[_-]?key|private[_-]?key))"),
                                                        QRegularExpression::CaseInsensitiveOption);
    const auto items = query.queryItems(QUrl::FullyDecoded);
    for (const auto &[key, value] : items) {
        Q_UNUSED(value)
        if (credentialParameter.match(key).hasMatch()) {
            query.removeAllQueryItems(key);
        }
    }
    sanitized.setQuery(query);
    return sanitized;
}

QUrl UrlPrivacy::withoutSecrets(const QUrl &url)
{
    if (!url.isValid()) {
        return url.adjusted(QUrl::RemovePassword);
    }
    QUrl sanitized = withoutCredentials(url);
    sanitized.setUserName(url.userName());
    return sanitized;
}
