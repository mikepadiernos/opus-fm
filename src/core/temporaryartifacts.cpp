// SPDX-License-Identifier: GPL-3.0-or-later

#include "temporaryartifacts.h"

#include <QDir>
#include <QRegularExpression>

namespace
{
QString base(const QString &purpose)
{
    return QDir::temp().filePath(QStringLiteral("opus-file-manager-%1-XXXXXX").arg(purpose));
}
}

namespace TemporaryArtifacts
{
QString folderTemplate(const QString &purpose)
{
    return base(purpose);
}

QString fileTemplate(const QString &purpose, const QString &suffix)
{
    static const QRegularExpression safeSuffix(QStringLiteral("^[A-Za-z0-9]{1,12}$"));
    return base(purpose) + QLatin1Char('.') + (safeSuffix.match(suffix).hasMatch() ? suffix : QStringLiteral("tmp"));
}
}
