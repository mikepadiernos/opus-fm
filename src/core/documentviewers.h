// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <functional>
#include <optional>

class QObject;

/**
 * Opens documents in a separate document viewer application: one document
 * at a page, or two documents side by side. Viewers are started as their own
 * programs with paths as arguments, never through a shell, and are never
 * embedded or linked.
 */
namespace DocumentViewers
{
enum class Viewer {
    Okular,
    Lektra,
};

/// A document to open: its URL, resolved to a local file where possible, and its MIME type.
struct Document {
    QUrl url;
    QString mimeType;
};

/// The translated name shown in messages.
QString name(Viewer viewer);
/// The command that starts the viewer.
QString executable(Viewer viewer);
/// The desktop file name used for startup feedback.
QString desktopName(Viewer viewer);
/// Whether the viewer opens @p mimeType, following MIME aliases and inheritance.
bool supports(Viewer viewer, const QString &mimeType);
/// Whether any viewer opens @p mimeType.
bool isSupported(const QString &mimeType);
/// Whether the viewer shows two documents side by side in one window.
bool showsSideBySide(Viewer viewer);
/// The viewers that open every one of @p mimeTypes, in order of preference for @p count documents.
QList<Viewer> candidates(const QStringList &mimeTypes, int count);

/// A lookup that returns a viewer's executable path, or an empty string when it is missing.
using Finder = std::function<QString(Viewer viewer)>;
/// Looks the viewer up in PATH.
QString findInPath(Viewer viewer);

/// The arguments that open @p paths in @p viewer, at @p page when it is positive.
QStringList arguments(Viewer viewer, const QStringList &paths, int page = 0);

struct Launch {
    Viewer viewer = Viewer::Okular;
    QString executable;
    QStringList arguments;
};

/**
 * How to open one document, at @p page when it is positive, or two documents
 * side by side. A single document prefers Okular; two prefer Lektra, which
 * splits one window and keeps the views in step. Okular opens two documents
 * as its own settings decide, in tabs or windows.
 * @param error receives why the documents can't be opened: an unsupported
 * number of documents, location or format, or no viewer installed; the
 * result is then empty
 */
std::optional<Launch> prepare(const QList<Document> &documents, int page, QString *error, const Finder &finder = findInPath);

/**
 * The 1-based page shown by a document viewer part, such as Okular's, read
 * through its scriptable currentPage() slot, or 0 when the part doesn't
 * report one.
 */
int currentPage(QObject *part);
}
