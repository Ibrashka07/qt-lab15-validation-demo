#include "logger.h"
#include "mainwindow.h"
#include "statistics.h"
#include <QApplication>
#include <QDebug>
#include <QStandardPaths>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("University"));
    QCoreApplication::setApplicationName(QStringLiteral("ValidationDemo"));
    if (app.arguments().contains(QStringLiteral("--isolated-data")))
        QStandardPaths::setTestModeEnabled(true);
    QString error;
    if (Logger::install(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation), &error))
        qInfo() << "Журнал открыт:" << Logger::filePath();
    else
        qCritical() << "Журнал не открыт:" << error;
#ifdef QT_NO_DEBUG
    qDebug() << "Сборка: итоговая (отладочные проверки отключены)";
#else
    qDebug() << "Сборка: отладочная (отладочные проверки включены)";
#endif
    if (app.arguments().contains(QStringLiteral("--demo-assert"))) {
        const bool ok = Statistics::summarize({1.0}, nullptr, &error);
        Logger::shutdown();
        return ok ? 0 : 2;
    }
    int result = 0;
    {
        MainWindow window;
        window.show();
        result = app.exec();
    }
    qInfo() << "Приложение завершается с кодом" << result;
    Logger::shutdown();
    return result;
}
