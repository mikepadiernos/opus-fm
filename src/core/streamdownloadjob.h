// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "downloadlinks.h"

#include <KJob>

#include <QPointer>
#include <QString>
#include <QStringList>

#include <optional>

class QProcess;

/// Downloads an HLS or DASH stream with yt-dlp, which merges its parts with ffmpeg (M33).
class StreamDownloadJob : public KJob
{
    Q_OBJECT

public:
    struct Progress {
        qint64 downloaded = -1;
        qint64 total = -1;
        qint64 speed = -1;
    };

    /**
     * @param program the yt-dlp executable
     * @param folder the local folder to save in
     * @param baseName the file name without an extension; yt-dlp adds the container's
     */
    StreamDownloadJob(const QString &program, const DownloadLinks::Link &link, const QString &folder, const QString &baseName, QObject *parent = nullptr);
    ~StreamDownloadJob() override;

    void start() override;
    /// The saved file, once yt-dlp has reported it.
    QString filePath() const;

    /// yt-dlp from the search path, or an empty string when it isn't installed.
    static QString findProgram();
    static QStringList arguments(const DownloadLinks::Link &link, const QString &folder, const QString &baseName);
    /// The progress in a line of yt-dlp's output, when it is a progress line.
    static std::optional<Progress> parseProgress(const QString &line);
    /// The saved file's path in a line of yt-dlp's output, or an empty string.
    static QString filePathFrom(const QString &line);

protected:
    bool doKill() override;

private:
    void readOutput();
    void processLine(const QString &line);
    void finish(int exitCode, bool crashed);

    QString m_program;
    DownloadLinks::Link m_link;
    QString m_folder;
    QString m_baseName;
    QPointer<QProcess> m_process;
    QByteArray m_buffer;
    QString m_filePath;
    QString m_lastError;
};
