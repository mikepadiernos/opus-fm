// SPDX-License-Identifier: GPL-3.0-or-later

#include "streamdownloadjob.h"

#include <KLocalizedString>

#include <QProcess>
#include <QStandardPaths>
#include <QTimer>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
constexpr QLatin1StringView progressPrefix = "opusfm-progress "_L1;
constexpr QLatin1StringView filePrefix = "opusfm-file "_L1;

qint64 number(const QString &text)
{
    bool ok = false;
    const double value = text.toDouble(&ok);
    return ok && value >= 0 ? qint64(value) : -1;
}
}

StreamDownloadJob::StreamDownloadJob(const QString &program, const DownloadLinks::Link &link, const QString &folder, const QString &baseName, QObject *parent)
    : KJob(parent)
    , m_program(program)
    , m_link(link)
    , m_folder(folder)
    , m_baseName(baseName)
{
    setCapabilities(Killable);
}

StreamDownloadJob::~StreamDownloadJob()
{
    if (m_process) {
        m_process->disconnect(this);
        m_process->kill();
        m_process->waitForFinished(1000);
    }
}

QString StreamDownloadJob::findProgram()
{
    return QStandardPaths::findExecutable(u"yt-dlp"_s);
}

QStringList StreamDownloadJob::arguments(const DownloadLinks::Link &link, const QString &folder, const QString &baseName)
{
    QString name = baseName;
    // yt-dlp reads the file name as an output template.
    name.replace(u'%', "%%"_L1);
    QStringList arguments = {u"--newline"_s,
                             u"--progress"_s,
                             u"--no-simulate"_s,
                             u"--no-playlist"_s,
                             u"--no-mtime"_s,
                             u"--progress-template"_s,
                             u"download:"_s + progressPrefix
                                 + u"%(progress.downloaded_bytes)s %(progress.total_bytes,progress.total_bytes_estimate)s %(progress.speed)s"_s,
                             u"--print"_s,
                             u"after_move:"_s + filePrefix + u"%(filepath)s"_s,
                             u"--paths"_s,
                             folder,
                             u"--output"_s,
                             name + u".%(ext)s"_s};
    for (const DownloadLinks::Header &header : link.headers) {
        arguments << u"--add-header"_s << header.name + u':' + header.value;
    }
    arguments << u"--"_s << link.url.toString(QUrl::FullyEncoded);
    return arguments;
}

std::optional<StreamDownloadJob::Progress> StreamDownloadJob::parseProgress(const QString &line)
{
    if (!line.startsWith(progressPrefix)) {
        return std::nullopt;
    }
    const QStringList fields = line.mid(progressPrefix.size()).split(u' ', Qt::SkipEmptyParts);
    if (fields.size() != 3) {
        return std::nullopt;
    }
    return Progress{number(fields.at(0)), number(fields.at(1)), number(fields.at(2))};
}

QString StreamDownloadJob::filePathFrom(const QString &line)
{
    return line.startsWith(filePrefix) ? line.mid(filePrefix.size()) : QString();
}

QString StreamDownloadJob::filePath() const
{
    return m_filePath;
}

void StreamDownloadJob::start()
{
    if (m_program.isEmpty()) {
        setError(UserDefinedError);
        setErrorText(i18nc("@info", "Stream downloads need yt-dlp, which isn't installed. Install it from your distribution's packages and try again."));
        QTimer::singleShot(0, this, [this] {
            emitResult();
        });
        return;
    }
    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::MergedChannels);
    connect(m_process, &QProcess::readyRead, this, &StreamDownloadJob::readOutput);
    connect(m_process, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus status) {
        finish(exitCode, status == QProcess::CrashExit);
    });
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError processError) {
        if (processError == QProcess::FailedToStart) {
            setError(UserDefinedError);
            setErrorText(i18nc("@info %1 is a program", "Could not start %1.", m_program));
            emitResult();
        }
    });
    m_process->start(m_program, arguments(m_link, m_folder, m_baseName));
}

bool StreamDownloadJob::doKill()
{
    if (m_process) {
        // yt-dlp keeps its partial files, so running it again resumes the download.
        QProcess *process = m_process;
        process->disconnect(this);
        process->setParent(nullptr);
        connect(process, &QProcess::finished, process, &QObject::deleteLater);
        process->terminate();
        QTimer::singleShot(std::chrono::seconds(3), process, &QProcess::kill);
        m_process = nullptr;
    }
    return true;
}

void StreamDownloadJob::readOutput()
{
    m_buffer += m_process->readAll();
    qsizetype newline;
    while ((newline = m_buffer.indexOf('\n')) >= 0) {
        const QString line = QString::fromUtf8(m_buffer.left(newline)).trimmed();
        m_buffer.remove(0, newline + 1);
        processLine(line);
    }
}

void StreamDownloadJob::processLine(const QString &line)
{
    if (const auto progress = parseProgress(line)) {
        if (progress->total > 0) {
            setTotalAmount(Bytes, progress->total);
        }
        if (progress->downloaded >= 0) {
            setProcessedAmount(Bytes, progress->downloaded);
            if (progress->total > 0) {
                setPercent(static_cast<unsigned long>(std::clamp<qint64>(progress->downloaded * 100 / progress->total, 0, 100)));
            }
        }
        if (progress->speed >= 0) {
            emitSpeed(progress->speed);
        }
    } else if (const QString path = filePathFrom(line); !path.isEmpty()) {
        m_filePath = path;
    } else if (line.startsWith("ERROR:"_L1)) {
        m_lastError = line.mid(6).trimmed();
    }
}

void StreamDownloadJob::finish(int exitCode, bool crashed)
{
    if (m_process) {
        m_buffer += m_process->readAll();
    }
    if (!m_buffer.isEmpty()) {
        processLine(QString::fromUtf8(m_buffer).trimmed());
        m_buffer.clear();
    }
    if (crashed || exitCode != 0) {
        setError(UserDefinedError);
        setErrorText(!m_lastError.isEmpty() ? m_lastError : i18nc("@info %1 is an exit code", "yt-dlp stopped with exit code %1.", exitCode));
    } else {
        setPercent(100);
    }
    emitResult();
}
