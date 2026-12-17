// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <optional>

/**
 * Timing and memory marks for profiling startup, opening Preferences and
 * switching its pages (#477).
 *
 * Recording is off unless the OPUSFM_STARTUP_PROFILE environment variable
 * names a file. Each run then appends one line of JSON to it: the run's
 * details and every mark, in milliseconds since the process started, with
 * the resident and peak memory at that point. tools/benchmark/startup.py
 * runs the app and summarises the lines.
 */
namespace StartupProfile
{
/// Resident and peak resident memory, in KiB; -1 when unknown.
struct Memory {
    qint64 residentKiB = -1;
    qint64 peakKiB = -1;
};

struct Mark {
    QString name;
    /// Since the process started, or since begin() when that isn't known.
    double milliseconds = 0;
    Memory memory;
};

/// Reads VmRSS and VmHWM from the text of /proc/<pid>/status.
Memory parseStatus(const QByteArray &status);

/// The memory of this process; unknown fields are -1.
Memory currentMemory();

/**
 * Reads the start time, field 22, from the text of /proc/<pid>/stat.
 * @returns clock ticks since boot, or nothing when @p stat is malformed
 */
std::optional<qint64> parseStartTicks(const QByteArray &stat);

/**
 * How long before now this process started, from /proc/self/stat, to the
 * resolution of the kernel's clock ticks.
 */
std::optional<double> processAgeMilliseconds();

/// Collects marks against one clock.
class Recorder
{
public:
    /**
     * Starts the clock.
     * @param originMilliseconds how long the process had run when the
     *        clock started; marks are offset by it
     */
    explicit Recorder(double originMilliseconds = 0);

    void mark(const QString &name);
    /// Records a mark at a given time, for tests.
    void mark(const QString &name, double milliseconds, Memory memory);
    QList<Mark> marks() const;
    bool contains(const QString &name) const;

    /**
     * One compact line of JSON: {"run": @p run, "marks": [{"name", "ms",
     * "rssKiB", "peakKiB"}…]}, without a trailing newline.
     */
    QByteArray toJson(const QJsonObject &run) const;

    /// Appends toJson() and a newline to @p path; false with @p error otherwise.
    bool appendTo(const QString &path, const QJsonObject &run, QString *error = nullptr) const;

private:
    QElapsedTimer m_clock;
    double m_origin = 0;
    QList<Mark> m_marks;
};

/// Whether OPUSFM_STARTUP_PROFILE names a file.
bool enabled();

/// The file named by OPUSFM_STARTUP_PROFILE.
QString outputPath();

/**
 * Starts recording for the process when enabled(), and marks "main". Call
 * it first in main(). The clock's origin is the process start when
 * /proc/self/stat can be read, so "main" includes loading the libraries.
 */
void begin();

/// Records a mark when recording; does nothing otherwise.
void mark(const QString &name);

/// Whether a mark of that name was recorded.
bool marked(const QString &name);

/// Whether the origin is the process start rather than begin().
bool originIsProcessStart();

/**
 * Appends the run to outputPath() once; later calls do nothing.
 * @param run the run's details; "origin" is added
 * @returns false when recording is off or the file can't be written
 */
bool finish(QJsonObject run);
}
