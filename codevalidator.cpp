#include "codevalidator.h"
#include <QRegularExpression>

CodeValidator::CodeValidator(QObject *parent) : QValidator(parent) {}

QValidator::State CodeValidator::validate(QString &input, int &pos) const
{
    Q_UNUSED(pos)
    input = input.toUpper();
    static const QRegularExpression full(QStringLiteral("\\A[A-Z]{2}-[0-9]{4}\\z"));
    static const QRegularExpression partial(QStringLiteral("\\A(?:[A-Z]{0,2}|[A-Z]{2}-[0-9]{0,4})\\z"));
    if (full.match(input).hasMatch()) return Acceptable;
    if (partial.match(input).hasMatch()) return Intermediate;
    return Invalid;
}
