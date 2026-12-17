// SPDX-License-Identifier: GPL-3.0-or-later

#include "toolbaritems.h"

#include <KSharedConfig>

#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class ToolbarItemsTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    KSharedConfig::Ptr m_config;

    KConfigGroup customization() const
    {
        return m_config->group(u"ToolbarCustomization"_s);
    }

    KConfigGroup shared(const QString &name) const
    {
        return customization().group(u"Entries"_s).group(name);
    }

    KConfigGroup pane(const QString &name) const
    {
        return m_config->group(u"PaneToolbars"_s).group(u"Left"_s).group(u"Entries"_s).group(name);
    }

private Q_SLOTS:
    void init()
    {
        QVERIFY(m_dir.isValid());
        m_config = KSharedConfig::openConfig(m_dir.filePath(u"toolbaritemsrc"_s), KConfig::SimpleConfig);
        for (const QString &group : m_config->groupList()) {
            m_config->deleteGroup(group);
        }
    }

    void savedCommandsAreCustomItems()
    {
        QVERIFY(ToolbarItems::isCustomItem(u"custom_command_preset_0a1b"_s));
        QVERIFY(!ToolbarItems::isCustomItem(u"go_home"_s));
        QVERIFY(!ToolbarItems::isCustomItem(u"paneBack"_s));
    }

    void defaultsUseTheAction()
    {
        const ToolbarItems::Appearance appearance = ToolbarItems::appearance(pane(u"paneBack"_s), shared(u"paneBack"_s));
        QVERIFY(appearance.iconName.isEmpty());
        QVERIFY(appearance.label.isEmpty());
        QCOMPARE(appearance.buttonStyle, -1);
    }

    void paneToolbarsFallBackToSharedChoices()
    {
        // Choices made before each toolbar kept its own still apply.
        ToolbarItems::setIconName(shared(u"paneBack"_s), u"go-previous"_s);
        ToolbarItems::setLabel(shared(u"paneBack"_s), u"Back"_s);
        ToolbarItems::setButtonStyle(shared(u"paneBack"_s), Qt::ToolButtonTextBesideIcon);
        ToolbarItems::Appearance appearance = ToolbarItems::appearance(pane(u"paneBack"_s), shared(u"paneBack"_s));
        QCOMPARE(appearance.iconName, u"go-previous"_s);
        QCOMPARE(appearance.label, u"Back"_s);
        QCOMPARE(appearance.buttonStyle, int(Qt::ToolButtonTextBesideIcon));

        // A pane's own choice wins, key by key.
        ToolbarItems::setLabel(pane(u"paneBack"_s), u"Previous"_s);
        appearance = ToolbarItems::appearance(pane(u"paneBack"_s), shared(u"paneBack"_s));
        QCOMPARE(appearance.label, u"Previous"_s);
        QCOMPARE(appearance.iconName, u"go-previous"_s);

        // Resetting on the pane returns to the action's own value, not the shared choice.
        ToolbarItems::setIconName(pane(u"paneBack"_s), QString());
        ToolbarItems::setButtonStyle(pane(u"paneBack"_s), -1);
        appearance = ToolbarItems::appearance(pane(u"paneBack"_s), shared(u"paneBack"_s));
        QVERIFY(appearance.iconName.isEmpty());
        QCOMPARE(appearance.buttonStyle, -1);
        // The shared entry, which the main toolbar uses, is unchanged.
        QCOMPARE(ToolbarItems::appearance(shared(u"paneBack"_s), shared(u"paneBack"_s)).iconName, u"go-previous"_s);
    }

    void mainToolbarResetsItsOwnEntry()
    {
        ToolbarItems::setLabel(shared(u"go_home"_s), u"Home Folder"_s);
        ToolbarItems::setLabel(shared(u"go_home"_s), QString());
        QVERIFY(ToolbarItems::appearance(shared(u"go_home"_s), shared(u"go_home"_s)).label.isEmpty());
    }

    void invalidButtonStylesAreIgnored()
    {
        shared(u"go_home"_s).writeEntry("ButtonStyle", 42);
        QCOMPARE(ToolbarItems::appearance(shared(u"go_home"_s), shared(u"go_home"_s)).buttonStyle, -1);
    }

    void customItemsRememberTheirLabels()
    {
        const QString name = u"custom_command_preset_0a1b"_s;
        QVERIFY(ToolbarItems::rememberedLabel(customization(), name).isEmpty());
        ToolbarItems::rememberLabel(customization(), name, u"Build"_s);
        QCOMPARE(ToolbarItems::rememberedLabel(customization(), name), u"Build"_s);
        ToolbarItems::rememberLabel(customization(), name, QString());
        QCOMPARE(ToolbarItems::rememberedLabel(customization(), name), u"Build"_s);
        // Built-in actions are named by the application, so their labels are not stored.
        ToolbarItems::rememberLabel(customization(), u"go_home"_s, u"Home"_s);
        QVERIFY(ToolbarItems::rememberedLabel(customization(), u"go_home"_s).isEmpty());
    }

    void snapshotsRestoreEntriesAndSubgroups()
    {
        KConfigGroup group = customization();
        group.writeEntry("Actions", QStringList{u"action:go_back"_s, u"separator"_s, u"action:a,b"_s});
        ToolbarItems::setLabel(shared(u"go_back"_s), u"Back"_s);
        ToolbarItems::setLabel(shared(u"go_up"_s), QString());
        ToolbarItems::rememberLabel(customization(), u"custom_command_preset_0a1b"_s, u"Build"_s);
        group.group(u"Menus"_s).group(u"file"_s).writeEntry("Order", QStringList{u"new_tab"_s});
        const QStringList excluded{u"Menus"_s, u"Labels"_s};
        const ToolbarItems::Snapshot before = ToolbarItems::Snapshot::capture(group, excluded);
        QCOMPARE(before.entries({u"Entries"_s, u"go_back"_s}).value(u"ButtonText"_s), u"Back"_s);
        QVERIFY(before.entries({u"Menus"_s, u"file"_s}).isEmpty());

        group.writeEntry("Actions", QStringList{u"action:go_up"_s});
        ToolbarItems::setLabel(shared(u"go_back"_s), u"Previous"_s);
        ToolbarItems::setIconName(shared(u"go_home"_s), u"user-home"_s);
        group.group(u"Menus"_s).group(u"file"_s).writeEntry("Order", QStringList{u"quit"_s});
        QVERIFY(!(ToolbarItems::Snapshot::capture(group, excluded) == before));

        before.restore(group, excluded);
        QCOMPARE(group.readEntry("Actions", QStringList()), (QStringList{u"action:go_back"_s, u"separator"_s, u"action:a,b"_s}));
        QCOMPARE(shared(u"go_back"_s).readEntry("ButtonText", QString()), u"Back"_s);
        // An empty value, which overrides a shared choice, survives.
        QVERIFY(shared(u"go_up"_s).hasKey("ButtonText"));
        QVERIFY(!shared(u"go_home"_s).exists());
        QVERIFY(ToolbarItems::Snapshot::capture(group, excluded) == before);
        // Excluded groups keep their current state.
        QCOMPARE(group.group(u"Menus"_s).group(u"file"_s).readEntry("Order", QStringList()), QStringList{u"quit"_s});
        QCOMPARE(ToolbarItems::rememberedLabel(customization(), u"custom_command_preset_0a1b"_s), u"Build"_s);

        // An empty snapshot clears the group.
        ToolbarItems::Snapshot().restore(group, excluded);
        QVERIFY(!group.hasKey("Actions"));
        QVERIFY(!shared(u"go_back"_s).exists());
        QCOMPARE(ToolbarItems::rememberedLabel(customization(), u"custom_command_preset_0a1b"_s), u"Build"_s);
    }

    void paneItemsKeepSharedChoicesWhenTheyChange()
    {
        ToolbarItems::setIconName(shared(u"paneBack"_s), u"go-previous"_s);
        ToolbarItems::setLabel(shared(u"paneBack"_s), u"Back"_s);
        ToolbarItems::setLabel(pane(u"paneBack"_s), u"Previous"_s);
        const ToolbarItems::Appearance before = ToolbarItems::appearance(pane(u"paneBack"_s), shared(u"paneBack"_s));

        // The shared entry is about to go and gain a button style.
        ToolbarItems::keepSharedAppearance(pane(u"paneBack"_s), shared(u"paneBack"_s), {{u"ButtonStyle"_s, u"2"_s}});
        shared(u"paneBack"_s).deleteGroup();
        ToolbarItems::setButtonStyle(shared(u"paneBack"_s), Qt::ToolButtonTextBesideIcon);
        const ToolbarItems::Appearance after = ToolbarItems::appearance(pane(u"paneBack"_s), shared(u"paneBack"_s));
        QCOMPARE(after.iconName, before.iconName);
        QCOMPARE(after.label, before.label);
        QCOMPARE(after.buttonStyle, before.buttonStyle);

        // Values that do not change are still shared.
        ToolbarItems::keepSharedAppearance(pane(u"go_up"_s), shared(u"go_up"_s), {});
        QVERIFY(!pane(u"go_up"_s).exists());
    }

    void resetPaneItemsIgnoreSharedChoices()
    {
        ToolbarItems::setIconName(shared(u"paneBack"_s), u"go-previous"_s);
        ToolbarItems::setButtonStyle(shared(u"paneBack"_s), Qt::ToolButtonTextOnly);
        ToolbarItems::setLabel(pane(u"paneBack"_s), u"Previous"_s);
        ToolbarItems::resetAppearance(pane(u"paneBack"_s), shared(u"paneBack"_s));
        const ToolbarItems::Appearance appearance = ToolbarItems::appearance(pane(u"paneBack"_s), shared(u"paneBack"_s));
        QVERIFY(appearance.iconName.isEmpty());
        QVERIFY(appearance.label.isEmpty());
        QCOMPARE(appearance.buttonStyle, -1);
    }
};

QTEST_GUILESS_MAIN(ToolbarItemsTest)

#include "toolbaritemstest.moc"
