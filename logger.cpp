#include "logger.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QMutexLocker>
#include <cstdio>

namespace {
QMutex mutex;
QString path;
constexpr qint64 maxBytes = 1024 * 1024;

QString levelName(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg: return QStringLiteral("ОТЛАДКА");
    case QtInfoMsg: return QStringLiteral("СВЕДЕНИЕ");
    case QtWarningMsg: return QStringLiteral("ПРЕДУПРЕЖДЕНИЕ");
    case QtCriticalMsg: return QStringLiteral("ОТКАЗ");
    case QtFatalMsg: return QStringLiteral("АВАРИЯ");
    }
    return QStringLiteral("НЕИЗВЕСТНО");
}
}

bool Logger::install(const QString &directory, QString *error)
{
    if (directory.isEmpty() || !QDir().mkpath(directory)) {
        if (error) *error = QStringLiteral("Не удалось создать каталог журнала");
        return false;
    }
    QMutexLocker lock(&mutex);
    QFile file(QDir(directory).filePath(QStringLiteral("app.log")));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append)) {
        if (error) *error = file.errorString();
        return false;
    }
    path = file.fileName();
    qInstallMessageHandler(&Logger::messageHandler);
    return true;
}

void Logger::shutdown()
{
    qInstallMessageHandler(nullptr);
    QMutexLocker lock(&mutex);
    path.clear();
}

QString Logger::filePath()
{
    QMutexLocker lock(&mutex);
    return path;
}

void Logger::messageHandler(QtMsgType type, const QMessageLogContext &context,
                            const QString &message)
{
    auto safe = message;
    safe.replace(QLatin1Char('\r'), QStringLiteral("\\r"));
    safe.replace(QLatin1Char('\n'), QStringLiteral("\\n"));
    const QString line = QStringLiteral("%1 [%2] %3 | %4:%5 | %6\n")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")),
             levelName(type), safe,
             QString::fromUtf8(context.file ? context.file : "-"),
             QString::number(context.line),
             QString::fromUtf8(context.function ? context.function : "-"));
    const bool problem = type == QtWarningMsg || type == QtCriticalMsg || type == QtFatalMsg;
    const QByteArray output = line.toLocal8Bit();
    QMutexLocker lock(&mutex);
    auto *console = problem ? stderr : stdout;
    std::fwrite(output.constData(), 1, size_t(output.size()), console);
    std::fflush(console);
    if (path.isEmpty()) return;
    if (QFileInfo(path).size() >= maxBytes) {
        const QString archive = path + QStringLiteral(".1");
        if (!QFile::exists(archive) || QFile::remove(archive))
            QFile::rename(path, archive);
        // Если ротация не удалась, продолжаем дописывать, а не стираем журнал.
    }
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Append)) {
        file.write(line.toUtf8());
        file.flush();
    }
    // После возврата из обработчика сам Qt завершает процесс для qFatal.
}
