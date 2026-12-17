#include "statistics.h"
#include <QDebug>
#include <algorithm>

bool Statistics::summarize(const QList<double> &values, Summary *out, QString *error)
{
    Q_ASSERT_X(out != nullptr, "Statistics::summarize", "указатель результата не задан");
    if (!out) {
        if (error) *error = QStringLiteral("Указатель результата не задан");
        qCritical() << "Сводка отклонена: нет результата";
        return false;
    }
    if (values.isEmpty()) {
        if (error) *error = QStringLiteral("Набор значений пуст: сводку посчитать нельзя");
        qWarning() << "Сводка отклонена: пустой набор";
        return false;
    }
    Summary result;
    result.minimum = result.maximum = values.first();
    for (qsizetype i = 0; i < values.size(); ++i) {
        Q_ASSERT(i >= 0 && i < values.size());
        const double value = values.at(i);
        result.total += value;
        result.minimum = std::min(result.minimum, value);
        result.maximum = std::max(result.maximum, value);
        ++result.count;
    }
    Q_ASSERT(result.count == values.size());
    result.average = result.total / result.count;
    *out = result;
    if (error) error->clear();
    qDebug() << "Сводка посчитана: значений" << result.count << "сумма" << result.total;
    return true;
}
