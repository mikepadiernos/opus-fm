// SPDX-License-Identifier: GPL-3.0-or-later

#include "adminauthentication.h"

#include "adminmode.h"

#include <KIO/Global>
#include <KLocalizedString>
#include <KUser>

#include <QDBusConnection>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>

using namespace Qt::StringLiterals;

namespace
{
constexpr QLatin1StringView fprintService{"net.reactivated.Fprint"};

/// The nearest folder of @p path that exists.
QString existingFolder(const QString &path)
{
    QFileInfo info(path);
    while (!info.exists() && info.absoluteFilePath() != info.absolutePath()) {
        info = QFileInfo(info.absolutePath());
    }
    return info.isDir() ? info.absoluteFilePath() : info.absolutePath();
}

bool usesFingerprint(const QString &service, const QStringList &directories, QSet<QString> &visited)
{
    // PAM names services by file name, or by an absolute path.
    if (service.isEmpty() || (!QDir::isAbsolutePath(service) && service.contains(u'/'))) {
        return false;
    }
    if (visited.contains(service)) {
        return false;
    }
    visited.insert(service);
    QString path;
    if (QDir::isAbsolutePath(service)) {
        path = service;
    } else {
        for (const QString &directory : directories) {
            const QString candidate = QDir(directory).filePath(service);
            if (QFileInfo(candidate).isFile()) {
                path = candidate;
                break;
            }
        }
    }
    QFile file(path);
    if (path.isEmpty() || !file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QStringList lines = QString::fromUtf8(file.readAll()).split(u'\n');
    for (const QString &raw : lines) {
        const QString line = raw.section(u'#', 0, 0).simplified();
        if (line.isEmpty()) {
            continue;
        }
        QStringList tokens = line.split(u' ');
        if (tokens.first() == u"@include"_s) {
            if (usesFingerprint(tokens.value(1), directories, visited)) {
                return true;
            }
            continue;
        }
        QString type = tokens.takeFirst();
        if (type.startsWith(u'-')) {
            type.remove(0, 1);
        }
        if (type != u"auth"_s || tokens.isEmpty()) {
            continue;
        }
        QString control = tokens.takeFirst();
        // [success=1 default=ignore] controls may contain spaces.
        while (control.startsWith(u'[') && !control.endsWith(u']') && !tokens.isEmpty()) {
            control += u' ' + tokens.takeFirst();
        }
        const QString module = tokens.value(0);
        if (control == u"include"_s || control == u"substack"_s) {
            if (usesFingerprint(module, directories, visited)) {
                return true;
            }
        } else if (QFileInfo(module).fileName().startsWith(u"pam_fprintd"_s)) {
            return true;
        }
    }
    return false;
}
}

namespace AdminAuthentication
{
bool deniesAccess(int kioError)
{
    switch (kioError) {
    case KIO::ERR_ACCESS_DENIED:
    case KIO::ERR_WRITE_ACCESS_DENIED:
    case KIO::ERR_CANNOT_OPEN_FOR_WRITING:
    case KIO::ERR_CANNOT_MKDIR:
    case KIO::ERR_CANNOT_DELETE:
    case KIO::ERR_CANNOT_RENAME:
    case KIO::ERR_CANNOT_CHMOD:
        return true;
    default:
        return false;
    }
}

bool needsAdministrator(OperationRecord::Kind kind, const QList<QUrl> &sources, const QUrl &destination, const WritableFunction &writable)
{
    const auto canWrite = [&writable](const QString &folder) {
        const QString existing = existingFolder(folder);
        return writable ? writable(existing) : QFileInfo(existing).isWritable();
    };
    if (kind != OperationRecord::Kind::Trash && kind != OperationRecord::Kind::Delete && destination.isLocalFile() && !canWrite(destination.toLocalFile())) {
        return true;
    }
    if (kind == OperationRecord::Kind::Move || kind == OperationRecord::Kind::Delete || kind == OperationRecord::Kind::Trash) {
        for (const QUrl &source : sources) {
            if (source.isLocalFile() && !canWrite(QFileInfo(source.toLocalFile()).absolutePath())) {
                return true;
            }
        }
    }
    return false;
}

std::optional<OperationRecord::Retry> asAdministrator(const OperationRecord::Retry &retry)
{
    // kio-admin deletes but has no trash of its own.
    if (retry.kind == OperationRecord::Kind::Trash || retry.sources.isEmpty()) {
        return std::nullopt;
    }
    OperationRecord::Retry admin{retry.kind, {}, {}, {}};
    for (const QUrl &source : retry.sources) {
        if (!source.isLocalFile()) {
            return std::nullopt;
        }
        admin.sources.append(AdminMode::toAdmin(source));
    }
    if (retry.destination.isValid() && !retry.destination.isEmpty()) {
        if (!retry.destination.isLocalFile()) {
            return std::nullopt;
        }
        admin.destination = AdminMode::toAdmin(retry.destination);
    }
    for (const QUrl &done : retry.transferred) {
        admin.transferred.append(done.isLocalFile() ? AdminMode::toAdmin(done) : done);
    }
    return admin;
}

bool FingerprintStatus::usable() const
{
    return reader == Reader::Present && enrolledFingers > 0 && polkitUsesFingerprint;
}

QStringList pamDirectories()
{
    return {u"/etc/pam.d"_s, u"/usr/lib/pam.d"_s, u"/usr/etc/pam.d"_s};
}

bool pamServiceUsesFingerprint(const QString &service, const QStringList &directories)
{
    QSet<QString> visited;
    return usesFingerprint(service, directories, visited);
}

QString hintText(const FingerprintStatus &status)
{
    if (status.usable()) {
        return i18nc("@info", "Plasma asks you to authenticate: touch the fingerprint reader, or enter your password.");
    }
    if (status.reader == FingerprintStatus::Reader::Present && status.enrolledFingers == 0) {
        return i18nc("@info", "Plasma asks for your password. Enroll a finger in System Settings › Users to use your fingerprint instead.");
    }
    if (status.reader == FingerprintStatus::Reader::Present && status.enrolledFingers > 0) {
        return i18nc("@info", "Plasma asks for your password, because the system doesn't accept fingerprints for administrator actions.");
    }
    return i18nc("@info", "Plasma asks for your password.");
}

QString statusText(const FingerprintStatus &status)
{
    switch (status.reader) {
    case FingerprintStatus::Reader::Unknown:
        return i18nc("@info", "Reading the fingerprint reader…");
    case FingerprintStatus::Reader::NoService:
        return i18nc("@info", "Fingerprints aren't available: fprintd isn't installed or running.");
    case FingerprintStatus::Reader::NoReader:
        return i18nc("@info", "No fingerprint reader was found.");
    case FingerprintStatus::Reader::Present:
        break;
    }
    if (status.enrolledFingers < 0) {
        return i18nc("@info", "A fingerprint reader was found, but its enrolled fingers couldn't be read.");
    }
    if (status.enrolledFingers == 0) {
        return i18nc("@info", "A fingerprint reader was found, but no finger is enrolled. Set one up to authenticate with it.");
    }
    if (!status.polkitUsesFingerprint) {
        return i18ncp("@info",
                      "%1 finger is enrolled, but the system's PAM configuration doesn't use fingerprints for administrator actions.",
                      "%1 fingers are enrolled, but the system's PAM configuration doesn't use fingerprints for administrator actions.",
                      status.enrolledFingers);
    }
    return i18ncp("@info",
                  "%1 finger is enrolled, and administrator actions accept it.",
                  "%1 fingers are enrolled, and administrator actions accept them.",
                  status.enrolledFingers);
}

QStringList fingerprintSetupCommand()
{
    return {u"systemsettings"_s, u"kcm_users"_s};
}

FingerprintReader::FingerprintReader(QObject *parent)
    : QObject(parent)
{
}

FingerprintStatus FingerprintReader::status() const
{
    return m_status;
}

void FingerprintReader::read()
{
    m_status = FingerprintStatus();
    m_status.polkitUsesFingerprint = pamServiceUsesFingerprint(u"polkit-1"_s);
    QDBusConnection bus = QDBusConnection::systemBus();
    if (!bus.isConnected()) {
        m_status.reader = FingerprintStatus::Reader::NoService;
        finish();
        return;
    }
    const QDBusMessage manager = QDBusMessage::createMethodCall(QString(fprintService),
                                                                u"/net/reactivated/Fprint/Manager"_s,
                                                                u"net.reactivated.Fprint.Manager"_s,
                                                                u"GetDefaultDevice"_s);
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(manager, 5000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, bus](QDBusPendingCallWatcher *call) mutable {
        call->deleteLater();
        const QDBusPendingReply<QDBusObjectPath> device = *call;
        if (device.isError()) {
            const QString error = device.error().name();
            m_status.reader =
                error == u"net.reactivated.Fprint.Error.NoSuchDevice"_s ? FingerprintStatus::Reader::NoReader : FingerprintStatus::Reader::NoService;
            finish();
            return;
        }
        m_status.reader = FingerprintStatus::Reader::Present;
        QDBusMessage list =
            QDBusMessage::createMethodCall(QString(fprintService), device.value().path(), u"net.reactivated.Fprint.Device"_s, u"ListEnrolledFingers"_s);
        list << KUser().loginName();
        auto *fingers = new QDBusPendingCallWatcher(bus.asyncCall(list, 5000), this);
        connect(fingers, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
            call->deleteLater();
            const QDBusPendingReply<QStringList> enrolled = *call;
            if (enrolled.isError()) {
                m_status.enrolledFingers = enrolled.error().name() == u"net.reactivated.Fprint.Error.NoEnrolledPrints"_s ? 0 : -1;
            } else {
                m_status.enrolledFingers = int(enrolled.value().size());
            }
            finish();
        });
    });
}

void FingerprintReader::finish()
{
    Q_EMIT finished(m_status);
}
}
