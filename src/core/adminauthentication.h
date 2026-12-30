// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "operationhistory.h"

#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>
#include <optional>

/**
 * Administrator actions through Polkit (M41). Plasma Opus never runs sudo or
 * asks for a password: kio-admin's admin: worker asks Polkit, whose Plasma
 * agent authenticates with the password or, when the system's PAM
 * configuration uses fprintd, a fingerprint enrolled in System Settings ›
 * Users. This reads whether a fingerprint can be used, so Plasma Opus can
 * say so before an action, and decides when a failed operation is worth
 * retrying as an administrator.
 */
namespace AdminAuthentication
{
/// Whether a KIO error means that the user isn't allowed to change something.
bool deniesAccess(int kioError);

/// Whether the user may create and remove items in a local folder.
using WritableFunction = std::function<bool(const QString &folder)>;

/**
 * Whether a failed operation of @p kind needed rights the user doesn't have:
 * its destination folder, or for moves and deletions a source's folder, is a
 * local folder the user can't write to.
 * @param writable checks a folder; by default its permissions are read
 */
bool needsAdministrator(OperationRecord::Kind kind, const QList<QUrl> &sources, const QUrl &destination, const WritableFunction &writable = {});

/**
 * @p retry run through the admin: worker, or nullopt when it can't be: when
 * an address isn't local, or for trashing, which kio-admin doesn't offer.
 */
std::optional<OperationRecord::Retry> asAdministrator(const OperationRecord::Retry &retry);

struct FingerprintStatus {
    enum class Reader {
        /// Not read yet.
        Unknown,
        /// fprintd isn't installed or running.
        NoService,
        NoReader,
        Present,
    };
    Reader reader = Reader::Unknown;
    /// The fingers enrolled for this user, or -1 when they couldn't be read.
    int enrolledFingers = -1;
    /// Whether Polkit's PAM service authenticates with pam_fprintd.
    bool polkitUsesFingerprint = false;

    /// Whether Polkit's agent will accept a fingerprint.
    bool usable() const;
    bool operator==(const FingerprintStatus &other) const = default;
};

/// The folders PAM reads services from, in order.
QStringList pamDirectories();
/**
 * Whether the PAM service @p service authenticates with pam_fprintd, also
 * through the services it includes or stacks.
 */
bool pamServiceUsesFingerprint(const QString &service, const QStringList &directories = pamDirectories());

/// A sentence saying how Plasma will ask to authenticate, for prompts.
QString hintText(const FingerprintStatus &status);
/// A sentence describing @p status for Preferences.
QString statusText(const FingerprintStatus &status);

/// The program and arguments that open Plasma's fingerprint setup.
QStringList fingerprintSetupCommand();

/// Reads the fingerprint status from fprintd on the system bus, without blocking.
class FingerprintReader : public QObject
{
    Q_OBJECT

public:
    explicit FingerprintReader(QObject *parent = nullptr);
    /// Reads the status again; finished() reports it.
    void read();
    FingerprintStatus status() const;

Q_SIGNALS:
    void finished(const AdminAuthentication::FingerprintStatus &status);

private:
    void finish();

    FingerprintStatus m_status;
};
}
