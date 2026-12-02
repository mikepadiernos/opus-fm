// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QTimer>
#include <QtConcurrentRun>

#include <functional>
#include <type_traits>
#include <utility>

/**
 * Reads a status that may be slow, such as a D-Bus property or a folder scan,
 * off the GUI thread and applies the result on it, so that pages showing the
 * status stay responsive (#399).
 *
 * Only the result of the latest read is applied: starting a read, or
 * cancel(), drops the results of earlier ones that are still running. With a
 * delay, reads started in quick succession, for example while a path is
 * typed, collapse into one that starts once the input settles.
 *
 * The read runs on a thread-pool thread, so it must only use values it
 * captured and thread-safe functions; it must not touch widgets. The apply
 * function runs on the reader's thread, and never after the reader is
 * destroyed. A read that is still running then finishes in the background and
 * its result is discarded.
 */
class StatusReader : public QObject
{
    Q_OBJECT

public:
    explicit StatusReader(QObject *parent = nullptr);
    ~StatusReader() override;

    /// Waits @p milliseconds after the last read() before starting it; 0, the default, starts it at once.
    void setDelay(int milliseconds);
    int delay() const;

    /// Whether a read is waiting for its delay or running, and its result will be applied.
    bool isReading() const;

    /// Drops the pending read, and the results of the reads still running.
    void cancel();

    template<typename Read, typename Apply>
    void read(Read read, Apply apply)
    {
        using Result = std::invoke_result_t<Read>;
        const quint64 generation = begin();
        m_start = [this, generation, read = std::move(read), apply = std::move(apply)]() mutable {
            auto *watcher = new QFutureWatcher<Result>(this);
            connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher, generation, apply] {
                watcher->deleteLater();
                if (generation != m_generation) {
                    return;
                }
                m_running = false;
                apply(watcher->result());
                Q_EMIT applied();
            });
            m_running = true;
            watcher->setFuture(QtConcurrent::run(std::move(read)));
        };
        schedule();
    }

Q_SIGNALS:
    /// The latest read finished and its result was applied.
    void applied();

private:
    quint64 begin();
    void schedule();
    void startPending();

    QTimer m_timer;
    std::function<void()> m_start;
    quint64 m_generation = 0;
    bool m_running = false;
};
