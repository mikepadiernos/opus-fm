// SPDX-License-Identifier: GPL-3.0-or-later

#include "downloadlinks.h"

#include <KLocalizedString>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QMimeData>
#include <QRegularExpression>
#include <QSet>
#include <QUrlQuery>

#include <optional>

using namespace Qt::StringLiterals;

namespace
{
struct Alias {
    QLatin1StringView prefix;
    QLatin1StringView head;
    QLatin1StringView tail;
};

constexpr Alias aliases[] = {
    {"thunder://"_L1, "AA"_L1, "ZZ"_L1},
    {"flashget://"_L1, "[FLASHGET]"_L1, "[FLASHGET]"_L1},
    {"qqdl://"_L1, ""_L1, ""_L1},
};

bool isAlias(const QString &address)
{
    for (const Alias &alias : aliases) {
        if (address.startsWith(alias.prefix, Qt::CaseInsensitive)) {
            return true;
        }
    }
    return false;
}

std::optional<DownloadLinks::Link> linkFromUrl(const QUrl &url)
{
    if (!url.isValid()) {
        return std::nullopt;
    }
    const QString scheme = url.scheme().toLower();
    if (scheme == "magnet"_L1) {
        if (!QUrlQuery(url).hasQueryItem(u"xt"_s)) {
            return std::nullopt;
        }
        return DownloadLinks::Link{url, DownloadLinks::Kind::Magnet, {}, {}};
    }
    if (!DownloadLinks::isDownloadScheme(scheme) || url.host().isEmpty()) {
        return std::nullopt;
    }
    return DownloadLinks::Link{url, DownloadLinks::kindFor(url), {}, {}};
}

std::optional<DownloadLinks::Link> linkFromToken(const QString &token)
{
    QString text = token.trimmed();
    if (text.size() >= 2
        && ((text.front() == u'<' && text.back() == u'>') || (text.front() == u'"' && text.back() == u'"')
            || (text.front() == u'\'' && text.back() == u'\''))) {
        text = text.mid(1, text.size() - 2).trimmed();
    }
    while (!text.isEmpty() && (text.back() == u',' || text.back() == u';')) {
        text.chop(1);
    }
    if (text.isEmpty()) {
        return std::nullopt;
    }
    if (DownloadLinks::isInfoHash(text)) {
        return linkFromUrl(QUrl(u"magnet:?xt=urn:btih:"_s + text));
    }
    if (isAlias(text)) {
        const QUrl decoded = DownloadLinks::decodeAlias(text);
        return decoded.isEmpty() ? std::nullopt : linkFromUrl(decoded);
    }
    return linkFromUrl(QUrl(text, QUrl::TolerantMode));
}

/// Parses "Name: value", as in curl's -H, wget's --header and HTTP itself.
std::optional<DownloadLinks::Header> headerFromLine(const QString &line)
{
    const qsizetype colon = line.indexOf(u':');
    if (colon <= 0) {
        return std::nullopt;
    }
    const QString name = line.left(colon).trimmed();
    if (name.isEmpty() || name.contains(u' ')) {
        return std::nullopt;
    }
    return DownloadLinks::Header{name, line.mid(colon + 1).trimmed()};
}

/// Adds or replaces a header, matching names without regard to case.
void setHeader(QList<DownloadLinks::Header> &headers, const DownloadLinks::Header &header)
{
    for (DownloadLinks::Header &existing : headers) {
        if (existing.name.compare(header.name, Qt::CaseInsensitive) == 0) {
            existing.value = header.value;
            return;
        }
    }
    headers.append(header);
}

QString programName(const QString &argument)
{
    QString name = argument.section(u'/', -1).toLower();
    if (name.endsWith(".exe"_L1)) {
        name.chop(4);
    }
    return name;
}

bool isDownloadCommand(const QString &argument)
{
    static const QStringList programs = {u"curl"_s, u"wget"_s, u"wget2"_s, u"aria2c"_s, u"axel"_s};
    return programs.contains(programName(argument));
}

struct CommandOptions {
    QStringList header;
    QStringList userAgent;
    QStringList referer;
    QStringList cookie;
    QStringList output;
    QStringList url;
    /// Other options that take a value, which is skipped.
    QStringList valued;

    bool takesValue(const QString &option) const
    {
        return header.contains(option) || userAgent.contains(option) || referer.contains(option) || cookie.contains(option) || output.contains(option)
            || url.contains(option) || valued.contains(option);
    }
};

CommandOptions optionsFor(const QString &program)
{
    if (program == "curl"_L1) {
        return {{u"-H"_s, u"--header"_s},
                {u"-A"_s, u"--user-agent"_s},
                {u"-e"_s, u"--referer"_s},
                {u"-b"_s, u"--cookie"_s},
                {u"-o"_s, u"--output"_s},
                {u"--url"_s},
                {u"-X"_s,
                 u"--request"_s,
                 u"-d"_s,
                 u"--data"_s,
                 u"--data-raw"_s,
                 u"--data-binary"_s,
                 u"--data-urlencode"_s,
                 u"--data-ascii"_s,
                 u"-F"_s,
                 u"--form"_s,
                 u"-u"_s,
                 u"--user"_s,
                 u"-x"_s,
                 u"--proxy"_s,
                 u"-U"_s,
                 u"--proxy-user"_s,
                 u"-m"_s,
                 u"--max-time"_s,
                 u"--connect-timeout"_s,
                 u"-r"_s,
                 u"--range"_s,
                 u"-c"_s,
                 u"--cookie-jar"_s,
                 u"-T"_s,
                 u"--upload-file"_s,
                 u"-w"_s,
                 u"--write-out"_s,
                 u"-K"_s,
                 u"--config"_s,
                 u"--retry"_s,
                 u"--retry-delay"_s,
                 u"--retry-max-time"_s,
                 u"-Y"_s,
                 u"--speed-limit"_s,
                 u"-y"_s,
                 u"--speed-time"_s,
                 u"--limit-rate"_s,
                 u"-C"_s,
                 u"--continue-at"_s,
                 u"-E"_s,
                 u"--cert"_s,
                 u"--cacert"_s,
                 u"--key"_s,
                 u"--resolve"_s,
                 u"--interface"_s,
                 u"-z"_s,
                 u"--time-cond"_s,
                 u"--output-dir"_s,
                 u"--max-filesize"_s,
                 u"--max-redirs"_s,
                 u"--proto"_s,
                 u"--proto-redir"_s,
                 u"--dns-servers"_s,
                 u"-P"_s,
                 u"--ftp-port"_s}};
    }
    if (program == "wget"_L1 || program == "wget2"_L1) {
        return {{u"--header"_s},
                {u"-U"_s, u"--user-agent"_s},
                {u"--referer"_s},
                {},
                {u"-O"_s, u"--output-document"_s},
                {},
                {u"-P"_s,
                 u"--directory-prefix"_s,
                 u"-o"_s,
                 u"--output-file"_s,
                 u"-a"_s,
                 u"--append-output"_s,
                 u"-t"_s,
                 u"--tries"_s,
                 u"-T"_s,
                 u"--timeout"_s,
                 u"-w"_s,
                 u"--wait"_s,
                 u"--limit-rate"_s,
                 u"-e"_s,
                 u"--execute"_s,
                 u"-i"_s,
                 u"--input-file"_s,
                 u"-B"_s,
                 u"--base"_s,
                 u"--user"_s,
                 u"--password"_s,
                 u"--http-user"_s,
                 u"--http-password"_s,
                 u"--post-data"_s,
                 u"--post-file"_s,
                 u"--load-cookies"_s,
                 u"--save-cookies"_s,
                 u"-Q"_s,
                 u"--quota"_s,
                 u"-l"_s,
                 u"--level"_s,
                 u"-A"_s,
                 u"--accept"_s,
                 u"-R"_s,
                 u"--reject"_s,
                 u"-D"_s,
                 u"--domains"_s,
                 u"--method"_s,
                 u"--body-data"_s,
                 u"--body-file"_s,
                 u"--max-redirect"_s}};
    }
    if (program == "aria2c"_L1) {
        return {{u"--header"_s},
                {u"-U"_s, u"--user-agent"_s},
                {u"--referer"_s},
                {},
                {u"-o"_s, u"--out"_s},
                {},
                {u"-d"_s,
                 u"--dir"_s,
                 u"-x"_s,
                 u"--max-connection-per-server"_s,
                 u"-s"_s,
                 u"--split"_s,
                 u"-k"_s,
                 u"--min-split-size"_s,
                 u"-j"_s,
                 u"--max-concurrent-downloads"_s,
                 u"-i"_s,
                 u"--input-file"_s,
                 u"-l"_s,
                 u"--log"_s,
                 u"--load-cookies"_s,
                 u"--all-proxy"_s,
                 u"--http-user"_s,
                 u"--http-passwd"_s,
                 u"--max-overall-download-limit"_s,
                 u"--max-download-limit"_s}};
    }
    // axel
    return {{u"-H"_s, u"--header"_s},
            {u"-U"_s, u"--user-agent"_s},
            {},
            {},
            {u"-o"_s, u"--output"_s},
            {},
            {u"-n"_s, u"--num-connections"_s, u"-s"_s, u"--max-speed"_s, u"-T"_s, u"--timeout"_s}};
}

QString decodeEntities(QString text)
{
    static const QRegularExpression numeric(u"&#(x[0-9a-fA-F]+|[0-9]+);"_s);
    QString decoded;
    qsizetype last = 0;
    auto it = numeric.globalMatch(text);
    while (it.hasNext()) {
        const auto match = it.next();
        decoded += QStringView(text).mid(last, match.capturedStart() - last);
        const QString value = match.captured(1);
        bool ok = false;
        const uint code = value.startsWith(u'x') ? value.mid(1).toUInt(&ok, 16) : value.toUInt(&ok);
        if (ok && code > 0 && code <= 0x10FFFF) {
            const char32_t character = code;
            decoded += QString::fromUcs4(&character, 1);
        } else {
            decoded += match.captured();
        }
        last = match.capturedEnd();
    }
    decoded += QStringView(text).mid(last);
    decoded.replace("&quot;"_L1, "\""_L1);
    decoded.replace("&apos;"_L1, "'"_L1);
    decoded.replace("&lt;"_L1, "<"_L1);
    decoded.replace("&gt;"_L1, ">"_L1);
    decoded.replace("&amp;"_L1, "&"_L1);
    return decoded;
}

void collectJson(const QJsonValue &value, QList<DownloadLinks::Link> &links)
{
    if (value.isString()) {
        if (const auto link = linkFromToken(value.toString())) {
            links.append(*link);
        }
        return;
    }
    if (value.isArray()) {
        const QJsonArray array = value.toArray();
        for (const QJsonValue &entry : array) {
            collectJson(entry, links);
        }
        return;
    }
    if (!value.isObject()) {
        return;
    }
    const QJsonObject object = value.toObject();
    for (const auto key : {"links"_L1, "tasks"_L1}) {
        if (object.value(key).isArray()) {
            collectJson(object.value(key), links);
            return;
        }
    }
    const auto firstString = [&object](std::initializer_list<QLatin1StringView> keys) {
        for (const auto key : keys) {
            if (object.value(key).isString()) {
                return object.value(key).toString();
            }
        }
        return QString();
    };
    QList<DownloadLinks::Header> headers;
    const QJsonValue headerValue = object.value("headers"_L1);
    if (headerValue.isObject()) {
        const QJsonObject headerObject = headerValue.toObject();
        for (auto it = headerObject.constBegin(); it != headerObject.constEnd(); ++it) {
            if (!it.key().trimmed().isEmpty() && it.value().isString()) {
                setHeader(headers, {it.key().trimmed(), it.value().toString()});
            }
        }
    } else if (headerValue.isArray()) {
        const QJsonArray headerArray = headerValue.toArray();
        for (const QJsonValue &line : headerArray) {
            if (const auto header = headerFromLine(line.toString())) {
                setHeader(headers, *header);
            }
        }
    }
    if (const QString agent = firstString({"user_agent"_L1, "userAgent"_L1, "ua"_L1}); !agent.isEmpty()) {
        setHeader(headers, {u"User-Agent"_s, agent});
    }
    if (const QString referer = firstString({"referer"_L1, "referrer"_L1}); !referer.isEmpty()) {
        setHeader(headers, {u"Referer"_s, referer});
    }
    if (const QString cookie = firstString({"cookie"_L1, "cookies"_L1}); !cookie.isEmpty()) {
        setHeader(headers, {u"Cookie"_s, cookie});
    }
    QStringList addresses;
    if (const QString address = firstString({"url"_L1, "uri"_L1, "link"_L1}); !address.isEmpty()) {
        addresses.append(address);
    }
    const QJsonArray urls = object.value("urls"_L1).toArray();
    for (const QJsonValue &entry : urls) {
        if (entry.isString()) {
            addresses.append(entry.toString());
        }
    }
    const QString name = firstString({"filename"_L1, "fileName"_L1, "file_name"_L1, "name"_L1});
    for (const QString &address : std::as_const(addresses)) {
        if (auto link = linkFromToken(address)) {
            link->headers = headers;
            if (addresses.size() == 1) {
                link->fileName = name;
            }
            links.append(*link);
        }
    }
}

void appendUnique(QList<DownloadLinks::Link> &links, QSet<QUrl> &seen, const DownloadLinks::Link &link)
{
    if (!seen.contains(link.url)) {
        seen.insert(link.url);
        links.append(link);
    }
}
}

namespace DownloadLinks
{
bool isDownloadScheme(const QString &scheme)
{
    static const QStringList schemes = {u"http"_s, u"https"_s, u"ftp"_s, u"ftps"_s, u"sftp"_s, u"webdav"_s, u"webdavs"_s, u"smb"_s, u"fish"_s};
    return schemes.contains(scheme.toLower());
}

QUrl decodeAlias(const QString &address)
{
    const QString text = address.trimmed();
    for (const Alias &alias : aliases) {
        if (!text.startsWith(alias.prefix, Qt::CaseInsensitive)) {
            continue;
        }
        QString payload = text.mid(alias.prefix.size());
        // FlashGet links may carry a referrer site after the encoded address.
        if (const qsizetype ampersand = payload.indexOf(u'&'); ampersand >= 0) {
            payload.truncate(ampersand);
        }
        while (payload.endsWith(u'/')) {
            payload.chop(1);
        }
        const QByteArray encoded = QByteArray::fromPercentEncoding(payload.toLatin1());
        const auto result = QByteArray::fromBase64Encoding(encoded, QByteArray::AbortOnBase64DecodingErrors);
        if (!result || result.decoded.isEmpty()) {
            return {};
        }
        QString decoded = QString::fromUtf8(result.decoded).trimmed();
        if (!alias.head.isEmpty() && decoded.startsWith(alias.head)) {
            decoded = decoded.mid(alias.head.size());
        }
        if (!alias.tail.isEmpty() && decoded.endsWith(alias.tail)) {
            decoded.chop(alias.tail.size());
        }
        const QUrl url(decoded.trimmed(), QUrl::TolerantMode);
        if (!url.isValid() || (!isDownloadScheme(url.scheme()) && url.scheme().compare("magnet"_L1, Qt::CaseInsensitive) != 0)) {
            return {};
        }
        return url;
    }
    return {};
}

bool isInfoHash(const QString &text)
{
    static const QRegularExpression hex(u"^[0-9a-fA-F]{40}$"_s);
    static const QRegularExpression base32(u"^[A-Za-z2-7]{32}$"_s);
    return hex.match(text).hasMatch() || base32.match(text).hasMatch();
}

Kind kindFor(const QUrl &url)
{
    if (url.scheme().compare("magnet"_L1, Qt::CaseInsensitive) == 0) {
        return Kind::Magnet;
    }
    const QString path = url.path().toLower();
    if (path.endsWith(".m3u8"_L1) || path.endsWith(".mpd"_L1)) {
        return Kind::Stream;
    }
    return Kind::File;
}

QStringList splitArguments(const QString &command)
{
    QStringList arguments;
    QString current;
    bool inArgument = false;
    enum class Quote {
        None,
        Single,
        Double,
        AnsiC
    } quote = Quote::None;
    for (qsizetype i = 0; i < command.size(); ++i) {
        const QChar c = command.at(i);
        const QChar next = i + 1 < command.size() ? command.at(i + 1) : QChar();
        switch (quote) {
        case Quote::Single:
            if (c == u'\'') {
                quote = Quote::None;
            } else {
                current += c;
            }
            continue;
        case Quote::AnsiC:
            if (c == u'\'') {
                quote = Quote::None;
            } else if (c == u'\\' && !next.isNull()) {
                ++i;
                switch (next.unicode()) {
                case 'n':
                    current += u'\n';
                    break;
                case 't':
                    current += u'\t';
                    break;
                case 'r':
                    current += u'\r';
                    break;
                default:
                    current += next;
                }
            } else {
                current += c;
            }
            continue;
        case Quote::Double:
            if (c == u'"') {
                quote = Quote::None;
            } else if (c == u'\\' && (next == u'"' || next == u'\\' || next == u'$' || next == u'`')) {
                current += next;
                ++i;
            } else if (c == u'\\' && next == u'\n') {
                ++i;
            } else {
                current += c;
            }
            continue;
        case Quote::None:
            break;
        }
        if (c.isSpace()) {
            if (inArgument) {
                arguments.append(current);
                current.clear();
                inArgument = false;
            }
        } else if (c == u'\'') {
            quote = Quote::Single;
            inArgument = true;
        } else if (c == u'$' && next == u'\'') {
            quote = Quote::AnsiC;
            inArgument = true;
            ++i;
        } else if (c == u'"') {
            quote = Quote::Double;
            inArgument = true;
        } else if (c == u'\\') {
            if (next == u'\n') {
                ++i;
            } else if (next == u'\r' && i + 2 < command.size() && command.at(i + 2) == u'\n') {
                i += 2;
            } else if (!next.isNull()) {
                current += next;
                inArgument = true;
                ++i;
            }
        } else {
            current += c;
            inArgument = true;
        }
    }
    if (inArgument) {
        arguments.append(current);
    }
    return arguments;
}

QList<Link> parseCommand(const QString &command)
{
    const QStringList arguments = splitArguments(command);
    if (arguments.isEmpty() || !isDownloadCommand(arguments.first())) {
        return {};
    }
    const QString program = programName(arguments.first());
    const CommandOptions options = optionsFor(program);
    QList<Header> headers;
    QString output;
    QStringList addresses;
    bool optionsEnded = false;
    for (qsizetype i = 1; i < arguments.size(); ++i) {
        const QString &argument = arguments.at(i);
        if (optionsEnded || !argument.startsWith(u'-') || argument == u"-"_s) {
            addresses.append(argument);
            continue;
        }
        if (argument == u"--"_s) {
            optionsEnded = true;
            continue;
        }
        QString option = argument;
        QString value;
        bool hasValue = false;
        if (argument.startsWith(u"--"_s)) {
            if (const qsizetype equals = argument.indexOf(u'='); equals > 0) {
                option = argument.left(equals);
                value = argument.mid(equals + 1);
                hasValue = true;
            }
        } else if (argument.size() > 2) {
            // A short option either has its value attached, like -oname, or is a group of flags, like -sSL.
            const QString shortOption = argument.left(2);
            if (options.takesValue(shortOption)) {
                option = shortOption;
                value = argument.mid(2);
                hasValue = true;
            } else {
                const QString lastFlag = u"-"_s + argument.back();
                if (!options.takesValue(lastFlag)) {
                    continue;
                }
                option = lastFlag;
            }
        }
        if (!options.takesValue(option)) {
            continue;
        }
        if (!hasValue) {
            if (i + 1 >= arguments.size()) {
                break;
            }
            value = arguments.at(++i);
        }
        if (options.header.contains(option)) {
            if (const auto header = headerFromLine(value)) {
                setHeader(headers, *header);
            }
        } else if (options.userAgent.contains(option)) {
            setHeader(headers, {u"User-Agent"_s, value});
        } else if (options.referer.contains(option)) {
            // curl's ";auto" asks it to update the referrer on redirects.
            QString referer = value;
            if (referer.endsWith(";auto"_L1)) {
                referer.chop(5);
            }
            if (!referer.isEmpty()) {
                setHeader(headers, {u"Referer"_s, referer});
            }
        } else if (options.cookie.contains(option)) {
            // Without "=", curl reads cookies from a file, which isn't read here.
            if (value.contains(u'=')) {
                setHeader(headers, {u"Cookie"_s, value});
            }
        } else if (options.output.contains(option)) {
            output = value;
        } else if (options.url.contains(option)) {
            addresses.append(value);
        }
    }
    QList<Link> links;
    QSet<QUrl> seen;
    for (const QString &address : std::as_const(addresses)) {
        if (auto link = linkFromToken(address)) {
            link->headers = headers;
            appendUnique(links, seen, *link);
        }
    }
    const QString outputName = output.section(u'/', -1);
    if (links.size() == 1 && !outputName.isEmpty() && outputName != u"-"_s) {
        links.first().fileName = outputName;
    }
    return links;
}

QList<Link> parseJson(const QByteArray &json, QString *error)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        if (error) {
            *error = parseError.errorString();
        }
        return {};
    }
    if (error) {
        error->clear();
    }
    QList<Link> collected;
    collectJson(document.isArray() ? QJsonValue(document.array()) : QJsonValue(document.object()), collected);
    QList<Link> links;
    QSet<QUrl> seen;
    for (const Link &link : std::as_const(collected)) {
        appendUnique(links, seen, link);
    }
    return links;
}

QList<Link> parse(const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }
    if (trimmed.startsWith(u'{') || trimmed.startsWith(u'[')) {
        QString error;
        const QList<Link> links = parseJson(trimmed.toUtf8(), &error);
        if (error.isEmpty()) {
            return links;
        }
    }
    QString joined = trimmed;
    joined.replace("\\\r\n"_L1, " "_L1);
    joined.replace("\\\n"_L1, " "_L1);
    QList<Link> links;
    QSet<QUrl> seen;
    static const QRegularExpression whitespace(u"\\s+"_s);
    const QStringList lines = joined.split(u'\n');
    for (const QString &rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(u'#')) {
            continue;
        }
        const QStringList arguments = splitArguments(line);
        if (!arguments.isEmpty() && isDownloadCommand(arguments.first())) {
            const QList<Link> commandLinks = parseCommand(line);
            for (const Link &link : commandLinks) {
                appendUnique(links, seen, link);
            }
            continue;
        }
        const QStringList tokens = line.split(whitespace, Qt::SkipEmptyParts);
        for (const QString &token : tokens) {
            if (const auto link = linkFromToken(token)) {
                appendUnique(links, seen, *link);
            }
        }
    }
    return links;
}

QList<Link> extractFromHtml(const QString &html, const QUrl &pageUrl)
{
    QUrl base = pageUrl;
    static const QRegularExpression baseTag(u"<base\\s[^>]*href\\s*=\\s*[\"']?([^\"'\\s>]+)"_s, QRegularExpression::CaseInsensitiveOption);
    if (const auto match = baseTag.match(html); match.hasMatch()) {
        base = pageUrl.resolved(QUrl(decodeEntities(match.captured(1))));
    }
    QList<Link> links;
    QSet<QUrl> seen;
    static const QRegularExpression attribute(u"<(\\w+)\\b[^>]*?\\b(?:href|src|data-src|data-url)\\s*=\\s*(?:\"([^\"]*)\"|'([^']*)'|([^\\s\"'>]+))"_s,
                                              QRegularExpression::CaseInsensitiveOption);
    auto it = attribute.globalMatch(html);
    while (it.hasNext()) {
        const auto match = it.next();
        // A page's base address and its style sheets and icons aren't downloads.
        if (const QString tag = match.captured(1).toLower(); tag == "base"_L1 || tag == "link"_L1) {
            continue;
        }
        QString value = match.captured(2);
        if (value.isNull()) {
            value = match.captured(3);
        }
        if (value.isNull()) {
            value = match.captured(4);
        }
        value = decodeEntities(value).trimmed();
        if (value.isEmpty() || value.startsWith(u'#') || value.startsWith("javascript:"_L1, Qt::CaseInsensitive)
            || value.startsWith("mailto:"_L1, Qt::CaseInsensitive) || value.startsWith("data:"_L1, Qt::CaseInsensitive)) {
            continue;
        }
        std::optional<Link> link;
        if (isAlias(value) || value.startsWith("magnet:"_L1, Qt::CaseInsensitive)) {
            link = linkFromToken(value);
        } else {
            link = linkFromUrl(base.resolved(QUrl(value, QUrl::TolerantMode)));
        }
        if (link) {
            appendUnique(links, seen, *link);
        }
    }
    // Magnet links also appear as plain text in pages.
    static const QRegularExpression magnet(u"magnet:\\?[^\\s\"'<>]+"_s, QRegularExpression::CaseInsensitiveOption);
    auto magnets = magnet.globalMatch(html);
    while (magnets.hasNext()) {
        if (const auto link = linkFromToken(decodeEntities(magnets.next().captured()))) {
            appendUnique(links, seen, *link);
        }
    }
    return links;
}

bool looksLikeFile(const QUrl &url)
{
    if (kindFor(url) != Kind::File) {
        return true;
    }
    const QString name = url.fileName().toLower();
    const qsizetype dot = name.lastIndexOf(u'.');
    if (dot <= 0 || dot == name.size() - 1) {
        return false;
    }
    static const QStringList pages = {u"html"_s,
                                      u"htm"_s,
                                      u"xhtml"_s,
                                      u"shtml"_s,
                                      u"php"_s,
                                      u"asp"_s,
                                      u"aspx"_s,
                                      u"jsp"_s,
                                      u"jspx"_s,
                                      u"cgi"_s,
                                      u"pl"_s,
                                      u"cfm"_s,
                                      u"css"_s,
                                      u"js"_s,
                                      u"mjs"_s};
    return !pages.contains(name.mid(dot + 1));
}

QString fileNameFor(const Link &link)
{
    QString name = link.fileName;
    if (name.isEmpty() && link.kind == Kind::Magnet) {
        name = QUrlQuery(link.url).queryItemValue(u"dn"_s, QUrl::FullyDecoded);
    }
    if (name.isEmpty()) {
        name = link.url.fileName(QUrl::FullyDecoded);
    }
    if (name.isEmpty()) {
        name = link.url.host();
    }
    name.replace(u'/', u'_');
    name.remove(QChar(u'\0'));
    for (QChar &c : name) {
        if (c.category() == QChar::Other_Control) {
            c = u'_';
        }
    }
    name = name.trimmed();
    if (name.isEmpty() || name == u"."_s || name == u".."_s) {
        name = i18nc("@item file name for a download without a name", "download");
    }
    return name;
}
}

namespace DownloadLinks
{
QString textFromMimeData(const QMimeData *data)
{
    if (!data) {
        return {};
    }
    QStringList addresses;
    const auto keep = [&addresses](const QUrl &url) {
        if (url.isValid() && !url.isLocalFile() && !url.scheme().isEmpty()) {
            const QString address = url.toString(QUrl::FullyEncoded);
            if (!addresses.contains(address)) {
                addresses.append(address);
            }
        }
    };
    if (data->hasUrls()) {
        const QList<QUrl> urls = data->urls();
        for (const QUrl &url : urls) {
            keep(url);
        }
    }
    // Firefox: UTF-16 lines that alternate between an address and its title.
    if (addresses.isEmpty() && data->hasFormat(u"text/x-moz-url"_s)) {
        const QByteArray raw = data->data(u"text/x-moz-url"_s);
        const QString text = QString::fromUtf16(reinterpret_cast<const char16_t *>(raw.constData()), raw.size() / 2);
        const QStringList lines = text.split(u'\n');
        for (qsizetype i = 0; i < lines.size(); i += 2) {
            keep(QUrl(lines.at(i).trimmed()));
        }
    }
    if (!addresses.isEmpty()) {
        return addresses.join(u'\n');
    }
    return data->hasText() ? data->text().trimmed() : QString();
}
}
