// SPDX-License-Identifier: GPL-3.0-or-later

#include "listfilter.h"

#include <QStandardItemModel>
#include <QTest>

using namespace Qt::StringLiterals;

namespace
{
// The display text of the first column of each of rows.
QStringList names(const QList<QPersistentModelIndex> &rows)
{
    QStringList result;
    for (const QPersistentModelIndex &row : rows) {
        result.append(row.data().toString());
    }
    result.sort();
    return result;
}

QStandardItem *addRow(QStandardItem *parent, const QStringList &columns)
{
    QList<QStandardItem *> items;
    for (const QString &text : columns) {
        items.append(new QStandardItem(text));
    }
    parent->appendRow(items);
    return items.first();
}
}

class ListFilterTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void emptyFilterShowsEverything()
    {
        QStandardItemModel model;
        addRow(model.invisibleRootItem(), {u"Copy"_s});
        addRow(model.invisibleRootItem(), {u"Paste"_s});
        const auto result = ListFilter::apply(model, u"   "_s);
        QVERIFY(result.hidden.isEmpty());
        QVERIFY(result.matches.isEmpty());
    }

    void everyWordInSomeColumnIgnoringCaseAndAccents()
    {
        QStandardItemModel model;
        addRow(model.invisibleRootItem(), {u"Next Tab"_s, u"Ctrl+Page Down"_s});
        addRow(model.invisibleRootItem(), {u"Previous Tab"_s, u"Ctrl+Page Up"_s});
        addRow(model.invisibleRootItem(), {u"Créer un dossier"_s, u"F10"_s});
        auto result = ListFilter::apply(model, u"tab down"_s);
        QCOMPARE(names(result.matches), QStringList{u"Next Tab"_s});
        QCOMPARE(names(result.hidden), (QStringList{u"Créer un dossier"_s, u"Previous Tab"_s}));
        result = ListFilter::apply(model, u"CREER"_s);
        QCOMPARE(names(result.matches), QStringList{u"Créer un dossier"_s});
    }

    void aMatchingHeadingShowsItsRows()
    {
        QStandardItemModel model;
        QStandardItem *images = addRow(model.invisibleRootItem(), {u"Images"_s});
        addRow(images, {u"Aperture"_s});
        addRow(images, {u"Exposure time"_s});
        QStandardItem *audio = addRow(model.invisibleRootItem(), {u"Audio"_s});
        addRow(audio, {u"Album"_s});
        const auto result = ListFilter::apply(model, u"images"_s);
        QCOMPARE(names(result.matches), QStringList{u"Images"_s});
        QCOMPARE(names(result.hidden), (QStringList{u"Album"_s, u"Audio"_s}));
    }

    void aMatchKeepsItsHeadingShown()
    {
        QStandardItemModel model;
        QStandardItem *images = addRow(model.invisibleRootItem(), {u"Images"_s});
        addRow(images, {u"Aperture"_s});
        addRow(images, {u"Exposure time"_s});
        QStandardItem *audio = addRow(model.invisibleRootItem(), {u"Audio"_s});
        addRow(audio, {u"Album"_s});
        const auto result = ListFilter::apply(model, u"exposure"_s);
        QCOMPARE(names(result.matches), QStringList{u"Exposure time"_s});
        QCOMPARE(names(result.hidden), (QStringList{u"Album"_s, u"Aperture"_s, u"Audio"_s}));
    }

    void excludedRowsStayHiddenAndNeverMatch()
    {
        QStandardItemModel model;
        addRow(model.invisibleRootItem(), {u"Aperture"_s});
        QStandardItem *gone = addRow(model.invisibleRootItem(), {u"Aperture value"_s});
        addRow(gone, {u"Aperture child"_s});
        const auto excluded = [](const QModelIndex &index) {
            return index.data().toString() == u"Aperture value"_s;
        };
        auto result = ListFilter::apply(model, QString(), excluded);
        QCOMPARE(names(result.hidden), QStringList{u"Aperture value"_s});
        result = ListFilter::apply(model, u"aperture"_s, excluded);
        QCOMPARE(names(result.matches), QStringList{u"Aperture"_s});
        QCOMPARE(names(result.hidden), QStringList{u"Aperture value"_s});
    }

    void nothingMatching()
    {
        QStandardItemModel model;
        addRow(model.invisibleRootItem(), {u"Copy"_s});
        const auto result = ListFilter::apply(model, u"zzqxv"_s);
        QVERIFY(result.matches.isEmpty());
        QCOMPARE(names(result.hidden), QStringList{u"Copy"_s});
    }

    void matchesComeInTheOrderShown()
    {
        QStandardItemModel model;
        QStandardItem *tabs = addRow(model.invisibleRootItem(), {u"Tabs"_s});
        addRow(tabs, {u"Next Tab"_s});
        addRow(model.invisibleRootItem(), {u"Close Tab"_s});
        const auto result = ListFilter::apply(model, u"tab"_s);
        QStringList order;
        for (const QPersistentModelIndex &match : result.matches) {
            order.append(match.data().toString());
        }
        QCOMPARE(order, (QStringList{u"Tabs"_s, u"Next Tab"_s, u"Close Tab"_s}));
    }
};

QTEST_GUILESS_MAIN(ListFilterTest)
#include "listfiltertest.moc"
