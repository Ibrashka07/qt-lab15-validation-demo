#include "mainwindow.h"
#include "logger.h"
#include "codevalidator.h"
#include "statistics.h"
#include <QApplication>
#include <QDialog>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

class Check final : public QObject
{
    Q_OBJECT
private:
    QTemporaryDir tmp;

    template<typename T> T *windowObject(MainWindow &w, const char *name)
    {
        return w.findChild<T *>(QString::fromLatin1(name));
    }

private slots:
    void initTestCase()
    {
        QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
        QVERIFY(tmp.isValid());
        QString err;
        QVERIFY2(Logger::install(tmp.path(), &err), qPrintable(err));
    }

    void contractAndCode()
    {
        Summary result;
        QString error;
        QVERIFY(!Statistics::summarize({}, &result, &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(Statistics::summarize({2.0, 4.0, 9.0}, &result, &error));
        QCOMPARE(result.count, 3);
        QCOMPARE(result.total, 15.0);
        QCOMPARE(result.average, 5.0);
        QCOMPARE(result.minimum, 2.0);
        QCOMPARE(result.maximum, 9.0);
        CodeValidator v;
        QString input = QStringLiteral("ab-1");
        int pos = 4;
        QCOMPARE(v.validate(input, pos), QValidator::Intermediate);
        QCOMPARE(input, QStringLiteral("AB-1"));
        input = QStringLiteral("ab-1234");
        QCOMPARE(v.validate(input, pos), QValidator::Acceptable);
        QCOMPARE(input, QStringLiteral("AB-1234"));
        input = QStringLiteral("a-1234");
        QCOMPARE(v.validate(input, pos), QValidator::Invalid);
    }

    void workflow()
    {
        MainWindow w;
        w.show();
        auto edit = [&](const char *id) { return windowObject<QLineEdit>(w, id); };
        auto button = [&](const char *id) { return windowObject<QPushButton>(w, id); };
        auto *list = w.findChild<QListWidget *>();
        QTest::keyClicks(edit("age"), "x");
        QCOMPARE(edit("age")->text(), QString());
        QTest::keyClicks(edit("amount"), "4,75");
        QCOMPARE(edit("amount")->text(), QStringLiteral("475"));
        edit("age")->setText(QStringLiteral("25"));
        edit("amount")->setText(QStringLiteral("4.75"));
        edit("name")->setText(QStringLiteral("Anna"));
        edit("email")->setText(QStringLiteral("test@example.org"));
        edit("phone")->setText(QStringLiteral("+79001234567"));
        edit("code")->setText(QStringLiteral("ab-1234"));
        button("add")->click();
        QCOMPARE(list->count(), 1);
        QVERIFY(list->item(0)->text().contains(QStringLiteral("AB-1234")));
        button("summaryButton")->click();
        auto *label = windowObject<QLabel>(w, "summary");
        QVERIFY(label->text().contains(QStringLiteral("4.75")));
        QVERIFY(w.grab().save(qEnvironmentVariable("VALIDATION_CAPTURE")));
        edit("amount")->setText(QStringLiteral("4.751"));
        QTimer::singleShot(20, [] {
            if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
                box->accept();
        });
        button("add")->click();
        QCOMPARE(list->count(), 1);

        const auto path = tmp.filePath(QStringLiteral("records.json"));
        auto chooseFile = [&](bool saving) {
            QTimer::singleShot(20, [&] {
                auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
                if (dialog) {
                    const auto *pathEdit = dialog->findChild<QLineEdit *>(QStringLiteral("fileNameEdit"));
                    if (pathEdit)
                        const_cast<QLineEdit *>(pathEdit)->setText(path);
                    else
                        dialog->selectFile(path);
                    QMetaObject::invokeMethod(dialog, "accept", Qt::QueuedConnection);
                }
            });
            QTimer::singleShot(1500, [] {
                if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget()))
                    dialog->reject();
            });
            button(saving ? "save" : "open")->click();
        };
        chooseFile(true);
        QVERIFY(QFile::exists(path));
        list->setCurrentRow(0);
        QTimer::singleShot(20, [] {
            if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
                box->button(QMessageBox::Yes)->click();
        });
        button("remove")->click();
        QCOMPARE(list->count(), 0);
        chooseFile(false);
        QCOMPARE(list->count(), 1);

        QFile invalid(path);
        QVERIFY(invalid.open(QIODevice::WriteOnly | QIODevice::Truncate));
        invalid.write("{\"formatVersion\":1}");
        invalid.close();
        QTimer::singleShot(140, [] {
            if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
                box->accept();
        });
        chooseFile(false);
        QCOMPARE(list->count(), 1);
        w.close();
    }

    void loggerWritesContext()
    {
#ifdef QT_NO_DEBUG
        qDebug() << "CHECK_BUILD Release";
#else
        qDebug() << "CHECK_BUILD Debug";
#endif
        QFile log(Logger::filePath());
        QVERIFY(log.open(QIODevice::ReadOnly));
        const auto data = log.readAll();
        QVERIFY(data.contains("CHECK_BUILD"));
        QVERIFY(data.contains("check.cpp:"));
        QVERIFY(data.contains(QStringLiteral("Отклонён ввод").toUtf8()));
        QVERIFY(data.contains(QStringLiteral("Сохранено записей").toUtf8()));
        QVERIFY(data.contains(QStringLiteral("Открыт файл").toUtf8()));
        QVERIFY(data.contains(QStringLiteral("Запись удалена").toUtf8()));
        QVERIFY(data.contains(QStringLiteral("Открытие не удалось").toUtf8()));
    }

    void cleanupTestCase()
    {
        QFile::remove(qEnvironmentVariable("VALIDATION_LOG"));
        QFile::copy(Logger::filePath(), qEnvironmentVariable("VALIDATION_LOG"));
        Logger::shutdown();
    }
};

QTEST_MAIN(Check)
#include "check.moc"
