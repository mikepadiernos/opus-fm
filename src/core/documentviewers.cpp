// SPDX-License-Identifier: GPL-3.0-or-later

#include "documentviewers.h"
#include "documentformats.h"

#include <KLocalizedString>

#include <QDir>
#include <QFileInfo>
#include <QMetaMethod>
#include <QMimeDatabase>
#include <QObject>
#include <QStandardPaths>

#include <algorithm>
#include <limits>

namespace DocumentViewers
{
namespace
{
// The formats Lektra lists in its desktop file that the preview panel shows as documents.
const char *const LektraTypes[] = {
    "application/pdf",
    "application/epub+zip",
    "application/x-mobipocket-ebook",
    "application/x-fictionbook+xml",
    "application/vnd.comicbook+zip",
    "application/x-cbt",
    "image/vnd.djvu",
};

QString viewerList(const QList<Viewer> &viewers)
{
    QStringList names;
    for (const Viewer viewer : viewers) {
        names.append(name(viewer));
    }
    if (names.size() < 2) {
        return names.join(QString());
    }
    const QString last = names.takeLast();
    return i18nc("@item alternatives; %1 is a comma-separated list, %2 the last item", "%1 or %2", names.join(QStringLiteral(", ")), last);
}

QString displayName(const QUrl &url)
{
    const QString fileName = url.fileName();
    return fileName.isEmpty() ? url.toDisplayString(QUrl::PreferLocalFile) : fileName;
}
}

QString name(Viewer viewer)
{
    switch (viewer) {
    case Viewer::Okular:
        return i18nc("@item application name", "Okular");
    case Viewer::Lektra:
        return i18nc("@item application name", "Lektra");
    }
    return {};
}

QString executable(Viewer viewer)
{
    switch (viewer) {
    case Viewer::Okular:
        return QStringLiteral("okular");
    case Viewer::Lektra:
        return QStringLiteral("lektra");
    }
    return {};
}

QString desktopName(Viewer viewer)
{
    switch (viewer) {
    case Viewer::Okular:
        return QStringLiteral("org.kde.okular");
    case Viewer::Lektra:
        return QStringLiteral("lektra");
    }
    return {};
}

bool supports(Viewer viewer, const QString &mimeType)
{
    if (mimeType.isEmpty()) {
        return false;
    }
    switch (viewer) {
    case Viewer::Okular: {
        using DocumentFormats::Kind;
        const Kind kind = DocumentFormats::kind(mimeType);
        return kind == Kind::Pdf || kind == Kind::Ebook || kind == Kind::Comic || kind == Kind::DjVu || kind == Kind::HelpFile;
    }
    case Viewer::Lektra: {
        const QMimeType type = QMimeDatabase().mimeTypeForName(mimeType);
        for (const char *supported : LektraTypes) {
            const QString base = QLatin1String(supported);
            if (mimeType == base || (type.isValid() && (type.name() == base || type.inherits(base)))) {
                return true;
            }
        }
        return false;
    }
    }
    return false;
}

bool isSupported(const QString &mimeType)
{
    return supports(Viewer::Okular, mimeType) || supports(Viewer::Lektra, mimeType);
}

bool showsSideBySide(Viewer viewer)
{
    return viewer == Viewer::Lektra;
}

QList<Viewer> candidates(const QStringList &mimeTypes, int count)
{
    const QList<Viewer> order = count >= 2 ? QList<Viewer>{Viewer::Lektra, Viewer::Okular} : QList<Viewer>{Viewer::Okular, Viewer::Lektra};
    QList<Viewer> result;
    for (const Viewer viewer : order) {
        if (!mimeTypes.isEmpty() && std::all_of(mimeTypes.cbegin(), mimeTypes.cend(), [viewer](const QString &mimeType) {
                return supports(viewer, mimeType);
            })) {
            result.append(viewer);
        }
    }
    return result;
}

QString findInPath(Viewer viewer)
{
    return QStandardPaths::findExecutable(executable(viewer));
}

QStringList arguments(Viewer viewer, const QStringList &paths, int page)
{
    QStringList result;
    if (page > 0) {
        result << QStringLiteral("--page") << QString::number(page);
    }
    if (viewer == Viewer::Lektra && paths.size() >= 2) {
        result << QStringLiteral("--vsplit") << QStringLiteral("--sync-views");
    }
    // Absolute paths start with a slash, so a viewer can't read one as an option.
    for (const QString &path : paths) {
        result.append(QDir::cleanPath(QFileInfo(path).absoluteFilePath()));
    }
    return result;
}

std::optional<Launch> prepare(const QList<Document> &documents, int page, QString *error, const Finder &finder)
{
    const auto fail = [error](const QString &message) -> std::optional<Launch> {
        if (error) {
            *error = message;
        }
        return std::nullopt;
    };
    if (documents.isEmpty() || documents.size() > 2) {
        return fail(i18nc("@info:status", "Choose one or two documents to open in a document viewer."));
    }
    QStringList paths;
    QStringList mimeTypes;
    for (const Document &document : documents) {
        if (!document.url.isLocalFile()) {
            return fail(i18nc("@info:status %1 is a file name",
                              "%1 is not on this computer. Document viewers open files on this computer only.",
                              displayName(document.url)));
        }
        paths.append(document.url.toLocalFile());
        mimeTypes.append(document.mimeType);
    }
    const QList<Viewer> viewers = candidates(mimeTypes, documents.size());
    if (viewers.isEmpty()) {
        if (documents.size() == 1) {
            return fail(i18nc("@info:status %1 is a file name", "Okular and Lektra can't open %1.", displayName(documents.first().url)));
        }
        return fail(i18nc("@info:status %1 and %2 are file names",
                          "Neither Okular nor Lektra opens both %1 and %2.",
                          displayName(documents.at(0).url),
                          displayName(documents.at(1).url)));
    }
    for (const Viewer viewer : viewers) {
        const QString path = finder ? finder(viewer) : QString();
        if (!path.isEmpty()) {
            return Launch{viewer, path, arguments(viewer, paths, documents.size() == 1 ? page : 0)};
        }
    }
    return fail(documents.size() == 1
                    ? i18nc("@info:status %1 lists document viewers", "Install %1 to open this document in a document viewer.", viewerList(viewers))
                    : i18nc("@info:status %1 lists document viewers", "Install %1 to open these documents side by side.", viewerList(viewers)));
}

int currentPage(QObject *part)
{
    if (!part) {
        return 0;
    }
    const QMetaObject *meta = part->metaObject();
    const int index = meta->indexOfMethod("currentPage()");
    if (index < 0) {
        return 0;
    }
    const QMetaMethod method = meta->method(index);
    if (method.returnMetaType() == QMetaType::fromType<uint>()) {
        uint page = 0;
        if (method.invoke(part, Qt::DirectConnection, Q_RETURN_ARG(uint, page)) && page <= uint(std::numeric_limits<int>::max())) {
            return int(page);
        }
    } else if (method.returnMetaType() == QMetaType::fromType<int>()) {
        int page = 0;
        if (method.invoke(part, Qt::DirectConnection, Q_RETURN_ARG(int, page)) && page > 0) {
            return page;
        }
    }
    return 0;
}
}
