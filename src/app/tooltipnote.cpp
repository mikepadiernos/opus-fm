// SPDX-License-Identifier: GPL-3.0-or-later

#include "tooltipnote.h"

#include <QEvent>
#include <QList>
#include <QStringList>
#include <QTextDocument>
#include <QWidget>

#include <algorithm>
#include <utility>

namespace
{
/// Keeps a widget's notes after its tooltip, whichever tooltip it shows.
class Notes : public QObject
{
public:
    explicit Notes(QWidget *widget)
        : QObject(widget)
        , m_widget(widget)
        , m_base(widget->toolTip())
    {
        setObjectName(name());
        widget->installEventFilter(this);
    }

    static QString name()
    {
        return QStringLiteral("tooltipNotes");
    }

    static Notes *of(const QWidget *widget)
    {
        return widget ? static_cast<Notes *>(widget->findChild<QObject *>(name(), Qt::FindDirectChildrenOnly)) : nullptr;
    }

    QString note(const QString &noteName) const
    {
        for (const auto &[partName, text] : m_parts) {
            if (partName == noteName) {
                return text;
            }
        }
        return {};
    }

    QString base() const
    {
        return m_base;
    }

    /// Sets or removes a note; false when no notes remain and the widget shows its own tooltip again.
    bool set(const QString &noteName, const QString &text)
    {
        auto it = std::find_if(m_parts.begin(), m_parts.end(), [&noteName](const auto &part) {
            return part.first == noteName;
        });
        if (text.isEmpty()) {
            if (it != m_parts.end()) {
                m_parts.erase(it);
            }
        } else if (it != m_parts.end()) {
            it->second = text;
        } else {
            m_parts.append({noteName, text});
        }
        if (m_parts.isEmpty()) {
            m_widget->removeEventFilter(this);
            apply(m_base);
            return false;
        }
        apply(full(m_base));
        return true;
    }

    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == m_widget && event->type() == QEvent::ToolTipChange && !m_updating) {
            const QString tip = m_widget->toolTip();
            if (tip != full(m_base)) {
                const QString suffix = separator(tip) + notesFor(tip);
                if (tip == notesFor(QString())) {
                    m_base.clear();
                } else if (tip.endsWith(suffix)) {
                    m_base = tip.chopped(suffix.size());
                } else {
                    m_base = tip;
                }
                apply(full(m_base));
            }
        }
        return QObject::eventFilter(watched, event);
    }

private:
    static bool isRich(const QString &tip)
    {
        return Qt::mightBeRichText(tip);
    }

    static QString separator(const QString &tip)
    {
        return isRich(tip) ? QStringLiteral("<br/>") : QStringLiteral("\n");
    }

    /// The notes as they follow @p tip: escaped, with line breaks, after rich text.
    QString notesFor(const QString &tip) const
    {
        const bool rich = isRich(tip);
        QStringList texts;
        for (const auto &[partName, text] : m_parts) {
            texts.append(rich ? text.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br/>")) : text);
        }
        return texts.join(separator(tip));
    }

    QString full(const QString &base) const
    {
        return base.isEmpty() ? notesFor(base) : base + separator(base) + notesFor(base);
    }

    void apply(const QString &text)
    {
        if (m_widget->toolTip() != text) {
            m_updating = true;
            m_widget->setToolTip(text);
            m_updating = false;
        }
        m_widget->setWhatsThis(text);
        m_widget->setAccessibleDescription(text);
    }

    QWidget *m_widget;
    QString m_base;
    QList<std::pair<QString, QString>> m_parts;
    bool m_updating = false;
};
}

namespace TooltipNote
{
void set(QWidget *widget, const QString &name, const QString &note)
{
    if (!widget) {
        return;
    }
    Notes *notes = Notes::of(widget);
    if (!notes) {
        if (note.isEmpty()) {
            return;
        }
        notes = new Notes(widget);
    }
    if (!notes->set(name, note)) {
        delete notes;
    }
}

QString note(const QWidget *widget, const QString &name)
{
    const Notes *notes = Notes::of(widget);
    return notes ? notes->note(name) : QString();
}

QString baseToolTip(const QWidget *widget)
{
    if (!widget) {
        return {};
    }
    const Notes *notes = Notes::of(widget);
    return notes ? notes->base() : widget->toolTip();
}
}
