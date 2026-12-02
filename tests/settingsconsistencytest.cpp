// SPDX-License-Identifier: GPL-3.0-or-later

#include "mainwindow.h"
#include "settings.h"
#include "settingsdialog.h"
#include "settingshelp.h"
#include "settingsimpact.h"
#include "settingspersistence.h"
#include "tooltipnote.h"

#include <KFilePlacesModel>
#include <KKeySequenceWidget>
#include <KLocalizedString>

#include <QAbstractButton>
#include <QCheckBox>
#include <QFile>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QRadioButton>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;
using SettingsImpact::Impact;

/// Checks that Preferences words, punctuates and explains its settings the same way on every page.
class SettingsConsistencyTest : public QObject
{
    Q_OBJECT

private:
    static QString text(const QString &raw)
    {
        return KLocalizedString::removeAcceleratorMarker(raw);
    }

    /// Whether @p widget is part of a KKeySequenceWidget, whose own buttons Plasma Opus doesn't word.
    static bool insideKeySequence(const QWidget *widget)
    {
        for (const QWidget *parent = widget->parentWidget(); parent; parent = parent->parentWidget()) {
            if (qobject_cast<const KKeySequenceWidget *>(parent)) {
                return true;
            }
        }
        return false;
    }

    /// Whether @p title capitalizes each word but short joining words, as KDE's title style does.
    static bool titleCase(const QString &title)
    {
        static const QStringList small{u"a"_s,
                                       u"an"_s,
                                       u"and"_s,
                                       u"as"_s,
                                       u"at"_s,
                                       u"by"_s,
                                       u"for"_s,
                                       u"from"_s,
                                       u"in"_s,
                                       u"into"_s,
                                       u"of"_s,
                                       u"on"_s,
                                       u"or"_s,
                                       u"the"_s,
                                       u"to"_s,
                                       u"with"_s,
                                       u"per"_s,
                                       u"via"_s};
        const QStringList words = title.split(QRegularExpression(u"[\\s›/-]+"_s), Qt::SkipEmptyParts);
        // Names their projects write in lower case.
        static const QStringList names{u"rclone"_s, u"rsync"_s};
        for (qsizetype i = 0; i < words.size(); ++i) {
            const QString &word = words.at(i);
            if (!word.at(0).isLetter() || word.at(0).isUpper() || names.contains(word)) {
                continue;
            }
            if (i == 0 || !small.contains(word)) {
                return false;
            }
        }
        return true;
    }

    QString impactNote(const QString &name) const
    {
        auto *widget = m_dialog->findChild<QWidget *>(name);
        return widget ? TooltipNote::note(widget, u"settingsImpact"_s) : u"<missing>"_s;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QFile::remove(SettingsPersistence::filePath(*Settings::self()->config()));
        Settings::self()->config()->reparseConfiguration();
        Settings::self()->setDefaults();
        Settings::setConfirmClosingMultipleTabs(false);
        QVERIFY(Settings::self()->save());
        m_window = std::make_unique<MainWindow>();
        m_dialog = std::make_unique<SettingsDialog>(m_window->findChild<KFilePlacesModel *>(), m_window.get());
    }

    void cleanupTestCase()
    {
        m_dialog.reset();
        m_window.reset();
    }

    void formLabelsEndWithAColon()
    {
        QStringList problems;
        const auto forms = m_dialog->findChildren<QFormLayout *>();
        for (QFormLayout *form : forms) {
            for (int row = 0; row < form->rowCount(); ++row) {
                QLayoutItem *item = form->itemAt(row, QFormLayout::LabelRole);
                auto *label = item ? qobject_cast<QLabel *>(item->widget()) : nullptr;
                if (label && !label->text().isEmpty() && !text(label->text()).endsWith(u':')) {
                    problems << label->text();
                }
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join(u'\n')));
    }

    void optionsAreNotSentences()
    {
        QStringList problems;
        const auto buttons = m_dialog->findChildren<QAbstractButton *>();
        for (QAbstractButton *button : buttons) {
            const QString t = text(button->text());
            if ((qobject_cast<QCheckBox *>(button) || qobject_cast<QRadioButton *>(button)) && t.endsWith(u'.')) {
                problems << t;
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join(u'\n')));
    }

    void textsHaveNoStraySpaces()
    {
        QStringList problems;
        const auto buttons = m_dialog->findChildren<QAbstractButton *>();
        for (QAbstractButton *button : buttons) {
            const QString t = text(button->text());
            if ((t != t.trimmed() || t.contains(u"  "_s)) && !insideKeySequence(button)) {
                problems << u'"' + t + u'"';
            }
        }
        const auto labels = m_dialog->findChildren<QLabel *>();
        for (QLabel *label : labels) {
            const QString t = label->text();
            if (!t.isEmpty() && (t != t.trimmed() || t.contains(u"  "_s)) && !insideKeySequence(label)) {
                problems << u'"' + t + u'"';
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join(u'\n')));
    }

    void titlesUseTitleCaseWithoutPunctuation()
    {
        QStringList problems;
        const auto groups = m_dialog->findChildren<QGroupBox *>();
        for (QGroupBox *group : groups) {
            const QString t = text(group->title());
            if (!t.isEmpty() && (t.endsWith(u':') || t.endsWith(u'.') || !titleCase(t))) {
                problems << u"group: "_s + t;
            }
        }
        const auto tabs = m_dialog->findChildren<QTabWidget *>();
        for (QTabWidget *tabWidget : tabs) {
            for (int tab = 0; tab < tabWidget->count(); ++tab) {
                const QString t = text(tabWidget->tabText(tab));
                if (t.endsWith(u':') || t.endsWith(u'.') || !titleCase(t)) {
                    problems << u"tab: "_s + t;
                }
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join(u'\n')));
    }

    void termsAreConsistent()
    {
        // "File name" as KDE writes it, and an ellipsis character rather than three dots.
        QStringList problems;
        const auto labels = m_dialog->findChildren<QLabel *>();
        for (QLabel *label : labels) {
            const QString t = label->text();
            if (t.contains(u"filename"_s, Qt::CaseInsensitive) || t.contains(u"..."_s)) {
                problems << t;
            }
        }
        const auto buttons = m_dialog->findChildren<QAbstractButton *>();
        for (QAbstractButton *button : buttons) {
            const QString t = button->text();
            if (t.contains(u"filename"_s, Qt::CaseInsensitive) || t.contains(u"..."_s)) {
                problems << t;
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join(u'\n')));
    }

    void controlsExplainWhenTheyTakeEffect()
    {
        const auto impacts = SettingsImpact::impacts(Settings::self());
        QVERIFY(!impacts.isEmpty());
        for (auto it = impacts.cbegin(); it != impacts.cend(); ++it) {
            auto *widget = m_dialog->findChild<QWidget *>(u"kcfg_"_s + it.key());
            QVERIFY2(widget, qPrintable(it.key()));
            QCOMPARE(widget->property("settingsImpact").toInt(), int(it.value()));
            QCOMPARE(TooltipNote::note(widget, u"settingsImpact"_s), SettingsImpact::describe(it.value()));
            QVERIFY2(widget->toolTip().contains(SettingsImpact::describe(it.value())), qPrintable(it.key()));
        }
        QCOMPARE(impactNote(u"kcfg_InterfaceLanguage"_s), SettingsImpact::describe(Impact::Restart));
        QCOMPARE(impactNote(u"kcfg_ConfirmClosingMultipleTabs"_s), QString());
    }

    void controlsExplainSharedConfiguration()
    {
        QCOMPARE(impactNote(u"kioConfirmTrash"_s), SettingsImpact::describe(Impact::KioSettings));
        QCOMPARE(impactNote(u"kioConfirmDelete"_s), SettingsImpact::describe(Impact::KioSettings));
        QCOMPARE(impactNote(u"kcfg_MaximumPreviewSize"_s), SettingsImpact::describe(Impact::KioSettings));
        QCOMPARE(impactNote(u"placesGroup_PlacesType"_s), SettingsImpact::describe(Impact::Places));
        QCOMPARE(impactNote(u"globalShortcutKey"_s), SettingsImpact::describe(Impact::GlobalShortcuts));
        QCOMPARE(impactNote(u"dropDownShortcut"_s), SettingsImpact::describe(Impact::GlobalShortcuts));
        const auto serviceMenus = m_dialog->findChildren<QCheckBox *>(QRegularExpression(u"^serviceMenu_"_s));
        for (QCheckBox *check : serviceMenus) {
            QCOMPARE(TooltipNote::note(check, u"settingsImpact"_s), SettingsImpact::describe(Impact::ServiceMenus));
        }
        // These only change Plasma Opus's own toolbar.
        QCOMPARE(impactNote(u"searchToolbarField"_s), QString());
        QCOMPARE(impactNote(u"mountPointsToolbarButton"_s), QString());
    }

    void controlsGiveContextualHelpFirst()
    {
        const auto help = SettingsHelp::help(Settings::self());
        QVERIFY(!help.isEmpty());
        for (auto it = help.cbegin(); it != help.cend(); ++it) {
            auto *widget = m_dialog->findChild<QWidget *>(u"kcfg_"_s + it.key());
            QVERIFY2(widget, qPrintable(it.key()));
            QCOMPARE(widget->property("settingsHelp").toString(), it.key());
            QCOMPARE(TooltipNote::note(widget, u"settingsHelp"_s), it.value());
            // Help, then any precedence or later-effect notes.
            QVERIFY2(widget->toolTip().startsWith(it.value()), qPrintable(it.key()));
            QCOMPARE(widget->whatsThis(), widget->toolTip());
        }
        QCOMPARE(TooltipNote::note(m_dialog->findChild<QWidget *>(u"kcfg_ConfirmClosingMultipleTabs"_s), u"settingsHelp"_s), QString());
    }

    void kwinNoteAdmitsTheScriptSwitch()
    {
        const auto labels = m_dialog->findChildren<QLabel *>();
        for (QLabel *label : labels) {
            if (label->text().contains(u"never changes KWin's settings"_s)) {
                QVERIFY2(label->text().contains(u"Apart from turning its own script on or off"_s), qPrintable(label->text()));
            }
        }
    }

private:
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<SettingsDialog> m_dialog;
};

QTEST_MAIN(SettingsConsistencyTest)

#include "settingsconsistencytest.moc"
