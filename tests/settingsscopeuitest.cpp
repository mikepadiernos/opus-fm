// SPDX-License-Identifier: GPL-3.0-or-later

#include "effectiveappearance.h"
#include "mainwindow.h"
#include "settings.h"
#include "settingsdialog.h"
#include "settingspersistence.h"
#include "settingsscope.h"
#include "tooltipnote.h"

#include <KFilePlacesModel>
#include <KMessageWidget>

#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;

class SettingsScopeUiTest : public QObject
{
    Q_OBJECT

private:
    void openDialog()
    {
        m_window = std::make_unique<MainWindow>();
        // The window applies the active workspace's appearance; these tests set it themselves.
        EffectiveAppearance::setLayer(m_layer);
        m_dialog = std::make_unique<SettingsDialog>(m_window->findChild<KFilePlacesModel *>(), m_window.get());
    }

    QWidget *control(const QString &entry) const
    {
        return m_dialog->findChild<QWidget *>(u"kcfg_"_s + entry);
    }

    QList<KMessageWidget *> notices() const
    {
        return m_dialog->findChildren<KMessageWidget *>(u"workspaceOverrideNotice"_s);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        QFile::remove(SettingsPersistence::filePath(*Settings::self()->config()));
        Settings::self()->config()->reparseConfiguration();
        Settings::self()->setDefaults();
        Settings::setConfirmClosingMultipleTabs(false);
        QVERIFY(Settings::self()->save());
        m_layer.clear();
    }

    void cleanup()
    {
        m_dialog.reset();
        m_window.reset();
        EffectiveAppearance::setLayer({});
    }

    void everyScopedSettingSaysWhatTakesItsPlace()
    {
        openDialog();
        const auto sources = SettingsScope::sources(Settings::self());
        QStringList missing;
        for (auto it = sources.cbegin(); it != sources.cend(); ++it) {
            QWidget *widget = control(it.key());
            if (!widget) {
                missing.append(it.key());
                continue;
            }
            const QString note = SettingsScope::explain(it.value());
            QCOMPARE(widget->property("settingsScope").toString(), it.key());
            QCOMPARE(TooltipNote::note(widget, u"settingsScope"_s), note);
            QVERIFY2(widget->toolTip().contains(note.section(u'\n', 1, 1)) || widget->toolTip().contains(note.section(u'\n', 1, 1).toHtmlEscaped()),
                     qPrintable(it.key()));
            QCOMPARE(widget->accessibleDescription(), widget->toolTip());
        }
        QVERIFY2(missing.isEmpty(), qPrintable(missing.join(u", "_s)));
        QVERIFY(notices().isEmpty());
    }

    void unrelatedSettingsHaveNoNote()
    {
        openDialog();
        QWidget *widget = control(u"ConfirmClosingMultipleTabs"_s);
        QVERIFY(widget);
        QVERIFY(TooltipNote::note(widget, u"settingsScope"_s).isEmpty());
        QVERIFY(!widget->property("settingsScope").isValid());
    }

    void theActiveWorkspaceOverrideIsShown()
    {
        m_layer = {{u"ColorScheme"_s, u"BreezeDark"_s}, {u"DefaultViewMode"_s, 2}};
        openDialog();
        for (const QString &entry : {u"ColorScheme"_s, u"DefaultViewMode"_s}) {
            QWidget *widget = control(entry);
            QVERIFY2(widget, qPrintable(entry));
            QVERIFY(widget->property("settingsScopeActive").toBool());
            const QString active = TooltipNote::note(widget, u"settingsScopeActive"_s);
            QVERIFY2(active.contains(u"overrides this now"_s), qPrintable(active));
            // The precedence comes first, then what applies now.
            const QString tip = widget->toolTip();
            QVERIFY2(tip.indexOf(u"This is a default"_s) < tip.indexOf(u"overrides this now"_s), qPrintable(tip));
        }
        const QList<KMessageWidget *> shown = notices();
        QVERIFY(!shown.isEmpty());
        for (KMessageWidget *notice : shown) {
            QVERIFY2(notice->text().contains(u"active workspace"_s), qPrintable(notice->text()));
        }
        // Settings the workspace doesn't override say nothing about it.
        QWidget *sort = control(u"SortColumn"_s);
        QVERIFY(sort);
        QVERIFY(TooltipNote::note(sort, u"settingsScopeActive"_s).isEmpty());
    }

    void theOverrideGoesWhenTheWorkspaceStopsApplying()
    {
        m_layer = {{u"ColorScheme"_s, u"BreezeDark"_s}};
        openDialog();
        QVERIFY(!notices().isEmpty());
        EffectiveAppearance::setLayer({});
        m_dialog->reloadWorkspaces();
        QVERIFY(notices().isEmpty());
        QWidget *widget = control(u"ColorScheme"_s);
        QVERIFY(TooltipNote::note(widget, u"settingsScopeActive"_s).isEmpty());
        QVERIFY(!TooltipNote::note(widget, u"settingsScope"_s).isEmpty());
        QCOMPARE(widget->toolTip().count(u"This is a default"_s), 1);
    }

    void notesFollowALaterTooltip()
    {
        QWidget widget;
        widget.setToolTip(u"Tip"_s);
        TooltipNote::set(&widget, u"a"_s, u"First"_s);
        TooltipNote::set(&widget, u"b"_s, u"Second"_s);
        QCOMPARE(widget.toolTip(), u"Tip\nFirst\nSecond"_s);
        widget.setToolTip(u"New tip"_s);
        QCOMPARE(widget.toolTip(), u"New tip\nFirst\nSecond"_s);
        TooltipNote::set(&widget, u"a"_s, u"Changed"_s);
        QCOMPARE(widget.toolTip(), u"New tip\nChanged\nSecond"_s);
        TooltipNote::set(&widget, u"a"_s, QString());
        TooltipNote::set(&widget, u"b"_s, QString());
        QCOMPARE(widget.toolTip(), u"New tip"_s);
        QCOMPARE(widget.accessibleDescription(), u"New tip"_s);

        QWidget rich;
        rich.setToolTip(u"<b>Bold</b>"_s);
        TooltipNote::set(&rich, u"a"_s, u"x < y\nz"_s);
        QCOMPARE(rich.toolTip(), u"<b>Bold</b><br/>x &lt; y<br/>z"_s);
    }

    void notesStayOnUnavailableControls()
    {
        openDialog();
        // Pane tint colour is unavailable without a tint, and shows why.
        QWidget *tint = control(u"PaneTintColor"_s);
        QVERIFY(tint);
        auto *mode = qobject_cast<QComboBox *>(control(u"PaneTint"_s));
        QVERIFY(mode);
        mode->setCurrentIndex(0);
        QVERIFY(!tint->isEnabled());
        QVERIFY2(tint->toolTip().startsWith(u"Available when"_s), qPrintable(tint->toolTip()));
        QCOMPARE(tint->toolTip().count(u"This is a default"_s), 1);
        mode->setCurrentIndex(1);
        QVERIFY(tint->isEnabled());
        QVERIFY2(!tint->toolTip().startsWith(u"Available when"_s), qPrintable(tint->toolTip()));
        QCOMPARE(tint->toolTip().count(u"This is a default"_s), 1);
    }

private:
    QVariantMap m_layer;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<SettingsDialog> m_dialog;
};

QTEST_MAIN(SettingsScopeUiTest)

#include "settingsscopeuitest.moc"
