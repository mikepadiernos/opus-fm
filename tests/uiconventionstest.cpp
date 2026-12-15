// SPDX-License-Identifier: GPL-3.0-or-later

#include "uiconventions.h"
#include "informationpanel.h"
#include "previewpanel.h"
#include "searchpanel.h"
#include "tagpanel.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTest>
#include <QToolButton>

class UiConventionsTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void headingsUseTheBoldVariantOfTheirFont()
    {
        QLabel label;
        QFont font(QStringLiteral("Noto Sans"));
        font.setPointSizeF(11.5);
        font.setItalic(true);
        label.setFont(font);
        UiConventions::makeHeading(&label);
        QVERIFY(label.font().bold());
        QCOMPARE(label.font().pointSizeF(), 11.5);
        QCOMPARE(label.font().family(), font.family());
        QVERIFY(label.font().italic());
    }

    void panelHeaderButtonsAreFlatAndNamed()
    {
        QToolButton options;
        UiConventions::setupPanelOptionsButton(&options, QStringLiteral("Panel options"));
        QVERIFY(options.autoRaise());
        QCOMPARE(options.popupMode(), QToolButton::InstantPopup);
        QCOMPARE(options.toolTip(), QStringLiteral("Panel options"));
        QCOMPARE(options.accessibleName(), options.toolTip());

        QToolButton close;
        UiConventions::setupPanelCloseButton(&close, QStringLiteral("Hide panel"));
        QVERIFY(close.autoRaise());
        QCOMPARE(close.popupMode(), QToolButton::DelayedPopup);
        QCOMPARE(close.accessibleName(), QStringLiteral("Hide panel"));
    }

    void spacingFollowsKirigamiUnits()
    {
        QCOMPARE(UiConventions::SmallSpacing, 4);
        QCOMPARE(UiConventions::MediumSpacing, 6);
        QCOMPARE(UiConventions::LargeSpacing, 8);
        QCOMPARE(UiConventions::TinySpacing * 2, UiConventions::SmallSpacing);
        QCOMPARE(UiConventions::headerMargins().top(), 0);
        QCOMPARE(UiConventions::headerMargins().left(), UiConventions::panelMargins().left());
    }

    void panelsShareHeaderConventions()
    {
        PreviewPanel preview;
        SearchPanel search({});
        TagPanel tags;
        InformationPanel information;
        const QList<QWidget *> panels{&preview, &search, &tags, &information};
        const auto find = [&panels](const QString &name) -> QObject * {
            for (QWidget *panel : panels) {
                if (QObject *child = panel->findChild<QObject *>(name)) {
                    return child;
                }
            }
            return nullptr;
        };

        for (const QString &name : {QStringLiteral("previewTitle"), QStringLiteral("searchPanelTitle"), QStringLiteral("tagPanelTitle")}) {
            auto *title = qobject_cast<QLabel *>(find(name));
            QVERIFY2(title, qPrintable(name));
            QVERIFY2(title->font().bold(), qPrintable(name));
        }
        for (const QString &name : {QStringLiteral("previewPlacement"), QStringLiteral("tagPanelOptions"), QStringLiteral("informationPanelOptions")}) {
            auto *button = qobject_cast<QToolButton *>(find(name));
            QVERIFY2(button, qPrintable(name));
            QVERIFY2(button->autoRaise(), qPrintable(name));
            QCOMPARE(button->popupMode(), QToolButton::InstantPopup);
            QVERIFY2(!button->toolTip().isEmpty(), qPrintable(name));
            QCOMPARE(button->accessibleName(), button->toolTip());
        }
        for (const QString &name : {QStringLiteral("previewClose"), QStringLiteral("searchPanelClose")}) {
            auto *button = qobject_cast<QToolButton *>(find(name));
            QVERIFY2(button, qPrintable(name));
            QVERIFY2(button->autoRaise(), qPrintable(name));
            QVERIFY2(button->toolTip().startsWith(QLatin1String("Hide ")), qPrintable(button->toolTip()));
            QCOMPARE(button->accessibleName(), button->toolTip());
        }
    }

    void sourcesFollowConventions_data()
    {
        QTest::addColumn<QString>("path");
        const QDir dir(QStringLiteral(OPUSFM_SOURCE_DIR "/src/app"));
        const QStringList files = dir.entryList({QStringLiteral("*.cpp")}, QDir::Files, QDir::Name);
        QVERIFY(files.size() > 50);
        for (const QString &file : files) {
            QTest::newRow(qPrintable(file)) << dir.filePath(file);
        }
    }

    void sourcesFollowConventions()
    {
        QFETCH(QString, path);
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
        const QStringList lines = QString::fromUtf8(file.readAll()).split(u'\n');
        const QString name = QFileInfo(path).fileName();

        // Spacing comes from UiConventions; 0, 1 (a hairline) and -1 (keep) are allowed.
        static const QRegularExpression spacing(
            QStringLiteral("\\b(setContentsMargins|setSpacing|setHorizontalSpacing|setVerticalSpacing|addSpacing)\\("
                           "(.*[(,]\\s*)?([2-9]|\\d{2,})\\s*[,)]"));
        // Ellipses in user-visible text use the typographic character.
        static const QRegularExpression asciiEllipsis(QStringLiteral("[A-Za-z]\\.\\.\\.\""));
        // Colours come from the palette or the user; only neutral image backdrops are fixed.
        static const QRegularExpression literalColor(QStringLiteral("QColor\\((\\s*(\\d|0x)|\\s*\"#|\\s*QStringLiteral\\(\"#)"));
        static const QStringList fixedColorFiles{QStringLiteral("imagebackground.cpp")};

        QStringList problems;
        for (int i = 0; i < lines.size(); ++i) {
            const QString &line = lines.at(i);
            if (line.trimmed().startsWith(QLatin1String("//"))) {
                continue;
            }
            if (spacing.match(line).hasMatch()) {
                problems << QStringLiteral("%1:%2: literal spacing; use UiConventions").arg(name).arg(i + 1);
            }
            if (asciiEllipsis.match(line).hasMatch()) {
                problems << QStringLiteral("%1:%2: \"...\"; use \u2026").arg(name).arg(i + 1);
            }
            if (!fixedColorFiles.contains(name) && literalColor.match(line).hasMatch()) {
                problems << QStringLiteral("%1:%2: literal colour; use the palette").arg(name).arg(i + 1);
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join(u'\n')));
    }
};

QTEST_MAIN(UiConventionsTest)

#include "uiconventionstest.moc"
