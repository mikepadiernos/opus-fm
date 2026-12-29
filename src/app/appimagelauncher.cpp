// SPDX-License-Identifier: GPL-3.0-or-later

#include "appimagelauncher.h"

#include "appimageintegrator.h"
#include "appimagemanager.h"
#include "packagetools.h"
#include "settings.h"

#include <KLocalizedString>
#include <KMessageBox>

#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMimeDatabase>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

AppImageLauncher::AppImageLauncher(PackageTools *tools, AppPackages::Locations locations, QObject *parent)
    : QObject(parent)
    , m_tools(tools ? tools : new SystemPackageTools(this))
    , m_locations(std::move(locations))
    , m_integrator(new AppImageIntegrator(m_tools, m_locations, this))
{
}

AppImageLauncher::~AppImageLauncher() = default;

bool AppImageLauncher::handles(const QString &path, const QString &mimeType)
{
    if (!Settings::appImageActions() || path.isEmpty() || !QFileInfo(path).isFile()) {
        return false;
    }
    const QMimeType type = mimeType.isEmpty() ? QMimeDatabase().mimeTypeForFile(path) : QMimeDatabase().mimeTypeForName(mimeType);
    return type.inherits(u"application/vnd.appimage"_s) || type.inherits(u"application/x-iso9660-appimage"_s);
}

void AppImageLauncher::setQuestion(Question question)
{
    m_question = std::move(question);
}

void AppImageLauncher::open(const QString &appImage, QWidget *window)
{
    m_window = window;
    m_appImage = QFileInfo(appImage).absoluteFilePath();
    const AppPackages::Package package = AppPackages::identify(m_appImage, QMimeDatabase().mimeTypeForFile(m_appImage).name(), m_locations);
    if (package.integrated) {
        run(m_appImage);
        return;
    }
    Choice choice = Choice::RunOnce;
    switch (Settings::appImageOpening()) {
    case Settings::EnumAppImageOpening::IntegrateAndRun:
        choice = Settings::appImageMenuIntegration() ? Choice::IntegrateAndRun : Choice::RunOnce;
        break;
    case Settings::EnumAppImageOpening::RunOnce:
        choice = Choice::RunOnce;
        break;
    default: {
        bool remember = false;
        choice = ask(package.name.isEmpty() ? QFileInfo(m_appImage).fileName() : package.name, &remember);
        if (remember && choice != Choice::Cancel) {
            Settings::setAppImageOpening(choice == Choice::IntegrateAndRun ? Settings::EnumAppImageOpening::IntegrateAndRun
                                                                           : Settings::EnumAppImageOpening::RunOnce);
            Settings::self()->save();
        }
        break;
    }
    }
    switch (choice) {
    case Choice::IntegrateAndRun:
        integrateAndRun();
        return;
    case Choice::RunOnce:
        run(m_appImage);
        return;
    case Choice::Cancel:
        break;
    }
    finish({}, {});
}

AppImageLauncher::Choice AppImageLauncher::ask(const QString &name, bool *remember)
{
    const bool integration = Settings::appImageMenuIntegration();
    const QString folder = AppImageManager::folder();
    if (m_question) {
        const Choice choice = m_question(name, folder, remember);
        return choice == Choice::IntegrateAndRun && !integration ? Choice::Cancel : choice;
    }
    QDialog dialog(m_window);
    dialog.setObjectName(u"appImageLaunchDialog"_s);
    dialog.setWindowTitle(i18nc("@title:window", "Open AppImage"));
    auto *layout = new QVBoxLayout(&dialog);
    auto *header = new QHBoxLayout;
    auto *icon = new QLabel(&dialog);
    icon->setPixmap(QIcon::fromTheme(u"application-x-executable"_s).pixmap(48, 48));
    header->addWidget(icon, 0, Qt::AlignTop);
    QString text = i18nc("@info %1 is an application name", "<b>%1</b> isn't in your application menu.", name.toHtmlEscaped());
    if (integration) {
        text += u"<p>"_s
            + (Settings::appImageMoveOnIntegrate()
                   ? i18nc("@info %1 is a folder",
                           "<b>Integrate and Run</b> moves it to %1 and adds it to the application menu, so you can find, update and remove it like "
                           "other applications.",
                           QDir::toNativeSeparators(folder).toHtmlEscaped())
                   : i18nc("@info",
                           "<b>Integrate and Run</b> adds it to the application menu where it is, so you can find, update and remove it like other "
                           "applications."))
            + u"</p>"_s;
    }
    text += u"<p>"_s + i18nc("@info", "<b>Run Once</b> starts it without changing anything else.") + u"</p><p>"_s
        + i18nc("@info", "Run AppImages only from sources you trust: they run with your permissions.") + u"</p>"_s;
    auto *label = new QLabel(text, &dialog);
    label->setObjectName(u"appImageLaunchText"_s);
    label->setWordWrap(true);
    label->setTextFormat(Qt::RichText);
    header->addWidget(label, 1);
    layout->addLayout(header);
    auto *rememberBox = new QCheckBox(i18nc("@option:check", "Do this for every AppImage that isn't in the menu"), &dialog);
    rememberBox->setObjectName(u"appImageRemember"_s);
    rememberBox->setToolTip(i18nc("@info:tooltip", "Change it later in Preferences › Applications › Packages"));
    layout->addWidget(rememberBox);
    auto *buttons = new QDialogButtonBox(&dialog);
    Choice choice = Choice::Cancel;
    if (integration) {
        QPushButton *integrate = buttons->addButton(i18nc("@action:button", "Integrate and Run"), QDialogButtonBox::AcceptRole);
        integrate->setObjectName(u"appImageIntegrate"_s);
        integrate->setIcon(QIcon::fromTheme(u"list-add"_s));
        integrate->setDefault(true);
        connect(integrate, &QPushButton::clicked, &dialog, [&dialog, &choice] {
            choice = Choice::IntegrateAndRun;
            dialog.accept();
        });
    }
    QPushButton *once = buttons->addButton(i18nc("@action:button", "Run Once"), QDialogButtonBox::AcceptRole);
    once->setObjectName(u"appImageRunOnce"_s);
    once->setIcon(QIcon::fromTheme(u"system-run"_s));
    once->setDefault(!integration);
    connect(once, &QPushButton::clicked, &dialog, [&dialog, &choice] {
        choice = Choice::RunOnce;
        dialog.accept();
    });
    buttons->addButton(QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted) {
        return Choice::Cancel;
    }
    *remember = rememberBox->isChecked();
    return choice;
}

void AppImageLauncher::integrateAndRun()
{
    QString path = m_appImage;
    if (Settings::appImageMoveOnIntegrate()) {
        const QString target = AppImageManager::integrationTarget(path, AppImageManager::folder());
        if (!target.isEmpty()) {
            if (const QString error = AppImageManager::move(path, target); !error.isEmpty()) {
                finish({}, error);
                return;
            }
            path = target;
        }
    }
    if (const QString error = AppImageManager::makeExecutable(path); !error.isEmpty()) {
        finish({}, error);
        return;
    }
    m_appImage = path;
    const bool read = Settings::appImageReadDetails() && AppPackages::appImageType(path) == 2;
    m_integrator->integrate(path, read, [this, path](const AppImageIntegrator::Result &result) {
        if (!result.error.isEmpty()) {
            finish({}, result.error);
            return;
        }
        run(path);
    });
}

void AppImageLauncher::run(const QString &path)
{
    if (const QString error = AppImageManager::makeExecutable(path); !error.isEmpty()) {
        finish({}, error);
        return;
    }
    m_tools->launch({path, {}}, this, [this, path](const QString &error) {
        finish(error.isEmpty() ? path : QString(), error);
    });
}

void AppImageLauncher::finish(const QString &path, const QString &error)
{
    if (!error.isEmpty() && m_window && !m_question) {
        KMessageBox::error(m_window, i18nc("@info %1 is a file, %2 an error", "Could not open %1:\n%2", QFileInfo(m_appImage).fileName(), error));
    }
    Q_EMIT finished(path, error);
    deleteLater();
}
