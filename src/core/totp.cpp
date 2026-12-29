// SPDX-License-Identifier: GPL-3.0-or-later

#include "totp.h"

#include <QMessageAuthenticationCode>
#include <QUrl>
#include <QUrlQuery>

using namespace Qt::StringLiterals;

namespace Totp
{
QByteArray base32Decode(const QString &text)
{
    static const QString alphabet = u"ABCDEFGHIJKLMNOPQRSTUVWXYZ234567"_s;
    QByteArray result;
    quint64 buffer = 0;
    int bits = 0;
    for (const QChar character : text) {
        if (character.isSpace() || character == u'-') {
            continue;
        }
        if (character == u'=') {
            break;
        }
        const qsizetype value = alphabet.indexOf(character.toUpper());
        if (value < 0) {
            return {};
        }
        buffer = (buffer << 5) | quint64(value);
        bits += 5;
        if (bits >= 8) {
            bits -= 8;
            result.append(char((buffer >> bits) & 0xFF));
        }
    }
    return result;
}

std::optional<Parameters> parseUri(const QString &uri)
{
    const QUrl url(uri.trimmed());
    if (url.scheme().compare(u"otpauth"_s, Qt::CaseInsensitive) != 0 || url.host().compare(u"totp"_s, Qt::CaseInsensitive) != 0) {
        return std::nullopt;
    }
    const QUrlQuery query(url);
    Parameters parameters;
    parameters.secret = base32Decode(query.queryItemValue(u"secret"_s, QUrl::FullyDecoded));
    if (parameters.secret.isEmpty()) {
        return std::nullopt;
    }
    if (query.hasQueryItem(u"digits"_s)) {
        bool ok = false;
        parameters.digits = query.queryItemValue(u"digits"_s).toInt(&ok);
        if (!ok || parameters.digits < 6 || parameters.digits > 10) {
            return std::nullopt;
        }
    }
    if (query.hasQueryItem(u"period"_s)) {
        bool ok = false;
        parameters.period = query.queryItemValue(u"period"_s).toInt(&ok);
        if (!ok || parameters.period < 1 || parameters.period > 3600) {
            return std::nullopt;
        }
    }
    const QString algorithm = query.queryItemValue(u"algorithm"_s).toUpper();
    if (algorithm == u"SHA256"_s) {
        parameters.algorithm = QCryptographicHash::Sha256;
    } else if (algorithm == u"SHA512"_s) {
        parameters.algorithm = QCryptographicHash::Sha512;
    } else if (!algorithm.isEmpty() && algorithm != u"SHA1"_s) {
        return std::nullopt;
    }
    QString label = url.path(QUrl::FullyDecoded);
    if (label.startsWith(u'/')) {
        label.remove(0, 1);
    }
    const qsizetype colon = label.indexOf(u':');
    parameters.account = colon >= 0 ? label.mid(colon + 1).trimmed() : label;
    parameters.issuer = query.queryItemValue(u"issuer"_s, QUrl::FullyDecoded);
    if (parameters.issuer.isEmpty() && colon >= 0) {
        parameters.issuer = label.left(colon).trimmed();
    }
    return parameters;
}

QString code(const Parameters &parameters, qint64 unixSeconds)
{
    const quint64 counter = quint64(std::max<qint64>(unixSeconds, 0) / std::max(parameters.period, 1));
    QByteArray message(8, '\0');
    for (int i = 7; i >= 0; --i) {
        message[i] = char((counter >> ((7 - i) * 8)) & 0xFF);
    }
    const QByteArray hash = QMessageAuthenticationCode::hash(message, parameters.secret, parameters.algorithm);
    const int offset = hash.at(hash.size() - 1) & 0x0F;
    const quint32 binary = (quint32(quint8(hash.at(offset)) & 0x7F) << 24) | (quint32(quint8(hash.at(offset + 1))) << 16)
        | (quint32(quint8(hash.at(offset + 2))) << 8) | quint32(quint8(hash.at(offset + 3)));
    quint64 modulus = 1;
    for (int i = 0; i < parameters.digits; ++i) {
        modulus *= 10;
    }
    return QString::number(quint64(binary) % modulus).rightJustified(parameters.digits, u'0');
}

int secondsRemaining(const Parameters &parameters, qint64 unixSeconds)
{
    const int period = std::max(parameters.period, 1);
    return period - int(std::max<qint64>(unixSeconds, 0) % period);
}
}
