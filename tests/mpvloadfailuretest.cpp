// SPDX-License-Identifier: GPL-3.0-or-later

// libmpv is loaded on first use (#478), so a missing or broken libmpv
// surfaces only when playback starts. ctest runs this test with a stand-in
// libmpv first on LD_LIBRARY_PATH, built from fakempv.cpp, which lacks every
// function Plasma Opus needs.

#include "mediabackend.h"
#include "mediaview.h"
#include "mpvlibrary.h"
#include "mpvplayer.h"
#include "settings.h"
#include "wavfixture.h"

#include <QLabel>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

class MpvLoadFailureTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;

private Q_SLOTS:
    void initTestCase()
    {
        if (!qEnvironmentVariable("LD_LIBRARY_PATH").contains(QStringLiteral(OPUSFM_FAKE_MPV_DIR))) {
            QSKIP("Run through ctest, which loads the stand-in libmpv");
        }
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_dir.isValid());
        QVERIFY(writeSilentWav(m_dir.filePath(QStringLiteral("silence.wav")), 1000));
        QVERIFY(!MpvLibrary::loadAttempted());
    }

    void reportsTheMissingFunction()
    {
        QVERIFY(!MpvLibrary::api());
        QVERIFY(MpvLibrary::loadAttempted());
        QVERIFY2(MpvLibrary::errorString().contains(QStringLiteral("mpv_create")), qPrintable(MpvLibrary::errorString()));
    }

    void isNotRetried()
    {
        const QString error = MpvLibrary::errorString();
        QVERIFY(!MpvLibrary::api());
        QCOMPARE(MpvLibrary::errorString(), error);
    }

    void playerIsInvalidAndInert()
    {
        MpvPlayer player;
        QVERIFY(!player.isValid());
        QVERIFY(!player.handle());
        QCOMPARE(player.errorString(), MpvLibrary::errorString());
        QSignalSpy errors(&player, &MpvPlayer::errorOccurred);
        player.load(m_dir.filePath(QStringLiteral("silence.wav")), false, true);
        player.setPaused(false);
        player.seek(1);
        player.stop();
        QVERIFY(player.path().isEmpty());
        QCOMPARE(player.duration(), 0.0);
        QCOMPARE(errors.count(), 0);
    }

    void mediaViewFallsBackWithTheReason()
    {
        Settings::setMediaBackend(Settings::EnumMediaBackend::Mpv);
        MediaView view;
        view.show();
        view.open(QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("silence.wav"))), false, false);
        QVERIFY(!view.mpvPlayer());
        QVERIFY(view.player());
        auto *notice = view.findChild<QLabel *>(QStringLiteral("mediaNotice"));
        QVERIFY(notice);
        QVERIFY(notice->isVisible());
        QCOMPARE(notice->text(), MediaBackend::startFailedNotice(MpvLibrary::errorString()));
        // Opening another file tries mpv again and falls back the same way.
        view.clear();
        view.open(QUrl::fromLocalFile(m_dir.filePath(QStringLiteral("silence.wav"))), false, false);
        QVERIFY(!view.mpvPlayer());
        QVERIFY(view.player());
        QVERIFY(notice->isVisible());
    }
};

QTEST_MAIN(MpvLoadFailureTest)

#include "mpvloadfailuretest.moc"
