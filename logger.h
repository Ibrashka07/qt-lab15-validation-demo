#pragma once
#include <QtLogging>
#include <QString>

class Logger
{
public:
    static bool install(const QString &directory, QString *error);
    static void shutdown();
    static QString filePath();
private:
    static void messageHandler(QtMsgType type, const QMessageLogContext &context,
                               const QString &message);
};
