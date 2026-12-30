// SPDX-License-Identifier: GPL-3.0-or-later

#include "adminauthentication.h"
#include "adminmode.h"

#include <KIO/Global>

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;
using Kind = OperationRecord::Kind;
using Status = AdminAuthentication::FingerprintStatus;

namespace
{
bool writeFile(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}
}

class AdminAuthenticationTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void recognizesDeniedAccess()
    {
        for (const int error :
             {KIO::ERR_ACCESS_DENIED, KIO::ERR_WRITE_ACCESS_DENIED, KIO::ERR_CANNOT_OPEN_FOR_WRITING, KIO::ERR_CANNOT_MKDIR, KIO::ERR_CANNOT_DELETE}) {
            QVERIFY2(AdminAuthentication::deniesAccess(error), qPrintable(QString::number(error)));
        }
        for (const int error : {0, int(KIO::ERR_DISK_FULL), int(KIO::ERR_DOES_NOT_EXIST), int(KIO::ERR_USER_CANCELED)}) {
            QVERIFY2(!AdminAuthentication::deniesAccess(error), qPrintable(QString::number(error)));
        }
    }

    void decidesWhenAdministratorRightsWereMissing()
    {
        const auto onlyHome = [](const QString &folder) {
            return !folder.startsWith(u"/etc"_s);
        };
        const QUrl homeFile = QUrl::fromLocalFile(u"/home/user/a.txt"_s);
        const QUrl systemFile = QUrl::fromLocalFile(u"/etc/b.conf"_s);
        const QUrl system = QUrl::fromLocalFile(u"/etc"_s);
        const QUrl home = QUrl::fromLocalFile(u"/home/user"_s);
        QVERIFY(AdminAuthentication::needsAdministrator(Kind::Copy, {homeFile}, system, onlyHome));
        QVERIFY(!AdminAuthentication::needsAdministrator(Kind::Copy, {systemFile}, home, onlyHome));
        // Moving out of a folder also changes that folder.
        QVERIFY(AdminAuthentication::needsAdministrator(Kind::Move, {systemFile}, home, onlyHome));
        QVERIFY(AdminAuthentication::needsAdministrator(Kind::Delete, {systemFile}, {}, onlyHome));
        QVERIFY(!AdminAuthentication::needsAdministrator(Kind::Delete, {homeFile}, {}, onlyHome));
        // A remote destination is the server's business.
        QVERIFY(!AdminAuthentication::needsAdministrator(Kind::Copy, {homeFile}, QUrl(u"sftp://host/etc"_s), onlyHome));

        // By default the folder's permissions are read; a missing folder is judged by its nearest existing parent.
        QTemporaryDir dir;
        QVERIFY(!AdminAuthentication::needsAdministrator(Kind::Copy, {homeFile}, QUrl::fromLocalFile(dir.filePath(u"new/deeper"_s))));
    }

    void retriesThroughTheAdminWorker()
    {
        const OperationRecord::Retry copy{Kind::Copy,
                                          {QUrl::fromLocalFile(u"/home/user/a.txt"_s)},
                                          QUrl::fromLocalFile(u"/etc"_s),
                                          {QUrl::fromLocalFile(u"/home/user/done.txt"_s)}};
        const std::optional<OperationRecord::Retry> admin = AdminAuthentication::asAdministrator(copy);
        QVERIFY(admin);
        QCOMPARE(admin->kind, Kind::Copy);
        QCOMPARE(admin->sources, QList<QUrl>{AdminMode::toAdmin(QUrl::fromLocalFile(u"/home/user/a.txt"_s))});
        QCOMPARE(admin->destination, AdminMode::toAdmin(QUrl::fromLocalFile(u"/etc"_s)));
        QVERIFY(AdminMode::isAdminUrl(admin->destination));
        QCOMPARE(admin->transferred.size(), 1);

        const std::optional<OperationRecord::Retry> deletion =
            AdminAuthentication::asAdministrator({Kind::Delete, {QUrl::fromLocalFile(u"/etc/b.conf"_s)}, {}, {}});
        QVERIFY(deletion);
        QVERIFY(deletion->destination.isEmpty());
        // kio-admin has no trash, and remote items can't be changed as a local administrator.
        QVERIFY(!AdminAuthentication::asAdministrator({Kind::Trash, {QUrl::fromLocalFile(u"/etc/b.conf"_s)}, {}, {}}));
        QVERIFY(!AdminAuthentication::asAdministrator({Kind::Copy, {QUrl(u"sftp://host/a"_s)}, QUrl::fromLocalFile(u"/etc"_s), {}}));
        QVERIFY(!AdminAuthentication::asAdministrator({Kind::Copy, {QUrl::fromLocalFile(u"/a"_s)}, QUrl(u"smb://host/share"_s), {}}));
        QVERIFY(!AdminAuthentication::asAdministrator({Kind::Delete, {}, {}, {}}));
    }

    void readsPamServices()
    {
        QTemporaryDir root;
        const QString etc = root.filePath(u"etc/pam.d"_s);
        const QString vendor = root.filePath(u"usr/lib/pam.d"_s);
        const QStringList directories{etc, vendor};

        // Fedora: polkit-1 includes system-auth, which authselect may give pam_fprintd.
        QVERIFY(writeFile(etc + u"/polkit-1"_s, "#%PAM-1.0\nauth       include      system-auth\naccount    include      system-auth\n"));
        QVERIFY(writeFile(etc + u"/system-auth"_s, "auth required pam_env.so\n# auth sufficient pam_fprintd.so\nauth sufficient pam_unix.so\n"));
        QVERIFY(!AdminAuthentication::pamServiceUsesFingerprint(u"polkit-1"_s, directories));
        QVERIFY(writeFile(etc + u"/system-auth"_s, "auth required pam_env.so\nauth sufficient pam_fprintd.so\nauth sufficient pam_unix.so\n"));
        QVERIFY(AdminAuthentication::pamServiceUsesFingerprint(u"polkit-1"_s, directories));

        // Debian: @include common-auth, with a bracketed control.
        QVERIFY(writeFile(etc + u"/debian"_s, "@include common-auth\n"));
        QVERIFY(writeFile(etc + u"/common-auth"_s, "auth\t[success=2 default=ignore]\tpam_fprintd.so max-tries=1 timeout=10\n"));
        QVERIFY(AdminAuthentication::pamServiceUsesFingerprint(u"debian"_s, directories));

        // Arch: substack, optional modules and the vendor folder when /etc has no file.
        QVERIFY(writeFile(vendor + u"/arch"_s, "auth substack system-login\n"));
        QVERIFY(writeFile(etc + u"/system-login"_s, "-auth sufficient /usr/lib/security/pam_fprintd.so\n"));
        QVERIFY(AdminAuthentication::pamServiceUsesFingerprint(u"arch"_s, directories));

        // Only authentication counts, includes that loop end, and missing services don't count.
        QVERIFY(writeFile(etc + u"/session-only"_s, "session optional pam_fprintd.so\n"));
        QVERIFY(!AdminAuthentication::pamServiceUsesFingerprint(u"session-only"_s, directories));
        QVERIFY(writeFile(etc + u"/loop-a"_s, "auth include loop-b\n"));
        QVERIFY(writeFile(etc + u"/loop-b"_s, "auth include loop-a\n"));
        QVERIFY(!AdminAuthentication::pamServiceUsesFingerprint(u"loop-a"_s, directories));
        QVERIFY(!AdminAuthentication::pamServiceUsesFingerprint(u"missing"_s, directories));
        QVERIFY(!AdminAuthentication::pamServiceUsesFingerprint(u"../etc/pam.d/polkit-1"_s, directories));
        QCOMPARE(AdminAuthentication::pamDirectories().first(), u"/etc/pam.d"_s);
    }

    void describesTheFingerprintStatus()
    {
        Status usable{Status::Reader::Present, 2, true};
        QVERIFY(usable.usable());
        QVERIFY(AdminAuthentication::hintText(usable).contains(u"fingerprint reader"_s));
        QVERIFY(AdminAuthentication::statusText(usable).contains(u"2 fingers"_s));

        Status notEnrolled{Status::Reader::Present, 0, true};
        QVERIFY(!notEnrolled.usable());
        QVERIFY(AdminAuthentication::hintText(notEnrolled).contains(u"Enroll"_s));
        Status notInPam{Status::Reader::Present, 1, false};
        QVERIFY(!notInPam.usable());
        QVERIFY(AdminAuthentication::statusText(notInPam).contains(u"PAM"_s));
        Status noReader{Status::Reader::NoReader, -1, true};
        QCOMPARE(AdminAuthentication::hintText(noReader), u"Plasma asks for your password."_s);
        QVERIFY(AdminAuthentication::statusText({Status::Reader::NoService, -1, false}).contains(u"fprintd"_s));
        QCOMPARE(AdminAuthentication::fingerprintSetupCommand(), (QStringList{u"systemsettings"_s, u"kcm_users"_s}));
    }

    void readsTheFingerprintReader()
    {
        // The container has no fprintd; on a desktop the reader is read from the system bus.
        AdminAuthentication::FingerprintReader reader;
        QSignalSpy finished(&reader, &AdminAuthentication::FingerprintReader::finished);
        reader.read();
        QTRY_COMPARE_WITH_TIMEOUT(finished.size(), 1, 15000);
        QVERIFY(reader.status().reader != Status::Reader::Unknown);
        QCOMPARE(finished.first().first().value<Status>(), reader.status());
    }
};

QTEST_GUILESS_MAIN(AdminAuthenticationTest)
#include "adminauthenticationtest.moc"
