// SPDX-License-Identifier: GPL-3.0-or-later

#include "statusreader.h"

#include <algorithm>

StatusReader::StatusReader(QObject *parent)
    : QObject(parent)
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(0);
    connect(&m_timer, &QTimer::timeout, this, &StatusReader::startPending);
}

StatusReader::~StatusReader() = default;

void StatusReader::setDelay(int milliseconds)
{
    m_timer.setInterval(std::max(0, milliseconds));
}

int StatusReader::delay() const
{
    return m_timer.interval();
}

bool StatusReader::isReading() const
{
    return m_timer.isActive() || m_running;
}

void StatusReader::cancel()
{
    ++m_generation;
    m_timer.stop();
    m_start = nullptr;
    m_running = false;
}

quint64 StatusReader::begin()
{
    // Watchers of earlier reads see a different generation and drop their results.
    m_running = false;
    return ++m_generation;
}

void StatusReader::schedule()
{
    if (m_timer.interval() == 0) {
        m_timer.stop();
        startPending();
        return;
    }
    m_timer.start();
}

void StatusReader::startPending()
{
    if (const auto start = std::exchange(m_start, nullptr)) {
        start();
    }
}
