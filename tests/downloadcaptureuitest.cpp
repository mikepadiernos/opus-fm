// SPDX-License-Identifier: GPL-3.0-or-later

#include "browserintegration.h"
#include "clipboardcapture.h"
#include "downloadcapture.h"
#include "downloadcapturesettings.h"
#include "downloadsservice.h"
#include "secretclipboard.h"
#include "settings.h"

#include <QCheckBox>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMimeData>
#include <QPushButton>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class DownloadCaptureUiTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        Settings::self()->setDefaults();
        Settings::self()->save();
    }

    void addsLinksFromTheHost()
    {
        QStringList asked;
        DownloadsService service([&asked](const QString &text) {
            asked.append(text);
        });
        QCOMPARE(DownloadsService::objectPath(), u"/Downloads"_s);
        const QByteArray json = DownloadCapture::linksJson({{QUrl(u"https://example.org/a.zip"_s), {}, {}, -1, {}, u"k=v"_s, {}}});
        QVERIFY(service.Add(QString::fromUtf8(json)));
        QCOMPARE(asked, QStringList{QString::fromUtf8(json)});
        // Nothing to download, or too much text, isn't shown.
        QVERIFY(!service.Add(u"{\"links\": []}"_s));
        QVERIFY(!service.Add(u"not json"_s));
        QVERIFY(!service.Add(QString(2 * 1024 * 1024, u' ')));
        QCOMPARE(asked.size(), 1);
    }

    void offersCopiedDownloadLinks()
    {
        QStringList opened;
        ClipboardCapture capture([&opened](const QString &text) {
            opened.append(text);
        });
        QSignalSpy offered(&capture, &ClipboardCapture::offered);
        QMimeData file;
        file.setText(u"https://example.org/files/setup.iso"_s);
        // Off by default.
        QVERIFY(!capture.isActive());
        QVERIFY(!capture.consider(&file));

        Settings::setClipboardCapture(true);
        Settings::self()->save();
        QTRY_VERIFY(capture.isActive());
        QVERIFY(capture.consider(&file));
        QCOMPARE(offered.size(), 1);
        QCOMPARE(offered.first().at(1).toInt(), 1);
        // The same copy isn't offered twice.
        QVERIFY(!capture.consider(&file));
        capture.openOffered();
        QCOMPARE(opened, QStringList{u"https://example.org/files/setup.iso"_s});

        QMimeData page;
        page.setText(u"https://example.org/about"_s);
        QVERIFY(!capture.consider(&page));
        QMimeData secret;
        secret.setText(u"https://example.org/files/secret.zip"_s);
        secret.setData(QString(SecretClipboard::hintFormat), "secret");
        QVERIFY(!capture.consider(&secret));
        QMimeData own;
        own.setText(u"https://example.org/files/own.zip"_s);
        QVERIFY(!capture.consider(&own, true));
        QVERIFY(capture.consider(&own));

        Settings::setClipboardFiles(false);
        Settings::self()->save();
        QMimeData another;
        another.setText(u"https://example.org/files/another.zip"_s);
        QVERIFY(!capture.consider(&another));
        Settings::setClipboardCapture(false);
        Settings::self()->save();
        QTRY_VERIFY(!capture.isActive());
    }

    void startsCopiedLinksAtOnceWhenAsked()
    {
        QStringList opened;
        QStringList startedTexts;
        int returned = 1;
        int shown = 0;
        ClipboardCapture capture([&opened](const QString &text) {
            opened.append(text);
        });
        capture.setStartHandler(
            [&startedTexts, &returned](const QString &text) {
                startedTexts.append(text);
                return returned;
            },
            [&shown] {
                ++shown;
            });
        QSignalSpy offered(&capture, &ClipboardCapture::offered);
        QSignalSpy started(&capture, &ClipboardCapture::started);
        Settings::setClipboardCapture(true);
        Settings::self()->save();
        QTRY_VERIFY(capture.isActive());

        // Off by default: copied links are offered.
        QVERIFY(!Settings::clipboardStart());
        QMimeData first;
        first.setText(u"https://example.org/files/first.iso"_s);
        QVERIFY(capture.consider(&first));
        QCOMPARE(offered.size(), 1);
        QVERIFY(startedTexts.isEmpty());

        Settings::setClipboardStart(true);
        Settings::self()->save();
        QMimeData second;
        second.setText(u"https://example.org/files/second.iso"_s);
        QVERIFY(capture.consider(&second));
        QCOMPARE(startedTexts, QStringList{u"https://example.org/files/second.iso"_s});
        QCOMPARE(started.size(), 1);
        QCOMPARE(started.first().at(1).toInt(), 1);
        QCOMPARE(offered.size(), 1);

        // Links it can't start are offered instead.
        returned = 0;
        QMimeData third;
        third.setText(u"https://example.org/files/third.iso"_s);
        QVERIFY(capture.consider(&third));
        QCOMPARE(offered.size(), 2);
        QCOMPARE(started.size(), 1);
        QVERIFY(opened.isEmpty());
        QCOMPARE(shown, 0);
        Settings::self()->setDefaults();
        Settings::self()->save();
        QTRY_VERIFY(!capture.isActive());
    }

    void editsCategoriesAndSites()
    {
        DownloadCategoryChecks categories;
        QSignalSpy changed(&categories, &DownloadCategoryChecks::categoriesChanged);
        categories.setCategories({u"video"_s, u"archive"_s});
        QCOMPARE(categories.categories(), (QStringList{u"video"_s, u"archive"_s}));
        QCOMPARE(changed.size(), 1);
        categories.findChild<QCheckBox *>(u"downloadCategory_torrent"_s)->click();
        QCOMPARE(categories.categories(), (QStringList{u"video"_s, u"archive"_s, u"torrent"_s}));
        QCOMPARE(changed.size(), 2);

        SiteListEditor sites;
        QSignalSpy sitesChanged(&sites, &SiteListEditor::sitesChanged);
        auto *input = sites.findChild<QLineEdit *>(u"siteListInput"_s);
        auto *add = sites.findChild<QPushButton *>(u"siteListAdd"_s);
        input->setText(u"not a site"_s);
        QVERIFY(!add->isEnabled());
        input->setText(u"https://www.Example.org/downloads"_s);
        QVERIFY(add->isEnabled());
        add->click();
        QCOMPARE(sites.sites(), QStringList{u"example.org"_s});
        QVERIFY(input->text().isEmpty());
        QVERIFY(!sites.addSite(u"example.org"_s));
        sites.findChild<QListWidget *>(u"siteList"_s)->setCurrentRow(0);
        sites.findChild<QPushButton *>(u"siteListRemove"_s)->click();
        QVERIFY(sites.sites().isEmpty());
        QCOMPARE(sitesChanged.size(), 2);
    }
};

QTEST_MAIN(DownloadCaptureUiTest)
#include "downloadcaptureuitest.moc"
