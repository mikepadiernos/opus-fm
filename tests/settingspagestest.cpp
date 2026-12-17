// SPDX-License-Identifier: GPL-3.0-or-later

#include "settingspages.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;
using SettingsPages::PageRef;

class SettingsPagesTest : public QObject
{
    Q_OBJECT

private:
    static KConfigGroup freshGroup()
    {
        KConfigGroup group = SettingsPages::stateGroup();
        group.deleteGroup();
        return SettingsPages::stateGroup();
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void keysAreValidated_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<bool>("valid");
        QTest::newRow("word") << u"window"_s << true;
        QTest::newRow("hyphens") << u"status-and-location-bars"_s << true;
        QTest::newRow("dots") << u"org.kde.opusfilemanager"_s << true;
        QTest::newRow("digits") << u"3d"_s << true;
        QTest::newRow("empty") << QString() << false;
        QTest::newRow("upper case") << u"Window"_s << false;
        QTest::newRow("leading hyphen") << u"-window"_s << false;
        QTest::newRow("leading dot") << u".window"_s << false;
        QTest::newRow("slash") << u"a/b"_s << false;
        QTest::newRow("space") << u"a b"_s << false;
        QTest::newRow("too long") << QString(65, u'a') << false;
        QTest::newRow("longest") << QString(64, u'a') << true;
    }

    void keysAreValidated()
    {
        QFETCH(QString, key);
        QFETCH(bool, valid);
        QCOMPARE(SettingsPages::isValidKey(key), valid);
    }

    void referencesRoundTrip()
    {
        const PageRef ref{u"window"_s, u"previews"_s};
        QVERIFY(ref.isValid());
        QCOMPARE(ref.toString(), u"window/previews"_s);
        QCOMPARE(PageRef::parse(ref.toString()), std::optional<PageRef>(ref));
        QVERIFY(!PageRef::parse(u"window"_s));
        QVERIFY(!PageRef::parse(u"window/"_s));
        QVERIFY(!PageRef::parse(u"/previews"_s));
        QVERIFY(!PageRef::parse(u"a/b/c"_s));
        QVERIFY(!PageRef::parse(u"Window/Previews"_s));
        QVERIFY(!PageRef{}.isValid());
    }

    void favoritesAreCleanedWhenRead()
    {
        KConfigGroup group = freshGroup();
        group.writeEntry("Favorites", QStringList{u"window/previews"_s, u"bad"_s, u"window/previews"_s, u"tag/search"_s, u"../etc"_s});
        const QList<PageRef> expected{{u"window"_s, u"previews"_s}, {u"tag"_s, u"search"_s}};
        QCOMPARE(SettingsPages::favorites(group), expected);
    }

    void favoritesAreCapped()
    {
        KConfigGroup group = freshGroup();
        QList<PageRef> many;
        for (int i = 0; i < SettingsPages::MaxFavorites + 5; ++i) {
            many.append({u"page"_s, u"tab-%1"_s.arg(i)});
        }
        many.prepend(many.at(1));
        many.prepend(PageRef{u"Bad"_s, u"tab"_s});
        SettingsPages::setFavorites(group, many);
        const QList<PageRef> stored = SettingsPages::favorites(group);
        QCOMPARE(stored.size(), SettingsPages::MaxFavorites);
        QCOMPARE(stored.first(), many.at(1));
        QCOMPARE(stored.at(1), many.at(2));
        QCOMPARE(stored.at(2), many.at(4));

        SettingsPages::setFavorites(group, {});
        QVERIFY(!group.hasKey("Favorites"));
    }

    void toggling()
    {
        const PageRef a{u"window"_s, u"previews"_s};
        const PageRef b{u"tag"_s, u"search"_s};
        QCOMPARE(SettingsPages::toggled({}, a), QList<PageRef>{a});
        QCOMPARE(SettingsPages::toggled({a}, b), (QList<PageRef>{a, b}));
        QCOMPARE(SettingsPages::toggled({a, b}, a), QList<PageRef>{b});
        QCOMPARE(SettingsPages::toggled({a}, PageRef{}), QList<PageRef>{a});
    }

    void onlyKnownPagesAreAvailable()
    {
        const PageRef a{u"window"_s, u"previews"_s};
        const PageRef b{u"tag"_s, u"search"_s};
        const PageRef gone{u"window"_s, u"removed"_s};
        QCOMPARE(SettingsPages::available({b, gone, a}, {a, b}), (QList<PageRef>{b, a}));
    }

    void titlesAreKeptForFavoritesOnly()
    {
        KConfigGroup group = freshGroup();
        const PageRef a{u"window"_s, u"previews"_s};
        const PageRef b{u"tag"_s, u"search"_s};
        SettingsPages::setFavorites(group, {a, b});
        SettingsPages::setTitles(
            group,
            {{a.toString(), u"Interface › Previews"_s}, {b.toString(), u"  "_s}, {u"other/tab"_s, u"Other › Tab"_s}, {u"tag/fields"_s, QString(201, u'x')}});
        QHash<QString, QString> expected{{a.toString(), u"Interface › Previews"_s}};
        QCOMPARE(SettingsPages::titles(group), expected);

        // Removing a favourite drops its title.
        SettingsPages::setFavorites(group, {b});
        QVERIFY(SettingsPages::titles(group).isEmpty());
    }

    void lastPage()
    {
        KConfigGroup group = freshGroup();
        QVERIFY(!SettingsPages::lastPage(group));
        const PageRef ref{u"plasma"_s, u"kwin"_s};
        SettingsPages::setLastPage(group, ref);
        QCOMPARE(SettingsPages::lastPage(group), std::optional<PageRef>(ref));
        SettingsPages::setLastPage(group, PageRef{});
        QVERIFY(!SettingsPages::lastPage(group));
        group.writeEntry("LastPage", u"not a page"_s);
        QVERIFY(!SettingsPages::lastPage(group));
    }

    void stateIsKeptApartFromSettings()
    {
        const KConfigGroup group = SettingsPages::stateGroup();
        QCOMPARE(group.name(), u"PreferencesPages"_s);
        QCOMPARE(group.config(), KSharedConfig::openStateConfig().data());
    }
};

QTEST_GUILESS_MAIN(SettingsPagesTest)

#include "settingspagestest.moc"
