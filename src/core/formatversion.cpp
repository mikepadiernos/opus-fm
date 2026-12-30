// SPDX-License-Identifier: GPL-3.0-or-later

#include "formatversion.h"

#include <QJsonValue>

#include <cmath>

namespace FormatVersion
{
Check check(const QJsonValue &version, int newest)
{
    const double number = version.toDouble();
    if (!version.isDouble() || number != std::trunc(number) || number < 1) {
        return Check::Invalid;
    }
    return number > newest ? Check::Newer : Check::Supported;
}
}
