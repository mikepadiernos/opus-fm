// SPDX-License-Identifier: GPL-3.0-or-later

#include "activitylock.h"

#include <QDBusConnection>
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

/// Stands in for the lock service.
class FakeLockService : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.mikepadiernos.PlasmaWorkspaces")

public:
    QStringList lockedNow;
    int asked = 0;
    int lockCurrentCalls = 0;

public Q_SLOTS:
    Q_SCRIPTABLE QStringList LockedActivities()
    {
        ++asked;
        return lockedNow;
    }
    Q_SCRIPTABLE bool LockCurrent()
    {
        ++lockCurrentCalls;
        return true;
    }

Q_SIGNALS:
    Q_SCRIPTABLE void LockedActivitiesChanged(const QStringList &activities);
};

class ActivityLockTest : public QObject
{
    Q_OBJECT

private:
    FakeLockService m_service;

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QDBusConnection bus = QDBusConnection::sessionBus();
        if (!bus.isConnected()) {
            QSKIP("There is no session bus");
        }
        if (!bus.registerService(ActivityLock::serviceName())) {
            QSKIP("The real lock service is running");
        }
        QVERIFY(bus.registerObject(QStringLiteral("/Workspaces"), &m_service, QDBusConnection::ExportScriptableContents));
    }

    void init()
    {
        m_service.asked = 0;
        m_service.lockedNow.clear();
    }

    void reportsOnlyNewlyLockedActivities()
    {
        m_service.lockedNow = {QStringLiteral("a"), QStringLiteral("b")};
        ActivityLock lock;
        QSignalSpy locked(&lock, &ActivityLock::locked);
        QTRY_COMPARE(m_service.asked, 1);
        QTest::qWait(50);

        Q_EMIT m_service.LockedActivitiesChanged({QStringLiteral("a")});
        QTest::qWait(50);
        QCOMPARE(locked.count(), 0);

        Q_EMIT m_service.LockedActivitiesChanged({QStringLiteral("a"), QStringLiteral("b")});
        QTRY_COMPARE(locked.count(), 1);
    }

    void locksTheCurrentActivity()
    {
        ActivityLock::lockCurrent();
        QTRY_COMPARE(m_service.lockCurrentCalls, 1);
    }

    void knowsWhetherTheServiceIsInstalled()
    {
        const QString services = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/dbus-1/services/");
        QVERIFY(QDir().mkpath(services));
        QFile file(services + ActivityLock::serviceName() + QStringLiteral(".service"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();
        QVERIFY(ActivityLock::isInstalled());
        QVERIFY(file.remove());
    }
};

QTEST_MAIN(ActivityLockTest)

#include "activitylocktest.moc"
