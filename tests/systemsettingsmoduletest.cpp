// SPDX-License-Identifier: GPL-3.0-or-later

#include "systemsettingsmodule.h"

#include <QDir>
#include <QFile>
#include <QObject>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

class SystemSettingsModuleTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_bin.isValid());
        m_path = qgetenv("PATH");
        m_record = m_bin.filePath(QStringLiteral("launched"));
    }

    void cleanup()
    {
        qputenv("PATH", m_path);
        QFile::remove(m_record);
        QFile::remove(m_bin.filePath(QStringLiteral("kcmshell6")));
        QFile::remove(m_bin.filePath(QStringLiteral("systemsettings")));
    }

    void reportsMissingModules()
    {
        QVERIFY(!SystemSettingsModule::isInstalled(QStringLiteral("kcm_opusfm_does_not_exist")));
    }

    void opensModulesInKcmshell()
    {
        writeLauncher(QStringLiteral("kcmshell6"));
        writeLauncher(QStringLiteral("systemsettings"));
        useOnlyTheFakeLaunchers();
        QCOMPARE(SystemSettingsModule::open(QStringLiteral("kcm_filetypes"), QStringLiteral("page")), QString());
        QTRY_COMPARE(launched(), (QStringList{QStringLiteral("kcmshell6"), QStringLiteral("kcm_filetypes"), QStringLiteral("--args"), QStringLiteral("page")}));
    }

    void fallsBackToSystemSettings()
    {
        writeLauncher(QStringLiteral("systemsettings"));
        useOnlyTheFakeLaunchers();
        QCOMPARE(SystemSettingsModule::open(QStringLiteral("kcm_baloofile")), QString());
        QTRY_COMPARE(launched(), (QStringList{QStringLiteral("systemsettings"), QStringLiteral("kcm_baloofile")}));
    }

    void reportsMissingLaunchers()
    {
        useOnlyTheFakeLaunchers();
        QVERIFY(!SystemSettingsModule::open(QStringLiteral("kcm_baloofile")).isEmpty());
    }

private:
    void writeLauncher(const QString &name)
    {
        QFile file(m_bin.filePath(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("#!/bin/sh\n{ echo " + name.toUtf8() + "; printf '%s\\n' \"$@\"; } > '" + QFile::encodeName(m_record) + "'\n");
        file.close();
        QVERIFY(file.setPermissions(file.permissions() | QFileDevice::ExeOwner));
    }

    void useOnlyTheFakeLaunchers()
    {
        // The fake launchers use only shell built-ins, so nothing else needs to be on PATH.
        qputenv("PATH", QFile::encodeName(m_bin.path()));
    }

    QStringList launched() const
    {
        QFile file(m_record);
        return file.open(QIODevice::ReadOnly) ? QString::fromLocal8Bit(file.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts) : QStringList();
    }

    QTemporaryDir m_bin;
    QByteArray m_path;
    QString m_record;
};

QTEST_GUILESS_MAIN(SystemSettingsModuleTest)

#include "systemsettingsmoduletest.moc"
