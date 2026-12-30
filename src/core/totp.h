// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QCryptographicHash>
#include <QString>

#include <optional>

/// Time-based one-time passwords (RFC 6238) from otpauth:// addresses, as pass-otp stores them (M37).
namespace Totp
{
struct Parameters {
    QByteArray secret;
    int digits = 6;
    int period = 30;
    QCryptographicHash::Algorithm algorithm = QCryptographicHash::Sha1;
    QString issuer;
    QString account;
};

/// Decodes RFC 4648 base32, ignoring case, spaces and padding; an empty array when @p text isn't base32.
QByteArray base32Decode(const QString &text);
/// The parameters of an otpauth://totp/ address, or nullopt for other or invalid addresses, including counter-based hotp.
std::optional<Parameters> parseUri(const QString &uri);
/// The one-time password at @p unixSeconds.
QString code(const Parameters &parameters, qint64 unixSeconds);
/// The seconds until the code at @p unixSeconds changes.
int secondsRemaining(const Parameters &parameters, qint64 unixSeconds);
}
