// SPDX-License-Identifier: GPL-3.0-or-later

#include "mediadirmodel.h"
#include "mediacolumns.h"
#include "settings.h"

#include <KDirLister>
#include <QAbstractItemModelTester>
#include <QFile>
#include <QImage>
#include <QScopeGuard>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

class MediaDirModelTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void respectsDisabledPropertiesAndSymlinks()
    {
        const QStringList previous = Settings::disabledEmbeddedMetadataKeys();
        const auto restore = qScopeGuard([previous] {
            Settings::self()->setDisabledEmbeddedMetadataKeys(previous);
        });
        Settings::self()->setDisabledEmbeddedMetadataKeys({QStringLiteral("width")});
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath(QStringLiteral("image.png"));
        QImage image(17, 23, QImage::Format_RGB32);
        image.fill(Qt::red);
        QVERIFY(image.save(path));
        QVERIFY(QFile::link(path, directory.filePath(QStringLiteral("link.png"))));
        MediaDirModel model;
        model.dirLister()->openUrl(QUrl::fromLocalFile(directory.path()));
        QTRY_COMPARE(model.rowCount(), 2);
        int width = -1;
        int height = -1;
        for (int i = 0; i < MediaColumns::columns().size(); ++i) {
            if (MediaColumns::columns().at(i).key == QLatin1String("meta:width")) {
                width = KDirModel::ColumnCount + i;
            } else if (MediaColumns::columns().at(i).key == QLatin1String("meta:height")) {
                height = KDirModel::ColumnCount + i;
            }
        }
        QVERIFY(width >= 0 && height >= 0);
        bool sawLink = false;
        for (int row = 0; row < model.rowCount(); ++row) {
            const QModelIndex name = model.index(row, 0);
            QVERIFY(!model.index(row, width).data().isValid());
            if (model.itemForIndex(name).isLink()) {
                sawLink = true;
                QVERIFY(!model.index(row, height).data().isValid());
            } else {
                QTRY_COMPARE(model.index(row, height).data().toInt(), 23);
            }
        }
        QVERIFY(sawLink);
    }

    void onlyChangedRowIsInvalidated()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QImage image(17, 23, QImage::Format_RGB32);
        image.fill(Qt::red);
        QVERIFY(image.save(directory.filePath(QStringLiteral("one.png"))));
        QVERIFY(image.save(directory.filePath(QStringLiteral("two.png"))));
        MediaDirModel model;
        model.dirLister()->openUrl(QUrl::fromLocalFile(directory.path()));
        QTRY_COMPARE(model.rowCount(), 2);
        bool received = false;
        bool targeted = false;
        connect(&model, &QAbstractItemModel::dataChanged, &model, [&](const QModelIndex &first, const QModelIndex &last) {
            if (first.column() >= KDirModel::ColumnCount) {
                received = true;
                targeted = first.row() == last.row();
            }
        });
        model.data(model.index(0, KDirModel::ColumnCount));
        QTRY_VERIFY(received);
        QVERIFY(targeted);
    }

    void queuedRequestsAreEventuallyLoaded()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QImage image(17, 23, QImage::Format_RGB32);
        image.fill(Qt::red);
        for (int i = 0; i < 280; ++i) {
            QVERIFY(image.save(directory.filePath(QStringLiteral("%1.png").arg(i))));
        }
        MediaDirModel model;
        model.dirLister()->openUrl(QUrl::fromLocalFile(directory.path()));
        QTRY_COMPARE(model.rowCount(), 280);
        int width = -1;
        for (int i = 0; i < MediaColumns::columns().size(); ++i) {
            if (MediaColumns::columns().at(i).key == QLatin1String("meta:width")) {
                width = KDirModel::ColumnCount + i;
            }
        }
        QVERIFY(width >= 0);
        QSet<int> loaded;
        connect(&model, &QAbstractItemModel::dataChanged, &model, [&](const QModelIndex &first, const QModelIndex &last) {
            if (first.column() <= width && last.column() >= width) {
                for (int row = first.row(); row <= last.row(); ++row) {
                    if (model.index(row, width).data().toInt() == 17) {
                        loaded.insert(row);
                    }
                }
            }
        });
        for (int row = 0; row < model.rowCount(); ++row) {
            model.index(row, width).data();
        }
        QTRY_COMPARE_WITH_TIMEOUT(loaded.size(), 280, 30000);
    }

    void showsImageDimensions()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath(QStringLiteral("image.png"));
        QImage image(17, 23, QImage::Format_RGB32);
        image.fill(Qt::red);
        QVERIFY(image.save(path));
        MediaDirModel model;
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.dirLister()->openUrl(QUrl::fromLocalFile(directory.path()));
        QTRY_COMPARE(model.rowCount(), 1);
        const auto columns = MediaColumns::columns();
        int width = -1;
        int height = -1;
        for (int i = 0; i < columns.size(); ++i) {
            if (columns[i].key == QLatin1String("meta:width")) {
                width = KDirModel::ColumnCount + i;
            } else if (columns[i].key == QLatin1String("meta:height")) {
                height = KDirModel::ColumnCount + i;
            }
        }
        QVERIFY(width >= 0 && height >= 0);
        QVERIFY(model.columnCount() > height);
        const QModelIndex name = model.index(0, 0);
        const QModelIndex widthIndex = model.index(0, width);
        QVERIFY(widthIndex.isValid());
        QCOMPARE(model.itemForIndex(widthIndex).url(), model.itemForIndex(name).url());
        QTRY_COMPARE(model.data(widthIndex).toInt(), 17);
        QTRY_COMPARE(model.data(model.index(0, height)).toInt(), 23);
        bool metadataChanged = false;
        connect(&model, &QAbstractItemModel::dataChanged, &model, [&](const QModelIndex &first, const QModelIndex &last) {
            metadataChanged |= first.column() <= width && last.column() >= width;
        });
        QImage replacement(31, 41, QImage::Format_RGB32);
        replacement.fill(Qt::blue);
        QVERIFY(replacement.save(path));
        model.dirLister()->updateDirectory(QUrl::fromLocalFile(directory.path()));
        QTRY_VERIFY(metadataChanged);
        QTRY_COMPARE(model.data(model.index(0, width)).toInt(), 31);
    }

    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }
};

QTEST_MAIN(MediaDirModelTest)
#include "mediadirmodeltest.moc"
