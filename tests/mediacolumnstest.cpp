// SPDX-License-Identifier: GPL-3.0-or-later

#include "mediacolumns.h"

#include <QSet>
#include <QTest>

class MediaColumnsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void classifiesMediaAndMixedFolders()
    {
        using enum MediaColumns::FolderType;
        QCOMPARE(MediaColumns::classify({}), General);
        QCOMPARE(MediaColumns::classify({QStringLiteral("audio/mpeg")}), Audio);
        QCOMPARE(MediaColumns::classify({QStringLiteral("video/mp4")}), Video);
        QCOMPARE(MediaColumns::classify({QStringLiteral("image/jpeg")}), Image);
        QCOMPARE(MediaColumns::classify({QStringLiteral("audio/mpeg"), QStringLiteral("image/png")}), General);
        QCOMPARE(MediaColumns::classify({QStringLiteral("audio/mpeg"), QStringLiteral("text/plain")}), General);
        QCOMPARE(MediaColumns::classify({QStringLiteral("image/png"),
                                         QStringLiteral("image/jpeg"),
                                         QStringLiteral("image/webp"),
                                         QStringLiteral("image/png"),
                                         QStringLiteral("text/plain")}),
                 Image);
    }

    void defaultsAreAvailableColumns()
    {
        QSet<QString> keys;
        for (const auto &column : MediaColumns::columns()) {
            QVERIFY(!column.key.isEmpty());
            QVERIFY(column.key.size() < 20);
            QVERIFY(!keys.contains(column.key));
            keys.insert(column.key);
        }
        for (const auto type : {MediaColumns::FolderType::Audio, MediaColumns::FolderType::Video, MediaColumns::FolderType::Image}) {
            const QStringList defaults = MediaColumns::defaults(type);
            QVERIFY(!defaults.isEmpty());
            for (const QString &key : defaults) {
                QVERIFY(keys.contains(key));
            }
        }
        QVERIFY(MediaColumns::defaults(MediaColumns::FolderType::Audio).contains(QStringLiteral("meta:artist")));
        QVERIFY(MediaColumns::defaults(MediaColumns::FolderType::Video).contains(QStringLiteral("meta:duration")));
        QVERIFY(MediaColumns::defaults(MediaColumns::FolderType::Image).contains(QStringLiteral("meta:width")));
        QVERIFY(MediaColumns::defaults(MediaColumns::FolderType::General).isEmpty());
    }
};

QTEST_GUILESS_MAIN(MediaColumnsTest)
#include "mediacolumnstest.moc"
