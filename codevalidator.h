#pragma once
#include <QValidator>

class CodeValidator final : public QValidator
{
public:
    explicit CodeValidator(QObject *parent = nullptr);
    State validate(QString &input, int &pos) const override;
};
