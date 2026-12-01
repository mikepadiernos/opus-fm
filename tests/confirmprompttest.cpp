// SPDX-License-Identifier: GPL-3.0-or-later

#include "confirmprompt.h"

#include <KGuiItem>

#include <QApplication>
#include <QFile>
#include <QMessageBox>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <functional>

class ConfirmPromptTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void actionButtonIsNamedAndCancelIsDefault()
    {
        QString actionText;
        bool cancelDefault = false;
        Qt::TextFormat format = Qt::RichText;
        answerWhenShown(QMessageBox::No, [&](QMessageBox *box) {
            actionText = box->button(QMessageBox::Yes)->text();
            cancelDefault = box->defaultButton() == box->button(QMessageBox::No);
            format = box->textFormat();
        });
        QVERIFY(!ConfirmPrompt::ask(nullptr, QMessageBox::Warning, QStringLiteral("Title"), QStringLiteral("<b>a</b>"), KGuiItem(QStringLiteral("Remove"))));
        QCOMPARE(actionText.remove(QLatin1Char('&')), QStringLiteral("Remove"));
        QVERIFY(cancelDefault);
        QCOMPARE(format, Qt::PlainText);

        answerWhenShown(QMessageBox::Yes);
        QVERIFY(ConfirmPrompt::ask(nullptr, QMessageBox::Warning, QStringLiteral("Title"), QStringLiteral("Text"), KGuiItem(QStringLiteral("Remove"))));
    }

    void completingASavePathAsksBeforeReplacing()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        // A typed suffix was already confirmed by the file dialog.
        QString path = dir.filePath(QStringLiteral("map.HTM"));
        QVERIFY(ConfirmPrompt::completeSavePath(nullptr, path, QStringLiteral(".html"), {QStringLiteral(".htm")}));
        QCOMPARE(path, dir.filePath(QStringLiteral("map.HTM")));

        // A new completed name is used without asking.
        path = dir.filePath(QStringLiteral("backup"));
        QVERIFY(ConfirmPrompt::completeSavePath(nullptr, path, QStringLiteral(".tar.gz")));
        QCOMPARE(path, dir.filePath(QStringLiteral("backup.tar.gz")));

        // An existing completed name is kept unless the user replaces it.
        QFile existing(dir.filePath(QStringLiteral("backup.tar.gz")));
        QVERIFY(existing.open(QIODevice::WriteOnly));
        existing.close();
        QString shown;
        answerWhenShown(QMessageBox::No, [&shown](QMessageBox *box) {
            shown = box->text();
        });
        path = dir.filePath(QStringLiteral("backup"));
        QVERIFY(!ConfirmPrompt::completeSavePath(nullptr, path, QStringLiteral(".tar.gz")));
        QVERIFY(shown.contains(QStringLiteral("backup.tar.gz already exists")));

        answerWhenShown(QMessageBox::Yes);
        path = dir.filePath(QStringLiteral("backup"));
        QVERIFY(ConfirmPrompt::completeSavePath(nullptr, path, QStringLiteral(".tar.gz")));
        QCOMPARE(path, dir.filePath(QStringLiteral("backup.tar.gz")));
    }

private:
    static void answerWhenShown(QMessageBox::StandardButton button, const std::function<void(QMessageBox *)> &check = {})
    {
        auto *timer = new QTimer;
        timer->setInterval(20);
        QObject::connect(timer, &QTimer::timeout, [timer, button, check] {
            auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            if (!box) {
                return;
            }
            timer->stop();
            timer->deleteLater();
            if (check) {
                check(box);
            }
            box->button(button)->click();
        });
        timer->start();
    }
};

QTEST_MAIN(ConfirmPromptTest)
#include "confirmprompttest.moc"
