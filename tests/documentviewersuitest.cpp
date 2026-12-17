// SPDX-License-Identifier: GPL-3.0-or-later

#include "folderview.h"
#include "mainwindow.h"
#include "pane.h"
#include "previewpanel.h"

#include <KActionCollection>

#include <QAction>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

using DocumentViewers::Viewer;

class DocumentViewersUiTest : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_root;
    QTemporaryDir m_bin;

    QString path(const QString &name) const
    {
        return QDir(m_root.path()).filePath(name);
    }

    QUrl url(const QString &name) const
    {
        return QUrl::fromLocalFile(path(name));
    }

    QString output(Viewer viewer) const
    {
        return QDir(m_bin.path()).filePath(DocumentViewers::executable(viewer) + QStringLiteral(".args"));
    }

    /// A stand-in viewer that records each argument it receives on its own line.
    QString fakeViewer(Viewer viewer) const
    {
        return QDir(m_bin.path()).filePath(DocumentViewers::executable(viewer));
    }

    /// The arguments the stand-in viewer last received, once it has run.
    QStringList receivedArguments(Viewer viewer) const
    {
        QFile file(output(viewer));
        if (!file.open(QIODevice::ReadOnly)) {
            return {};
        }
        QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
        if (!lines.isEmpty() && lines.last().isEmpty()) {
            lines.removeLast();
        }
        return lines;
    }

    DocumentViewers::Finder installed(const QSet<Viewer> &viewers) const
    {
        return [this, viewers](Viewer viewer) {
            return viewers.contains(viewer) ? fakeViewer(viewer) : QString();
        };
    }

    static void writeFile(const QString &fileName, const QByteArray &bytes)
    {
        QFile file(fileName);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(bytes);
    }

    void showFolder(MainWindow &window)
    {
        window.openUrls({QUrl::fromLocalFile(m_root.path())});
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        FolderView *view = window.activePane()->view();
        QTRY_VERIFY_WITH_TIMEOUT(!view->isLoading(), 10000);
        QTRY_COMPARE(view->itemCount(), 4);
    }

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(m_root.isValid());
        QVERIFY(m_bin.isValid());
        const QByteArray pdf = "%PDF-1.4\n%%EOF\n";
        writeFile(path(QStringLiteral("alpha.pdf")), pdf);
        writeFile(path(QStringLiteral("beta.pdf")), pdf);
        // Shell syntax in a name stays part of the one path argument.
        writeFile(path(QStringLiteral("draft 'v2' $(x); 1.pdf")), pdf);
        writeFile(path(QStringLiteral("notes.txt")), "notes");
        for (const Viewer viewer : {Viewer::Okular, Viewer::Lektra}) {
            const QString script =
                QStringLiteral("#!/bin/sh\nfor argument in \"$@\"; do printf '%s\\n' \"$argument\"; done > '%1.part'\nmv '%1.part' '%1'\n").arg(output(viewer));
            writeFile(fakeViewer(viewer), script.toUtf8());
            QVERIFY(QFile::setPermissions(fakeViewer(viewer), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        }
    }

    void init()
    {
        QFile::remove(output(Viewer::Okular));
        QFile::remove(output(Viewer::Lektra));
    }

    void compareDocumentsOpensPairSideBySide()
    {
        MainWindow window;
        window.setDocumentViewerFinder(installed({Viewer::Okular, Viewer::Lektra}));
        showFolder(window);
        FolderView *view = window.activePane()->view();
        QAction *action = window.actionCollection()->action(QStringLiteral("compare_documents"));
        QVERIFY(action);

        view->selectUrls({url(QStringLiteral("alpha.pdf"))});
        QTRY_VERIFY(!action->isEnabled());
        view->selectUrls({url(QStringLiteral("alpha.pdf")), url(QStringLiteral("notes.txt"))});
        QTRY_VERIFY(!action->isEnabled());

        view->selectUrls({url(QStringLiteral("alpha.pdf")), url(QStringLiteral("draft 'v2' $(x); 1.pdf"))});
        QTRY_VERIFY(action->isEnabled());
        action->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(output(Viewer::Lektra)), 10000);
        const QStringList received = receivedArguments(Viewer::Lektra);
        QCOMPARE(received.mid(0, 2), (QStringList{QStringLiteral("--vsplit"), QStringLiteral("--sync-views")}));
        QCOMPARE(QSet<QString>(received.cbegin() + 2, received.cend()),
                 (QSet<QString>{path(QStringLiteral("alpha.pdf")), path(QStringLiteral("draft 'v2' $(x); 1.pdf"))}));
        QVERIFY(!QFile::exists(output(Viewer::Okular)));
    }

    void compareDocumentsFallsBackToOkular()
    {
        MainWindow window;
        window.setDocumentViewerFinder(installed({Viewer::Okular}));
        showFolder(window);
        window.activePane()->view()->selectUrls({url(QStringLiteral("alpha.pdf")), url(QStringLiteral("beta.pdf"))});
        QAction *action = window.actionCollection()->action(QStringLiteral("compare_documents"));
        QTRY_VERIFY(action->isEnabled());
        action->trigger();
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(output(Viewer::Okular)), 10000);
        const QStringList received = receivedArguments(Viewer::Okular);
        QCOMPARE(QSet<QString>(received.cbegin(), received.cend()), (QSet<QString>{path(QStringLiteral("alpha.pdf")), path(QStringLiteral("beta.pdf"))}));
    }

    void openInDocumentViewerPassesPage()
    {
        MainWindow window;
        window.setDocumentViewerFinder(installed({Viewer::Okular, Viewer::Lektra}));
        window.openInDocumentViewer({KFileItem(url(QStringLiteral("alpha.pdf")))}, 7);
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(output(Viewer::Okular)), 10000);
        QCOMPARE(receivedArguments(Viewer::Okular), (QStringList{QStringLiteral("--page"), QStringLiteral("7"), path(QStringLiteral("alpha.pdf"))}));

        QFile::remove(output(Viewer::Okular));
        window.openInDocumentViewer({KFileItem(url(QStringLiteral("alpha.pdf")))}, 0);
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(output(Viewer::Okular)), 10000);
        QCOMPARE(receivedArguments(Viewer::Okular), QStringList{path(QStringLiteral("alpha.pdf"))});
    }

    void openInDocumentViewerReportsProblems()
    {
        MainWindow window;
        window.setDocumentViewerFinder(installed({}));
        window.openInDocumentViewer({KFileItem(url(QStringLiteral("alpha.pdf")))}, 3);
        QVERIFY(window.statusBar()->currentMessage().contains(QLatin1String("Install Okular or Lektra")));

        window.setDocumentViewerFinder(installed({Viewer::Okular}));
        window.openInDocumentViewer({KFileItem(QUrl(QStringLiteral("sftp://example.invalid/report.pdf")), QStringLiteral("application/pdf"), 0)}, 3);
        QVERIFY(window.statusBar()->currentMessage().contains(QLatin1String("not on this computer")));

        window.openInDocumentViewer({KFileItem(url(QStringLiteral("notes.txt")))});
        QVERIFY(window.statusBar()->currentMessage().contains(QLatin1String("notes.txt")));

        window.setDocumentViewerFinder([this](Viewer) {
            return QDir(m_bin.path()).filePath(QStringLiteral("missing-viewer"));
        });
        window.openInDocumentViewer({KFileItem(url(QStringLiteral("alpha.pdf")))});
        QTRY_VERIFY_WITH_TIMEOUT(window.statusBar()->currentMessage().contains(QLatin1String("Could not start Okular")), 10000);
        QVERIFY(!QFile::exists(output(Viewer::Okular)));
    }

    void previewHidesViewerButtonForOtherFiles()
    {
        PreviewPanel panel;
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        auto *button = panel.findChild<QToolButton *>(QStringLiteral("previewOpenInViewer"));
        QVERIFY(button);
        QVERIFY(button->isHidden());
        panel.setItems({KFileItem(url(QStringLiteral("notes.txt")))});
        QTRY_VERIFY(!panel.isBusy());
        QVERIFY(button->isHidden());
        panel.clear();
        QVERIFY(button->isHidden());
    }
};

QTEST_MAIN(DocumentViewersUiTest)
#include "documentviewersuitest.moc"
