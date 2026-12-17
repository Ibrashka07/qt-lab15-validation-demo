#pragma once
#include <QList>
#include <QString>

struct Summary
{
    qsizetype count = 0;
    double total = 0;
    double average = 0;
    double minimum = 0;
    double maximum = 0;
};

class Statistics
{
public:
    static bool summarize(const QList<double> &values, Summary *out, QString *error);
};
