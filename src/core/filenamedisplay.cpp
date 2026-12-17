// SPDX-License-Identifier: GPL-3.0-or-later

#include "filenamedisplay.h"

#include <KLocalizedString>

namespace
{
enum class Kind {
    Ordinary,
    Control,
    Direction,
    Invisible,
};

Kind kindOf(char32_t c)
{
    if (c < 0x20 || c == 0x7f || (c >= 0x80 && c <= 0x9f)) {
        return Kind::Control;
    }
    if (c == 0x061c || c == 0x200e || c == 0x200f || (c >= 0x202a && c <= 0x202e) || (c >= 0x2066 && c <= 0x2069)) {
        return Kind::Direction;
    }
    // Zero-width joiners stay: scripts such as Persian and Devanagari, and emoji sequences, need them.
    if (c == 0x00ad || c == 0x180e || c == 0x200b || (c >= 0x2060 && c <= 0x2064) || c == 0xfeff) {
        return Kind::Invisible;
    }
    return Kind::Ordinary;
}

QString codePoint(char32_t c)
{
    return QStringLiteral("[U+%1]").arg(QString::number(c, 16).toUpper().rightJustified(4, QLatin1Char('0')));
}

struct Scan {
    bool control = false;
    bool direction = false;
    bool invisible = false;
    bool edgeSpace = false;
    bool unusualSpace = false;
    bool repeatedSpaces = false;
    bool latin = false;
    bool greek = false;
    bool cyrillic = false;
};

Scan scan(const QList<uint> &codes)
{
    Scan result;
    // Look-alike letters matter within a word, so a Greek name with a Latin extension isn't mixed.
    bool runLatin = false;
    bool runGreek = false;
    bool runCyrillic = false;
    const auto endRun = [&] {
        if (int(runLatin) + int(runGreek) + int(runCyrillic) > 1) {
            result.latin |= runLatin;
            result.greek |= runGreek;
            result.cyrillic |= runCyrillic;
        }
        runLatin = runGreek = runCyrillic = false;
    };
    for (qsizetype i = 0; i < codes.size(); ++i) {
        const char32_t c = codes.at(i);
        if (!QChar::isLetter(c)) {
            endRun();
        }
        switch (kindOf(c)) {
        case Kind::Control:
            result.control = true;
            continue;
        case Kind::Direction:
            result.direction = true;
            continue;
        case Kind::Invisible:
            result.invisible = true;
            continue;
        case Kind::Ordinary:
            break;
        }
        if (QChar::isSpace(c)) {
            if (i == 0 || i == codes.size() - 1) {
                result.edgeSpace = true;
            }
            if (c != U' ') {
                result.unusualSpace = true;
            } else if (i > 0 && codes.at(i - 1) == U' ') {
                result.repeatedSpaces = true;
            }
            continue;
        }
        if (QChar::isLetter(c)) {
            switch (QChar::script(c)) {
            case QChar::Script_Latin:
                runLatin = true;
                break;
            case QChar::Script_Greek:
                runGreek = true;
                break;
            case QChar::Script_Cyrillic:
                runCyrillic = true;
                break;
            default:
                break;
            }
        }
    }
    endRun();
    return result;
}
}

namespace FileNameDisplay
{
bool needsVisibleForm(const QString &name)
{
    if (name.isEmpty()) {
        return false;
    }
    if (name.front().isSpace() || name.back().isSpace()) {
        return true;
    }
    for (const QChar c : name) {
        if (kindOf(c.unicode()) != Kind::Ordinary) {
            return true;
        }
    }
    return false;
}

QString visible(const QString &name)
{
    if (!needsVisibleForm(name)) {
        return name;
    }
    const QList<uint> codes = name.toUcs4();
    qsizetype first = 0;
    while (first < codes.size() && QChar::isSpace(codes.at(first))) {
        ++first;
    }
    qsizetype last = codes.size() - 1;
    while (last >= first && QChar::isSpace(codes.at(last))) {
        --last;
    }
    QString result;
    result.reserve(name.size() + 8);
    for (qsizetype i = 0; i < codes.size(); ++i) {
        const char32_t c = codes.at(i);
        switch (kindOf(c)) {
        case Kind::Control:
            if (c < 0x20) {
                result.append(QChar(char16_t(0x2400 + c)));
            } else if (c == 0x7f) {
                result.append(QChar(char16_t(0x2421)));
            } else {
                result.append(codePoint(c));
            }
            continue;
        case Kind::Direction:
        case Kind::Invisible:
            result.append(codePoint(c));
            continue;
        case Kind::Ordinary:
            break;
        }
        if (i < first || i > last) {
            result.append(c == U' ' ? QString(QChar(char16_t(0x2423))) : codePoint(c));
            continue;
        }
        result.append(QString::fromUcs4(&c, 1));
    }
    return result;
}

QString inText(const QString &name)
{
    return QChar(char16_t(0x2068)) + visible(name) + QChar(char16_t(0x2069));
}

QStringList notes(const QString &name)
{
    const Scan found = scan(name.toUcs4());
    QStringList result;
    if (found.direction) {
        result.append(i18nc("@info:tooltip", "The name contains characters that change the text direction, so it, and its extension, could look different."));
    }
    if (found.control) {
        result.append(i18nc("@info:tooltip", "The name contains control characters, such as a line break."));
    }
    if (found.invisible) {
        result.append(i18nc("@info:tooltip", "The name contains invisible characters."));
    }
    if (found.edgeSpace) {
        result.append(i18nc("@info:tooltip", "The name begins or ends with a space."));
    }
    if (found.unusualSpace) {
        result.append(i18nc("@info:tooltip", "The name contains a space character other than an ordinary space."));
    }
    if (found.repeatedSpaces) {
        result.append(i18nc("@info:tooltip", "The name contains several spaces in a row."));
    }
    QStringList scripts;
    if (found.latin) {
        scripts.append(i18nc("@info:tooltip script name", "Latin"));
    }
    if (found.greek) {
        scripts.append(i18nc("@info:tooltip script name", "Greek"));
    }
    if (found.cyrillic) {
        scripts.append(i18nc("@info:tooltip script name", "Cyrillic"));
    }
    if (scripts.size() == 2) {
        result.append(
            i18nc("@info:tooltip %1 and %2 are script names", "The name mixes %1 and %2 letters, which can look alike.", scripts.at(0), scripts.at(1)));
    } else if (scripts.size() == 3) {
        result.append(i18nc("@info:tooltip %1, %2 and %3 are script names",
                            "The name mixes %1, %2 and %3 letters, which can look alike.",
                            scripts.at(0),
                            scripts.at(1),
                            scripts.at(2)));
    }
    return result;
}

QString toolTip(const QString &name)
{
    const QStringList explanations = notes(name);
    if (explanations.isEmpty()) {
        return {};
    }
    return visible(name) + QLatin1Char('\n') + explanations.join(QLatin1Char(' '));
}

QString pathToolTip(const QString &path)
{
    const QStringList explanations = notes(path.mid(path.lastIndexOf(QLatin1Char('/')) + 1));
    return explanations.isEmpty() ? visible(path) : visible(path) + QLatin1Char('\n') + explanations.join(QLatin1Char(' '));
}
}
