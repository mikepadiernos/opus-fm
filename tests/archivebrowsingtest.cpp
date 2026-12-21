// SPDX-License-Identifier: GPL-3.0-or-later

#include "compressdialog.h"
#include "extractionspacecheck.h"
#include "folderview.h"
#include "mainwindow.h"
#include "pane.h"
#include "settings.h"

#include <KActionCollection>
#include <KCompressionDevice>
#include <KDirModel>
#include <KSharedConfig>
#include <KZip>

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScopeGuard>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

class ArchiveBrowsingTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_root;
    QUrl m_source;
    QUrl m_destination;
    QUrl m_archive;

    static KFileItem itemNamed(FolderView *view, const QString &name)
    {
        const KFileItemList items = view->items();
        for (const KFileItem &item : items) {
            if (item.name() == name) {
                return item;
            }
        }
        return {};
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        QVERIFY(QDir(m_root.path()).mkpath(QStringLiteral("source")));
        QVERIFY(QDir(m_root.path()).mkpath(QStringLiteral("destination")));
        KZip zip(m_root.filePath(QStringLiteral("source/photos.zip")));
        QVERIFY(zip.open(QIODevice::WriteOnly));
        QVERIFY(zip.writeFile(QStringLiteral("inner/readme.txt"), QByteArrayLiteral("hello")));
        QVERIFY(zip.close());
        m_source = QUrl::fromLocalFile(m_root.filePath(QStringLiteral("source")));
        m_destination = QUrl::fromLocalFile(m_root.filePath(QStringLiteral("destination")));
        m_archive = QUrl::fromLocalFile(m_root.filePath(QStringLiteral("source/photos.zip")));
        QFile note(m_root.filePath(QStringLiteral("source/note.txt")));
        QVERIFY(note.open(QIODevice::WriteOnly));
        note.write("hello");
    }

    void init()
    {
        KSharedConfig::openStateConfig()->deleteGroup(QStringLiteral("Session"));
        KSharedConfig::openStateConfig()->syncNow();
    }

    void openingAnArchiveBrowsesIt()
    {
        MainWindow window;
        window.openUrls({m_source, m_destination});
        FolderView *view = window.activePane()->view();
        QTRY_VERIFY(!itemNamed(view, QStringLiteral("photos.zip")).isNull());

        Q_EMIT view->itemActivated(itemNamed(view, QStringLiteral("photos.zip")));
        QVERIFY(window.activePane()->url().scheme() != QStringLiteral("file"));
        QVERIFY(window.activePane()->url().path().startsWith(m_archive.path()));
        QTRY_VERIFY(!itemNamed(view, QStringLiteral("inner")).isNull());
    }

    void goingUpLeavesTheArchive()
    {
        MainWindow window;
        window.openUrls({m_source, m_destination});
        FolderView *view = window.activePane()->view();
        QTRY_VERIFY(!itemNamed(view, QStringLiteral("photos.zip")).isNull());
        Q_EMIT view->itemActivated(itemNamed(view, QStringLiteral("photos.zip")));
        QTRY_VERIFY(!itemNamed(view, QStringLiteral("inner")).isNull());

        window.activePane()->goUp();
        QTRY_COMPARE(window.activePane()->url().adjusted(QUrl::StripTrailingSlash), m_source);
    }

    void compressDialogDefaultsAndValidation()
    {
        CompressDialog dialog(QStringLiteral("note"), false, nullptr);
        QCOMPARE(dialog.archiveName(), QStringLiteral("note"));
        QCOMPARE(dialog.format(), ArchiveWriter::Format::Zip);
        QVERIFY(!dialog.toOtherPane());
        QVERIFY(!dialog.findChild<QComboBox *>(QStringLiteral("archiveLocation"))->isEnabled());

        auto *name = dialog.findChild<QLineEdit *>(QStringLiteral("archiveName"));
        QPushButton *ok = dialog.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
        name->setText(QStringLiteral("  "));
        QVERIFY(!ok->isEnabled());
        name->setText(QStringLiteral("a/b"));
        QVERIFY(!ok->isEnabled());
        name->setText(QStringLiteral(" Backup "));
        QVERIFY(ok->isEnabled());
        QCOMPARE(dialog.archiveName(), QStringLiteral("Backup"));
        auto *password = dialog.findChild<QLineEdit *>(QStringLiteral("archivePassword"));
        auto *confirmation = dialog.findChild<QLineEdit *>(QStringLiteral("archivePasswordConfirmation"));
        password->setText(QStringLiteral("secret"));
        QVERIFY(!ok->isEnabled());
        confirmation->setText(QStringLiteral("secret"));
        QVERIFY(ok->isEnabled());
        QCOMPARE(dialog.password(), QStringLiteral("secret"));
        dialog.findChild<QComboBox *>(QStringLiteral("archiveFormat"))->setCurrentIndex(ArchiveWriter::formats().indexOf(ArchiveWriter::Format::TarGz));
        QVERIFY(!password->isEnabled());
        QVERIFY(!ok->isEnabled());
    }

    void compressDialogSplitsAndHandsOffToArk()
    {
        CompressDialog plain(QStringLiteral("note"), false, nullptr);
        QVERIFY(!plain.findChild<QPushButton *>(QStringLiteral("compressWithArk"))->isEnabled());
        QCOMPARE(plain.volumeSize(), 0);
        auto *split = plain.findChild<QCheckBox *>(QStringLiteral("archiveSplit"));
        auto *size = plain.findChild<QSpinBox *>(QStringLiteral("archiveVolumeSize"));
        QVERIFY(split && size && !size->isEnabled());
        split->setChecked(true);
        QVERIFY(size->isEnabled());
        size->setValue(5);
        QCOMPARE(plain.volumeSize(), qint64(5) * 1024 * 1024);
        plain.findChild<QComboBox *>(QStringLiteral("archiveFormat"))->setCurrentIndex(ArchiveWriter::formats().indexOf(ArchiveWriter::Format::SevenZip));
        QCOMPARE(plain.format(), ArchiveWriter::Format::SevenZip);
        QVERIFY(!plain.findChild<QLineEdit *>(QStringLiteral("archivePassword"))->isEnabled());

        CompressDialog withArk(QStringLiteral("note"), false, nullptr, ArchiveWriter::Format::Zip, false, true);
        auto *ark = withArk.findChild<QPushButton *>(QStringLiteral("compressWithArk"));
        QVERIFY(ark->isEnabled());
        QTimer::singleShot(0, ark, &QPushButton::click);
        QCOMPARE(withArk.exec(), CompressDialog::UseArk);
    }

    void compressDialogTakesTheCreationDefaults()
    {
        CompressDialog dialog(QStringLiteral("note"), false, nullptr);
        auto *split = dialog.findChild<QCheckBox *>(QStringLiteral("archiveSplit"));
        auto *size = dialog.findChild<QSpinBox *>(QStringLiteral("archiveVolumeSize"));
        auto *password = dialog.findChild<QLineEdit *>(QStringLiteral("archivePassword"));
        auto *confirmation = dialog.findChild<QLineEdit *>(QStringLiteral("archivePasswordConfirmation"));
        QPushButton *ok = dialog.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
        QVERIFY(!password->isHidden() && !confirmation->isHidden());

        dialog.setVolumeDefaults(true, 650);
        QVERIFY(split->isChecked() && size->isEnabled());
        QCOMPARE(dialog.volumeSize(), qint64(650) * 1024 * 1024);
        dialog.setVolumeDefaults(false, 4);
        QVERIFY(!split->isChecked() && !size->isEnabled());
        QCOMPARE(size->value(), 4);
        QCOMPARE(dialog.volumeSize(), 0);

        password->setText(QStringLiteral("secret"));
        QVERIFY(!ok->isEnabled());
        dialog.setPasswordOffered(false);
        QVERIFY(password->isHidden() && confirmation->isHidden());
        QVERIFY(dialog.password().isEmpty());
        QVERIFY(ok->isEnabled());
        dialog.setPasswordOffered(true);
        QVERIFY(!password->isHidden() && !confirmation->isHidden());
    }

    void compressFollowsTheCreationSettings()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("source")));
        QFile input(root.filePath(QStringLiteral("source/data.bin")));
        QVERIFY(input.open(QIODevice::WriteOnly));
        const QByteArray data(2 * 1024 * 1024 + 512 * 1024, 'x');
        QVERIFY(input.write(data) == data.size());
        input.close();
        Settings::setArchiveSplitByDefault(true);
        Settings::setArchiveVolumeSizeMiB(1);
        Settings::setArchivePromptForPassword(false);
        const auto restore = qScopeGuard([] {
            Settings::setArchiveSplitByDefault(false);
            Settings::setArchiveVolumeSizeMiB(100);
            Settings::setArchivePromptForPassword(true);
        });

        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(root.filePath(QStringLiteral("source")))});
        FolderView *view = window.activePane()->view();
        QTRY_COMPARE(view->itemCount(), 1);
        view->selectUrls({QUrl::fromLocalFile(input.fileName())});
        QCOMPARE(view->selectedItems().size(), 1);
        bool passwordHidden = false;
        qint64 volumeSize = 0;
        auto *poll = new QTimer(&window);
        connect(poll, &QTimer::timeout, &window, [poll, &passwordHidden, &volumeSize] {
            auto *dialog = qobject_cast<CompressDialog *>(QApplication::activeModalWidget());
            if (!dialog) {
                return;
            }
            poll->deleteLater();
            passwordHidden = dialog->findChild<QLineEdit *>(QStringLiteral("archivePassword"))->isHidden();
            volumeSize = dialog->volumeSize();
            dialog->findChild<QComboBox *>(QStringLiteral("archiveFormat"))
                ->setCurrentIndex(ArchiveWriter::formats().indexOf(ArchiveWriter::Format::ZipStored));
            dialog->accept();
        });
        poll->start(20);
        window.actionCollection()->action(QStringLiteral("compress"))->trigger();
        QVERIFY(passwordHidden);
        QCOMPARE(volumeSize, qint64(1024) * 1024);
        const QDir folder(root.filePath(QStringLiteral("source")));
        QTRY_COMPARE(folder.entryList({QStringLiteral("*.zip.0*")}).size(), 3);
    }

    void compressSplitsIntoVolumes()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("source")));
        QFile input(root.filePath(QStringLiteral("source/data.bin")));
        QVERIFY(input.open(QIODevice::WriteOnly));
        const QByteArray data(3 * 1024 * 1024 + 512 * 1024, 'x');
        QVERIFY(input.write(data) == data.size());
        input.close();
        QFile existing(root.filePath(QStringLiteral("source/data.zip")));
        QVERIFY(existing.open(QIODevice::WriteOnly));
        existing.close();

        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(root.filePath(QStringLiteral("source")))});
        FolderView *view = window.activePane()->view();
        QTRY_COMPARE(view->itemCount(), 2);
        view->selectUrls({QUrl::fromLocalFile(input.fileName())});
        QCOMPARE(view->selectedItems().size(), 1);
        auto *poll = new QTimer(&window);
        QObject::connect(poll, &QTimer::timeout, poll, [poll] {
            auto *dialog = qobject_cast<CompressDialog *>(QApplication::activeModalWidget());
            if (!dialog) {
                return;
            }
            poll->deleteLater();
            dialog->findChild<QComboBox *>(QStringLiteral("archiveFormat"))
                ->setCurrentIndex(ArchiveWriter::formats().indexOf(ArchiveWriter::Format::ZipStored));
            dialog->findChild<QCheckBox *>(QStringLiteral("archiveSplit"))->setChecked(true);
            dialog->findChild<QSpinBox *>(QStringLiteral("archiveVolumeSize"))->setValue(1);
            dialog->accept();
        });
        poll->start(20);
        window.actionCollection()->action(QStringLiteral("compress"))->trigger();
        const QDir folder(root.filePath(QStringLiteral("source")));
        QTRY_COMPARE(folder.entryList({QStringLiteral("*.zip.0*")}).size(), 4);
        const QStringList volumes = folder.entryList({QStringLiteral("*.zip.0*")});
        QVERIFY2(volumes.first().endsWith(QStringLiteral(".zip.001")) && volumes.first() != QStringLiteral("data.zip.001"), qPrintable(volumes.join(u',')));
        QCOMPARE(folder.entryList({QStringLiteral("*.zip")}), QStringList{QStringLiteral("data.zip")});
        QCOMPARE(QFileInfo(folder.filePath(volumes.first())).size(), 1024 * 1024);
        QCOMPARE(existing.size(), 0);
    }

    void compressWritesAnArchiveAndNeverOverwrites()
    {
        QVERIFY(QDir(m_root.path()).mkpath(QStringLiteral("pack")));
        QVERIFY(QDir(m_root.path()).mkpath(QStringLiteral("packed")));
        QFile note(m_root.filePath(QStringLiteral("pack/note.txt")));
        QVERIFY(note.open(QIODevice::WriteOnly));
        note.close();
        const QUrl pack = QUrl::fromLocalFile(m_root.filePath(QStringLiteral("pack")));

        MainWindow window;
        window.openUrls({pack, QUrl::fromLocalFile(m_root.filePath(QStringLiteral("packed")))});
        FolderView *view = window.activePane()->view();
        QTRY_COMPARE(view->itemCount(), 1);
        view->selectUrls({QUrl::fromLocalFile(note.fileName())});
        QCOMPARE(view->selectedItems().size(), 1);

        // Picks a format and location in the dialog once it is shown, then accepts it.
        const auto answer = [&window](ArchiveWriter::Format format, bool otherPane) {
            auto *poll = new QTimer(&window);
            QObject::connect(poll, &QTimer::timeout, poll, [poll, format, otherPane] {
                auto *dialog = qobject_cast<CompressDialog *>(QApplication::activeModalWidget());
                if (!dialog) {
                    return;
                }
                poll->deleteLater();
                dialog->findChild<QComboBox *>(QStringLiteral("archiveFormat"))->setCurrentIndex(ArchiveWriter::formats().indexOf(format));
                dialog->findChild<QComboBox *>(QStringLiteral("archiveLocation"))->setCurrentIndex(otherPane ? 1 : 0);
                dialog->accept();
            });
            poll->start(20);
        };
        QAction *compress = window.actionCollection()->action(QStringLiteral("compress"));
        QVERIFY(compress);

        answer(ArchiveWriter::Format::TarGz, false);
        compress->trigger();
        QTRY_VERIFY(QFile::exists(m_root.filePath(QStringLiteral("pack/note.tar.gz"))));

        answer(ArchiveWriter::Format::TarGz, false);
        compress->trigger();
        QTRY_COMPARE(QDir(pack.toLocalFile()).entryList({QStringLiteral("*.tar.gz")}).size(), 2);

        answer(ArchiveWriter::Format::Zip, true);
        compress->trigger();
        QTRY_VERIFY(QFile::exists(m_root.filePath(QStringLiteral("packed/note.zip"))));
    }

    void defaultOtherPaneDestinationPreservesExistingArchive()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("source")));
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("destination")));
        QFile input(root.filePath(QStringLiteral("source/note.txt")));
        QVERIFY(input.open(QIODevice::WriteOnly));
        QCOMPARE(input.write("new"), 3);
        input.close();
        QFile existing(root.filePath(QStringLiteral("destination/note.zip")));
        QVERIFY(existing.open(QIODevice::WriteOnly));
        QCOMPARE(existing.write("existing"), 8);
        existing.close();
        Settings::setArchiveOtherPaneByDefault(true);
        const auto restore = qScopeGuard([] {
            Settings::setArchiveOtherPaneByDefault(false);
        });
        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(root.filePath(QStringLiteral("source"))), QUrl::fromLocalFile(root.filePath(QStringLiteral("destination")))});
        FolderView *view = window.activePane()->view();
        QTRY_COMPARE(view->itemCount(), 1);
        view->selectUrls({QUrl::fromLocalFile(input.fileName())});
        QCOMPARE(view->selectedItems().size(), 1);
        bool choseOtherPane = false;
        auto *poll = new QTimer(&window);
        connect(poll, &QTimer::timeout, &window, [poll, &choseOtherPane] {
            auto *dialog = qobject_cast<CompressDialog *>(QApplication::activeModalWidget());
            if (dialog) {
                choseOtherPane = dialog->toOtherPane();
                poll->deleteLater();
                dialog->accept();
            }
        });
        poll->start(20);
        window.actionCollection()->action(QStringLiteral("compress"))->trigger();
        QVERIFY(choseOtherPane);
        QTRY_COMPARE(QDir(root.filePath(QStringLiteral("destination"))).entryList({QStringLiteral("*.zip")}).size(), 2);
        const auto written = [&root] {
            const QDir destination(root.filePath(QStringLiteral("destination")));
            const QStringList names = destination.entryList({QStringLiteral("*.zip")});
            for (const QString &name : names) {
                if (name != QLatin1String("note.zip")) {
                    KZip archive(destination.filePath(name));
                    if (archive.open(QIODevice::ReadOnly) && archive.directory()->file(QStringLiteral("note.txt"))) {
                        return true;
                    }
                }
            }
            return false;
        };
        QTRY_VERIFY(written());
        QVERIFY(existing.open(QIODevice::ReadOnly));
        QCOMPARE(existing.readAll(), QByteArrayLiteral("existing"));
    }

    void extractToOtherPaneNeverOverwrites()
    {
        MainWindow window;
        window.openUrls({m_source, m_destination});
        FolderView *view = window.activePane()->view();
        // The view's model fills after the lister, which a cached listing fills at once.
        QTRY_COMPARE(view->itemCount(), 2);
        view->selectUrls({m_archive});
        QCOMPARE(view->selectedItems().size(), 1);

        QAction *extract = window.actionCollection()->action(QStringLiteral("extract_to_other_pane"));
        QVERIFY(extract);
        extract->trigger();
        QTRY_VERIFY(QFile::exists(m_root.filePath(QStringLiteral("destination/photos/inner/readme.txt"))));

        extract->trigger();
        QTRY_COMPARE(QDir(m_destination.toLocalFile()).entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(), 2);
    }

    void singleCompressedFileBrowsesAndExtracts()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("source")));
        QVERIFY(QDir(root.path()).mkdir(QStringLiteral("destination")));
        const QString path = root.filePath(QStringLiteral("source/dump.sql.gz"));
        KCompressionDevice device(path, KCompressionDevice::GZip);
        QVERIFY(device.open(QIODevice::WriteOnly));
        QCOMPARE(device.write("select 1;\n"), 10);
        device.close();

        MainWindow window;
        window.openUrls({QUrl::fromLocalFile(root.filePath(QStringLiteral("source"))), QUrl::fromLocalFile(root.filePath(QStringLiteral("destination")))});
        FolderView *view = window.activePane()->view();
        QTRY_COMPARE(view->itemCount(), 1);
        view->selectUrls({QUrl::fromLocalFile(path)});
        QCOMPARE(view->selectedItems().size(), 1);
        QVERIFY(window.actionCollection()->action(QStringLiteral("extract_to_other_pane"))->isEnabled());
        QVERIFY(window.actionCollection()->action(QStringLiteral("test_archive_integrity"))->isEnabled());
        QVERIFY(!window.actionCollection()->action(QStringLiteral("extract_protected_archive"))->isEnabled());

        QAction *extract = window.actionCollection()->action(QStringLiteral("extract_to_other_pane"));
        extract->trigger();
        const QString first = root.filePath(QStringLiteral("destination/dump.sql"));
        QTRY_VERIFY(QFile::exists(first));
        QFile extracted(first);
        QTRY_COMPARE(QFileInfo(first).size(), 10);
        QVERIFY(extracted.open(QIODevice::ReadOnly));
        QCOMPARE(extracted.readAll(), QByteArrayLiteral("select 1;\n"));
        extracted.close();

        extract->trigger();
        const QDir destination(root.filePath(QStringLiteral("destination")));
        QTRY_COMPARE(destination.entryList(QDir::Files).size(), 2);
        QTRY_VERIFY(destination.entryList(QDir::Files).contains(QStringLiteral("dump (1).sql")));
        QCOMPARE(QFileInfo(first).size(), 10);

        Q_EMIT view->itemActivated(itemNamed(view, QStringLiteral("dump.sql.gz")));
        QCOMPARE(window.activePane()->url().scheme(), QStringLiteral("opus-compressed"));
        QTRY_VERIFY(!itemNamed(view, QStringLiteral("dump.sql")).isNull());
        const QAbstractItemModel *model = view->currentView()->model();
        QCOMPARE(model->index(0, KDirModel::Size).data().toString(), QStringLiteral("Unknown"));

        window.activePane()->goUp();
        QTRY_COMPARE(window.activePane()->url().adjusted(QUrl::StripTrailingSlash), QUrl::fromLocalFile(root.filePath(QStringLiteral("source"))));
    }
    void extractAsksWhenSpaceMayRunOut()
    {
        QTemporaryDir destination;
        QVERIFY(destination.isValid());
        ExtractionSpaceCheck::setProbeForTesting([](const QUrl &folder) {
            return ExtractionSpace::Volume{folder.toLocalFile(), QStringLiteral("x"), 1};
        });
        const auto restore = qScopeGuard([] {
            ExtractionSpaceCheck::setProbeForTesting({});
        });
        MainWindow window;
        window.openUrls({m_source, QUrl::fromLocalFile(destination.path())});
        FolderView *view = window.activePane()->view();
        QTRY_COMPARE(view->itemCount(), 2);
        view->selectUrls({m_archive});
        QCOMPARE(view->selectedItems().size(), 1);
        QAction *extract = window.actionCollection()->action(QStringLiteral("extract_to_other_pane"));
        QVERIFY(extract);

        // Answers the space prompt once it is shown, recording its title.
        QString title;
        const auto answer = [&window, &title](QMessageBox::StandardButton button) {
            auto *poll = new QTimer(&window);
            QObject::connect(poll, &QTimer::timeout, poll, [poll, button, &title] {
                auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                if (!box) {
                    return;
                }
                poll->deleteLater();
                title = box->windowTitle();
                box->button(button)->click();
            });
            poll->start(20);
        };

        answer(QMessageBox::No);
        extract->trigger();
        QTRY_COMPARE(title, QStringLiteral("Space May Run Out"));
        QTest::qWait(200);
        QVERIFY(QDir(destination.path()).isEmpty());

        title.clear();
        answer(QMessageBox::Yes);
        extract->trigger();
        QTRY_COMPARE(title, QStringLiteral("Space May Run Out"));
        QTRY_VERIFY(QFile::exists(destination.filePath(QStringLiteral("photos/inner/readme.txt"))));
    }
};

QTEST_MAIN(ArchiveBrowsingTest)

#include "archivebrowsingtest.moc"
