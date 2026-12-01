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
};

QTEST_GUILESS_MAIN(ToolbarItemsTest)

#include "toolbaritemstest.moc"
