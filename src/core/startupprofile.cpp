// SPDX-License-Identifier: GPL-3.0-or-later

#include "startupprofile.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>
#include <memory>

#include <time.h>
#include <unistd.h>

namespace StartupProfile
{
namespace
{
qint64 statusKiB(const QByteArray &status, QByteArrayView field)
{
    for (const QByteArray &line : status.split('\n')) {
        if (!line.startsWith(field) || line.size() <= field.size() || line.at(field.size()) != ':') {
            continue;
        }
        QByteArray value = line.mid(field.size() + 1).trimmed();
        if (value.endsWith("kB")) {
            value.chop(2);
        }
        bool ok = false;
        const qint64 kib = value.trimmed().toLongLong(&ok);
        return ok ? kib : -1;
    }
    return -1;
}

QByteArray readProcFile(const char *path)
{
    // Files in /proc report a size of zero, so they're read until the end.
    QFile file(QString::fromLatin1(path));
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

struct State {
    Recorder recorder;
    bool fromProcessStart = false;
    bool finished = false;
};

std::unique_ptr<State> &state()
{
    static std::unique_ptr<State> instance;
    return instance;
}
}

Memory parseStatus(const QByteArray &status)
{
    return {statusKiB(status, "VmRSS"), statusKiB(status, "VmHWM")};
}

Memory currentMemory()
{
    return parseStatus(readProcFile("/proc/self/status"));
}

std::optional<qint64> parseStartTicks(const QByteArray &stat)
{
    // The command name, field 2, is in parentheses and may contain spaces and
    // parentheses itself, so fields are counted after the last ')'.
    const qsizetype close = stat.lastIndexOf(')');
    if (close < 0) {
        return std::nullopt;
    }
    const QList<QByteArray> fields = stat.mid(close + 1).simplified().split(' ');
    // Field 3, the state, is the first after the name; the start time is field 22.
    constexpr qsizetype startTimeIndex = 22 - 3;
    if (fields.size() <= startTimeIndex) {
        return std::nullopt;
    }
    bool ok = false;
    const qint64 ticks = fields.at(startTimeIndex).toLongLong(&ok);
    if (!ok || ticks < 0) {
        return std::nullopt;
    }
    return ticks;
}

std::optional<double> processAgeMilliseconds()
{
    const std::optional<qint64> ticks = parseStartTicks(readProcFile("/proc/self/stat"));
    const long ticksPerSecond = sysconf(_SC_CLK_TCK);
    timespec now{};
    if (!ticks || ticksPerSecond <= 0 || clock_gettime(CLOCK_BOOTTIME, &now) != 0) {
        return std::nullopt;
    }
    const double sinceBoot = double(now.tv_sec) * 1000.0 + double(now.tv_nsec) / 1.0e6;
    const double started = double(*ticks) * 1000.0 / double(ticksPerSecond);
    if (sinceBoot < started) {
        return std::nullopt;
    }
    return sinceBoot - started;
}

Recorder::Recorder(double originMilliseconds)
    : m_origin(originMilliseconds)
{
    m_clock.start();
}

void Recorder::mark(const QString &name)
{
    mark(name, m_origin + double(m_clock.nsecsElapsed()) / 1.0e6, currentMemory());
}

void Recorder::mark(const QString &name, double milliseconds, Memory memory)
{
    m_marks.append({name, milliseconds, memory});
}

QList<Mark> Recorder::marks() const
{
    return m_marks;
}

bool Recorder::contains(const QString &name) const
{
    return std::any_of(m_marks.cbegin(), m_marks.cend(), [&name](const Mark &mark) {
        return mark.name == name;
    });
}

QByteArray Recorder::toJson(const QJsonObject &run) const
{
    QJsonArray marks;
    for (const Mark &mark : m_marks) {
        marks.append(QJsonObject{
            {QStringLiteral("name"), mark.name},
            // Microsecond precision is enough and keeps the lines short.
            {QStringLiteral("ms"), qRound64(mark.milliseconds * 1000.0) / 1000.0},
            {QStringLiteral("rssKiB"), mark.memory.residentKiB},
            {QStringLiteral("peakKiB"), mark.memory.peakKiB},
        });
    }
    return QJsonDocument(QJsonObject{{QStringLiteral("run"), run}, {QStringLiteral("marks"), marks}}).toJson(QJsonDocument::Compact);
}

bool Recorder::appendTo(const QString &path, const QJsonObject &run, QString *error) const
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append)) {
        if (error) {
            *error = file.errorString();
        }
        return false;
    }
    const QByteArray line = toJson(run) + '\n';
    if (file.write(line) != line.size()) {
        if (error) {
            *error = file.errorString();
        }
        return false;
    }
    return true;
}

bool enabled()
{
    return !outputPath().isEmpty();
}

QString outputPath()
{
    return qEnvironmentVariable("OPUSFM_STARTUP_PROFILE");
}

void begin()
{
    if (!enabled() || state()) {
        return;
    }
    const std::optional<double> age = processAgeMilliseconds();
    state() = std::make_unique<State>(State{Recorder(age.value_or(0)), age.has_value(), false});
    state()->recorder.mark(QStringLiteral("main"));
}

void mark(const QString &name)
{
    if (const auto &current = state()) {
        current->recorder.mark(name);
    }
}

bool marked(const QString &name)
{
    const auto &current = state();
    return current && current->recorder.contains(name);
}

bool originIsProcessStart()
{
    const auto &current = state();
    return current && current->fromProcessStart;
}

bool finish(QJsonObject run)
{
    const auto &current = state();
    if (!current || current->finished) {
        return false;
    }
    current->finished = true;
    run.insert(QStringLiteral("origin"), current->fromProcessStart ? QStringLiteral("process") : QStringLiteral("main"));
    QString error;
    if (!current->recorder.appendTo(outputPath(), run, &error)) {
        qWarning("Could not write the startup profile to %s: %s", qPrintable(outputPath()), qPrintable(error));
        return false;
    }
    return true;
}
}
