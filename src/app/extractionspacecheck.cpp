// SPDX-License-Identifier: GPL-3.0-or-later

#include "extractionspacecheck.h"

#include "confirmprompt.h"

#include <KGuiItem>
#include <KIO/FileSystemFreeSpaceJob>
#include <KLocalizedString>

#include <QFileInfo>
#include <QFutureWatcher>
#include <QPointer>
#include <QWidget>
#include <QtConcurrentRun>

namespace
{
ExtractionSpaceCheck::Probe &testProbe()
{
    static ExtractionSpaceCheck::Probe probe;
    return probe;
}

ExtractionSpace::Volume localVolume(const QUrl &folder)
{
    if (testProbe()) {
        return testProbe()(folder);
    }
    return ExtractionSpace::localVolume(folder.toLocalFile());
}

void decide(const QPointer<QWidget> &window,
            const QString &name,
            const ExtractionSpace::Estimate &estimate,
            const ExtractionSpace::Volume &destination,
            const ExtractionSpace::Volume &temporary,
            const ExtractionSpaceCheck::Proceed &proceed,
            const ExtractionSpaceCheck::Status &status)
{
    if (!window) {
        return;
    }
    const ExtractionSpace::Assessment assessment = ExtractionSpace::assess(name, estimate, destination, temporary);
    if (assessment.mayNotFit) {
        const bool accepted = ConfirmPrompt::ask(window,
                                                 QMessageBox::Warning,
                                                 i18nc("@title:window", "Space May Run Out"),
                                                 assessment.text,
                                                 KGuiItem(i18nc("@action:button", "Extract Anyway"), QStringLiteral("archive-extract")));
        // The prompt runs an event loop, so the window may have closed.
        if (!window) {
            return;
        }
        if (!accepted) {
            if (status) {
                status(i18nc("@info:status %1 is a file name", "Extracting %1 was canceled.", name));
            }
            return;
        }
    } else if (assessment.unknown && status) {
        status(i18nc("@info:status %1 is a file name",
                     "The space needed to extract %1 could not be fully estimated. If space runs out, the extraction stops with an error.",
                     name));
    } else if (status) {
        status(QString());
    }
    proceed();
}
}

void ExtractionSpaceCheck::run(QWidget *window,
                               const QString &archivePath,
                               const QUrl &destinationFolder,
                               ExtractionSpace::Extractor extractor,
                               Proceed proceed,
                               Status status)
{
    const QPointer<QWidget> safeWindow(window);
    const QString name = QFileInfo(archivePath).fileName();
    auto *watcher = new QFutureWatcher<ExtractionSpace::Estimate>(window);
    QObject::connect(watcher, &QFutureWatcher<ExtractionSpace::Estimate>::finished, window, [=] {
        const ExtractionSpace::Estimate estimate = watcher->result();
        watcher->deleteLater();
        ExtractionSpace::Volume temporary;
        if (estimate.temporaryBytes > 0) {
            temporary = localVolume(QUrl::fromLocalFile(ExtractionSpace::temporaryFolder()));
            temporary.path = ExtractionSpace::temporaryFolder();
        }
        const QString shownDestination = destinationFolder.toDisplayString(QUrl::PreferLocalFile);
        if (testProbe() || destinationFolder.isLocalFile()) {
            ExtractionSpace::Volume destination = localVolume(destinationFolder);
            destination.path = shownDestination;
            decide(safeWindow, name, estimate, destination, temporary, proceed, status);
            return;
        }
        // A remote location reports free space only through its KIO worker.
        KIO::FileSystemFreeSpaceJob *job = KIO::fileSystemFreeSpace(destinationFolder);
        job->setUiDelegate(nullptr);
        QObject::connect(job, &KJob::result, window, [=](KJob *) {
            ExtractionSpace::Volume destination;
            destination.path = shownDestination;
            destination.id = destinationFolder.adjusted(QUrl::RemovePath | QUrl::RemoveQuery | QUrl::RemoveFragment).toString();
            if (!job->error()) {
                destination.available = qint64(job->availableSize());
            }
            decide(safeWindow, name, estimate, destination, temporary, proceed, status);
        });
    });
    watcher->setFuture(QtConcurrent::run([archivePath, extractor] {
        return ExtractionSpace::estimate(archivePath, extractor);
    }));
    if (status) {
        status(i18nc("@info:status %1 is a file name", "Checking the space needed to extract %1…", name));
    }
}

void ExtractionSpaceCheck::setProbeForTesting(Probe probe)
{
    testProbe() = std::move(probe);
}
