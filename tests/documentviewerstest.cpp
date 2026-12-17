// SPDX-License-Identifier: GPL-3.0-or-later

#include "documentviewers.h"

#include <QSet>
#include <QStandardPaths>
#include <QTest>
#include <QUrl>

using DocumentViewers::Document;
using DocumentViewers::Viewer;

namespace
{
DocumentViewers::Finder installed(const QSet<Viewer> &viewers)
{
    return [viewers](Viewer viewer) {
        return viewers.contains(viewer) ? QStringLiteral("/usr/bin/") + DocumentViewers::executable(viewer) : QString();
    };
}

Document pdf(const QString &path)
{
    return {QUrl::fromLocalFile(path), QStringLiteral("application/pdf")};
}

const QString Pdf = QStringLiteral("application/pdf");
const QString Epub = QStringLiteral("application/epub+zip");
const QString Chm = QStringLiteral("application/vnd.ms-htmlhelp");
const QString RarComic = QStringLiteral("application/vnd.comicbook-rar");
}

/// Stands in for Okular's part, whose scriptable currentPage() slot returns a 1-based page or 0.
class FakeOkularPart : public QObject
{
    Q_OBJECT

public:
    uint page = 0;

public Q_SLOTS:
    uint currentPage()
    {
        return page;
    }
};

class FakeIntPagePart : public QObject
{
    Q_OBJECT

public:
    int page = 0;

public Q_SLOTS:
    int currentPage()
    {
        return page;
    }
};

class FakeTextPagePart : public QObject
{
    Q_OBJECT

public Q_SLOTS:
    QString currentPage()
    {
        return QStringLiteral("7");
    }
};

class DocumentViewersTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void supportsFormats()
    {
        QVERIFY(DocumentViewers::supports(Viewer::Okular, Pdf));
        QVERIFY(DocumentViewers::supports(Viewer::Lektra, Pdf));
        QVERIFY(DocumentViewers::supports(Viewer::Okular, Epub));
        QVERIFY(DocumentViewers::supports(Viewer::Lektra, Epub));
        QVERIFY(DocumentViewers::supports(Viewer::Okular, Chm));
        QVERIFY(!DocumentViewers::supports(Viewer::Lektra, Chm));
        QVERIFY(DocumentViewers::supports(Viewer::Okular, RarComic));
        QVERIFY(!DocumentViewers::supports(Viewer::Lektra, RarComic));
        // Aliases resolve to the listed names.
        QVERIFY(DocumentViewers::supports(Viewer::Lektra, QStringLiteral("application/x-cbz")));
        QVERIFY(!DocumentViewers::isSupported(QStringLiteral("text/plain")));
        QVERIFY(!DocumentViewers::isSupported(QStringLiteral("application/vnd.oasis.opendocument.text")));
        QVERIFY(!DocumentViewers::isSupported(QString()));
        QVERIFY(DocumentViewers::showsSideBySide(Viewer::Lektra));
        QVERIFY(!DocumentViewers::showsSideBySide(Viewer::Okular));
    }

    void candidatesFollowPreference()
    {
        QCOMPARE(DocumentViewers::candidates({Pdf}, 1), (QList<Viewer>{Viewer::Okular, Viewer::Lektra}));
        QCOMPARE(DocumentViewers::candidates({Pdf, Pdf}, 2), (QList<Viewer>{Viewer::Lektra, Viewer::Okular}));
        QCOMPARE(DocumentViewers::candidates({Pdf, Chm}, 2), QList<Viewer>{Viewer::Okular});
        QVERIFY(DocumentViewers::candidates({}, 1).isEmpty());
    }

    void argumentsUsePageAndSplit()
    {
        QCOMPARE(DocumentViewers::arguments(Viewer::Okular, {QStringLiteral("/tmp/a.pdf")}, 12),
                 (QStringList{QStringLiteral("--page"), QStringLiteral("12"), QStringLiteral("/tmp/a.pdf")}));
        QCOMPARE(DocumentViewers::arguments(Viewer::Lektra, {QStringLiteral("/tmp/a.pdf")}, 3),
                 (QStringList{QStringLiteral("--page"), QStringLiteral("3"), QStringLiteral("/tmp/a.pdf")}));
        QCOMPARE(DocumentViewers::arguments(Viewer::Okular, {QStringLiteral("/tmp/a.pdf")}, 0), QStringList{QStringLiteral("/tmp/a.pdf")});
        QCOMPARE(DocumentViewers::arguments(Viewer::Okular, {QStringLiteral("/tmp/a.pdf")}, -1), QStringList{QStringLiteral("/tmp/a.pdf")});
        QCOMPARE(DocumentViewers::arguments(Viewer::Lektra, {QStringLiteral("/tmp/a.pdf"), QStringLiteral("/tmp/b.pdf")}),
                 (QStringList{QStringLiteral("--vsplit"), QStringLiteral("--sync-views"), QStringLiteral("/tmp/a.pdf"), QStringLiteral("/tmp/b.pdf")}));
        QCOMPARE(DocumentViewers::arguments(Viewer::Okular, {QStringLiteral("/tmp/a.pdf"), QStringLiteral("/tmp/b.pdf")}),
                 (QStringList{QStringLiteral("/tmp/a.pdf"), QStringLiteral("/tmp/b.pdf")}));
        // Paths are passed as they are, without shell quoting, and cleaned.
        QCOMPARE(DocumentViewers::arguments(Viewer::Okular, {QStringLiteral("/tmp/x/../-a b;$(rm).pdf")}), QStringList{QStringLiteral("/tmp/-a b;$(rm).pdf")});
    }

    void prepareOneDocument()
    {
        QString error;
        auto launch = DocumentViewers::prepare({pdf(QStringLiteral("/tmp/a.pdf"))}, 5, &error, installed({Viewer::Okular, Viewer::Lektra}));
        QVERIFY(launch);
        QVERIFY(error.isEmpty());
        QCOMPARE(launch->viewer, Viewer::Okular);
        QCOMPARE(launch->executable, QStringLiteral("/usr/bin/okular"));
        QCOMPARE(launch->arguments, (QStringList{QStringLiteral("--page"), QStringLiteral("5"), QStringLiteral("/tmp/a.pdf")}));

        launch = DocumentViewers::prepare({pdf(QStringLiteral("/tmp/a.pdf"))}, 0, &error, installed({Viewer::Lektra}));
        QVERIFY(launch);
        QCOMPARE(launch->viewer, Viewer::Lektra);
        QCOMPARE(launch->arguments, QStringList{QStringLiteral("/tmp/a.pdf")});
    }

    void prepareTwoDocuments()
    {
        QString error;
        const QList<Document> documents{pdf(QStringLiteral("/tmp/a.pdf")), pdf(QStringLiteral("/tmp/b.pdf"))};
        auto launch = DocumentViewers::prepare(documents, 9, &error, installed({Viewer::Okular, Viewer::Lektra}));
        QVERIFY(launch);
        QCOMPARE(launch->viewer, Viewer::Lektra);
        // The page belongs to one previewed document, so it isn't applied to a pair.
        QCOMPARE(launch->arguments,
                 (QStringList{QStringLiteral("--vsplit"), QStringLiteral("--sync-views"), QStringLiteral("/tmp/a.pdf"), QStringLiteral("/tmp/b.pdf")}));

        launch = DocumentViewers::prepare(documents, 0, &error, installed({Viewer::Okular}));
        QVERIFY(launch);
        QCOMPARE(launch->viewer, Viewer::Okular);
        QCOMPARE(launch->arguments, (QStringList{QStringLiteral("/tmp/a.pdf"), QStringLiteral("/tmp/b.pdf")}));

        // Only Okular opens help files, so it is chosen even though Lektra is installed.
        launch = DocumentViewers::prepare({pdf(QStringLiteral("/tmp/a.pdf")), {QUrl::fromLocalFile(QStringLiteral("/tmp/b.chm")), Chm}},
                                          0,
                                          &error,
                                          installed({Viewer::Okular, Viewer::Lektra}));
        QVERIFY(launch);
        QCOMPARE(launch->viewer, Viewer::Okular);
    }

    void prepareReportsProblems()
    {
        const auto all = installed({Viewer::Okular, Viewer::Lektra});
        QString error;
        QVERIFY(!DocumentViewers::prepare({}, 0, &error, all));
        QVERIFY(error.contains(QLatin1String("one or two")));

        error.clear();
        QVERIFY(!DocumentViewers::prepare({pdf(QStringLiteral("/a")), pdf(QStringLiteral("/b")), pdf(QStringLiteral("/c"))}, 0, &error, all));
        QVERIFY(error.contains(QLatin1String("one or two")));

        error.clear();
        QVERIFY(!DocumentViewers::prepare({{QUrl(QStringLiteral("sftp://host/report.pdf")), Pdf}}, 2, &error, all));
        QVERIFY(error.contains(QLatin1String("report.pdf")));
        QVERIFY(error.contains(QLatin1String("not on this computer")));

        error.clear();
        QVERIFY(!DocumentViewers::prepare({{QUrl::fromLocalFile(QStringLiteral("/tmp/notes.txt")), QStringLiteral("text/plain")}}, 0, &error, all));
        QVERIFY(error.contains(QLatin1String("notes.txt")));

        error.clear();
        QVERIFY(
            !DocumentViewers::prepare({pdf(QStringLiteral("/tmp/a.pdf")), {QUrl::fromLocalFile(QStringLiteral("/tmp/b.txt")), QStringLiteral("text/plain")}},
                                      0,
                                      &error,
                                      all));
        QVERIFY(error.contains(QLatin1String("a.pdf")));
        QVERIFY(error.contains(QLatin1String("b.txt")));

        error.clear();
        QVERIFY(!DocumentViewers::prepare({pdf(QStringLiteral("/tmp/a.pdf"))}, 0, &error, installed({})));
        QVERIFY(error.contains(QLatin1String("Okular or Lektra")));

        // A help file names only the viewer that opens it.
        error.clear();
        QVERIFY(!DocumentViewers::prepare({{QUrl::fromLocalFile(QStringLiteral("/tmp/b.chm")), Chm}}, 0, &error, installed({Viewer::Lektra})));
        QVERIFY(error.contains(QLatin1String("Okular")));
        QVERIFY(!error.contains(QLatin1String("Lektra")));

        error.clear();
        QVERIFY(!DocumentViewers::prepare({pdf(QStringLiteral("/tmp/a.pdf")), pdf(QStringLiteral("/tmp/b.pdf"))}, 0, &error, {}));
        QVERIFY(error.contains(QLatin1String("side by side")));
    }

    void currentPageReadsScriptableSlot()
    {
        QCOMPARE(DocumentViewers::currentPage(nullptr), 0);
        QObject plain;
        QCOMPARE(DocumentViewers::currentPage(&plain), 0);

        FakeOkularPart okular;
        QCOMPARE(DocumentViewers::currentPage(&okular), 0);
        okular.page = 14;
        QCOMPARE(DocumentViewers::currentPage(&okular), 14);
        okular.page = std::numeric_limits<uint>::max();
        QCOMPARE(DocumentViewers::currentPage(&okular), 0);

        FakeIntPagePart intPart;
        intPart.page = 3;
        QCOMPARE(DocumentViewers::currentPage(&intPart), 3);
        intPart.page = -2;
        QCOMPARE(DocumentViewers::currentPage(&intPart), 0);

        // A slot of another type isn't a page the part reports.
        FakeTextPagePart textPart;
        QCOMPARE(DocumentViewers::currentPage(&textPart), 0);
    }
};

QTEST_GUILESS_MAIN(DocumentViewersTest)
#include "documentviewerstest.moc"
