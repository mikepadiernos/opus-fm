// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsaccessibility.h"

#include <KLocalizedString>

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QAccessible>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QScrollBar>
#include <QTextDocumentFragment>
#include <QTextEdit>

namespace
{
// A label's text as a name: without accelerator markers, markup or a closing colon.
QString asName(QString text)
{
    if (Qt::mightBeRichText(text)) {
        text = QTextDocumentFragment::fromHtml(text).toPlainText();
    }
    text = text.section(QLatin1Char('\n'), 0, 0).trimmed();
    text.remove(QRegularExpression(QStringLiteral("&(?=[^&])")));
    text.replace(QLatin1String("&&"), QLatin1String("&"));
    while (text.endsWith(QLatin1Char(':')) || text.endsWith(QChar(0x2026)) || text.endsWith(QLatin1String("..."))) {
        text.chop(text.endsWith(QLatin1String("...")) ? 3 : 1);
        text = text.trimmed();
    }
    return text;
}

QWidget *firstControl(QLayout *layout)
{
    for (int i = 0; i < layout->count(); ++i) {
        QLayoutItem *item = layout->itemAt(i);
        if (QWidget *widget = item->widget(); widget && SettingsAccessibility::isControl(widget)) {
            return widget;
        }
        if (QLayout *nested = item->layout()) {
            if (QWidget *widget = firstControl(nested)) {
                return widget;
            }
        }
    }
    return nullptr;
}

void linkFormLabels(QWidget *root)
{
    const auto forms = root->findChildren<QFormLayout *>();
    for (QFormLayout *form : forms) {
        for (int row = 0; row < form->rowCount(); ++row) {
            QLayoutItem *labelItem = form->itemAt(row, QFormLayout::LabelRole);
            QLayoutItem *fieldItem = form->itemAt(row, QFormLayout::FieldRole);
            auto *label = labelItem ? qobject_cast<QLabel *>(labelItem->widget()) : nullptr;
            if (!label || label->buddy() || !fieldItem || !fieldItem->layout()) {
                continue;
            }
            if (QWidget *field = firstControl(fieldItem->layout())) {
                label->setBuddy(field);
            }
        }
    }
}

// The name of the nearest field, group or list around widget, below root.
QString enclosingName(const QWidget *widget, const QWidget *root)
{
    for (const QWidget *parent = widget->parentWidget(); parent && parent != root && !parent->isWindow(); parent = parent->parentWidget()) {
        if (const auto *group = qobject_cast<const QGroupBox *>(parent)) {
            if (const QString title = asName(group->title()); !title.isEmpty()) {
                return title;
            }
            continue;
        }
        if (const QString name = asName(SettingsAccessibility::name(parent)); !name.isEmpty()) {
            return name;
        }
    }
    return {};
}
}

namespace SettingsAccessibility
{
QString name(const QWidget *widget)
{
    QAccessibleInterface *iface = QAccessible::queryAccessibleInterface(const_cast<QWidget *>(widget));
    return iface ? iface->text(QAccessible::Name).trimmed() : QString();
}

bool isControl(const QWidget *widget)
{
    if (!widget || widget->isWindow() || widget->objectName().startsWith(QLatin1String("qt_"))) {
        return false;
    }
    // The popup list of a combo box is a window of its own.
    if (widget->window()->inherits("QComboBoxPrivateContainer")) {
        return false;
    }
    if (qobject_cast<const QScrollBar *>(widget) || qobject_cast<const QHeaderView *>(widget)) {
        return false;
    }
    const QWidget *parent = widget->parentWidget();
    if (qobject_cast<const QLineEdit *>(widget)) {
        // The text field of a combo box, spin box or key sequence field is part of it.
        return !qobject_cast<const QComboBox *>(parent) && !qobject_cast<const QAbstractSpinBox *>(parent) && !qobject_cast<const QKeySequenceEdit *>(parent);
    }
    if (qobject_cast<const QAbstractButton *>(widget)) {
        // The clear button of a text field is reached with the keyboard by deleting the text.
        return !qobject_cast<const QLineEdit *>(parent);
    }
    return qobject_cast<const QComboBox *>(widget) || qobject_cast<const QAbstractSpinBox *>(widget) || qobject_cast<const QAbstractSlider *>(widget)
        || qobject_cast<const QAbstractItemView *>(widget) || qobject_cast<const QKeySequenceEdit *>(widget) || qobject_cast<const QPlainTextEdit *>(widget)
        || qobject_cast<const QTextEdit *>(widget);
}

void nameControls(QWidget *root)
{
    linkFormLabels(root);
    const auto widgets = root->findChildren<QWidget *>();
    for (QWidget *widget : widgets) {
        if (!isControl(widget) || !name(widget).isEmpty()) {
            continue;
        }
        const QString field = enclosingName(widget, root);
        QString named = field;
        if (qobject_cast<QAbstractButton *>(widget)) {
            const QString action = asName(widget->toolTip());
            if (!action.isEmpty()) {
                named = field.isEmpty() ? action : i18nc("@info accessible name: %1 is a setting, %2 what a button for it does", "%1, %2", field, action);
            }
        } else if (const auto *edit = qobject_cast<QLineEdit *>(widget); edit && named.isEmpty()) {
            named = asName(edit->placeholderText());
        }
        if (!named.isEmpty()) {
            widget->setAccessibleName(named);
        }
    }
}

void setDescription(QWidget *widget, const QString &description)
{
    for (QWidget *target = widget; target; target = target->focusProxy()) {
        target->setAccessibleDescription(description);
        if (target->focusProxy() == target) {
            break;
        }
    }
}

void announce(QWidget *widget, const QString &message, bool assertive)
{
    if (!widget || message.isEmpty()) {
        return;
    }
    QAccessibleAnnouncementEvent event(widget, message);
    event.setPoliteness(assertive ? QAccessible::AnnouncementPoliteness::Assertive : QAccessible::AnnouncementPoliteness::Polite);
    QAccessible::updateAccessibility(&event);
}
}
