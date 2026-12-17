#include "mainwindow.h"
#include "codevalidator.h"
#include "logger.h"
#include "statistics.h"
#include <QCloseEvent>
#include <QDebug>
#include <QDir>
#include <QDoubleValidator>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QSaveFile>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <cmath>

MainWindow::MainWindow(QWidget *parent) : QWidget(parent)
{
    setupUi();
    refreshList();
    qInfo() << "Окно создано, поля ввода готовы";
}

QString MainWindow::dataPath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!dir.isEmpty()) QDir().mkpath(dir);
    return QDir(dir).filePath(QStringLiteral("records.json"));
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("Валидация и журнал – форма регистрации"));
    resize(880, 720);
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(8);
    auto *form = new QFormLayout;
    auto field = [&](const QString &label, const char *id) {
        auto *edit = new QLineEdit(this);
        edit->setObjectName(QString::fromLatin1(id));
        edit->setProperty("fieldLabel", label.chopped(1));
        form->addRow(label, edit);
        connect(edit, &QLineEdit::inputRejected, this, [this, label] { logRejected(label); });
        return edit;
    };
    auto regex = [](QLineEdit *edit, const QString &pattern) {
        edit->setValidator(new QRegularExpressionValidator(QRegularExpression(pattern), edit));
    };
    m_name = field(QStringLiteral("Имя:"), "name");
    regex(m_name, QStringLiteral("^[А-Яа-яЁёA-Za-z][А-Яа-яЁёA-Za-z \\-]{1,49}$"));
    m_email = field(QStringLiteral("Почта:"), "email");
    regex(m_email, QStringLiteral("^[A-Za-z0-9._%+\\-]+@[A-Za-z0-9.\\-]+\\.[A-Za-z]{2,}$"));
    m_phone = field(QStringLiteral("Телефон:"), "phone");
    regex(m_phone, QStringLiteral("^\\+[0-9]{10,15}$"));
    m_phone->setPlaceholderText(QStringLiteral("+79001234567"));
    m_age = field(QStringLiteral("Возраст (1–120):"), "age");
    auto *intValidator = new QIntValidator(1, 120, m_age);
    QLocale numeric = QLocale::c();
    numeric.setNumberOptions(QLocale::RejectGroupSeparator | QLocale::OmitGroupSeparator);
    intValidator->setLocale(numeric);
    m_age->setValidator(intValidator);
    m_amount = field(QStringLiteral("Сумма:"), "amount");
    auto *amountValidator = new QDoubleValidator(0, 1000000, 2, m_amount);
    amountValidator->setNotation(QDoubleValidator::StandardNotation);
    amountValidator->setLocale(numeric);
    m_amount->setValidator(amountValidator);
    m_amount->setPlaceholderText(QStringLiteral("1234.56"));
    m_code = field(QStringLiteral("Код:"), "code");
    m_code->setValidator(new CodeValidator(m_code));
    m_code->setPlaceholderText(QStringLiteral("AB-1234"));
    root->addLayout(form);

    auto *buttons = new QHBoxLayout;
    auto button = [&](const QString &text, const char *id, void (MainWindow::*slot)()) {
        auto *b = new QPushButton(text, this);
        b->setObjectName(QString::fromLatin1(id));
        buttons->addWidget(b);
        connect(b, &QPushButton::clicked, this, slot);
    };
    button(QStringLiteral("Добавить запись"), "add", &MainWindow::addRecord);
    button(QStringLiteral("Удалить выбранную"), "remove", &MainWindow::removeRecord);
    button(QStringLiteral("Сохранить в файл"), "save", &MainWindow::saveToFile);
    button(QStringLiteral("Открыть файл"), "open", &MainWindow::openFromFile);
    button(QStringLiteral("Сводка по суммам"), "summaryButton", &MainWindow::showSummary);
    button(QStringLiteral("Путь журнала"), "logPath", &MainWindow::showLogPath);
    root->addLayout(buttons);
    m_list = new QListWidget(this);
    root->addWidget(m_list, 1);
    m_summary = new QLabel(this);
    m_summary->setObjectName(QStringLiteral("summary"));
    m_summary->setWordWrap(true);
    root->addWidget(m_summary);
    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("status"));
    m_status->setWordWrap(true);
    root->addWidget(m_status);
}

void MainWindow::logRejected(const QString &fieldName)
{
    const QString field = fieldName.chopped(1);
    qWarning() << "Отклонён ввод в поле" << field;
    m_status->setText(QStringLiteral("Отклонён ввод в поле «%1»").arg(field));
}

bool MainWindow::acceptable(const QValidator *validator, const QString &text)
{
    if (text.trimmed().isEmpty()) return false;
    if (!validator) return true;
    QString copy = text;
    int position = int(copy.size());
    return validator->validate(copy, position) == QValidator::Acceptable;
}

bool MainWindow::collectForm(Record *record)
{
    Q_ASSERT_X(record != nullptr, "MainWindow::collectForm", "указатель записи не задан");
    if (!record) return false;
    for (const auto *edit : {m_name, m_email, m_phone, m_age, m_amount, m_code}) {
        if (!acceptable(edit->validator(), edit->text())) {
            qWarning() << "Проверка не пройдена: поле" << edit->objectName();
            m_status->setText(QStringLiteral("Заполни корректно поле «%1»")
                .arg(edit->property("fieldLabel").toString()));
            return false;
        }
    }
    bool okAge = false, okAmount = false;
    const int age = m_age->validator()->locale().toInt(m_age->text(), &okAge);
    const double amount = m_amount->validator()->locale().toDouble(m_amount->text(), &okAmount);
    if (!okAge || !okAmount || age < 1 || age > 120 || !std::isfinite(amount)
        || amount < 0 || amount > 1000000) {
        qWarning() << "Числа не прошли итоговую проверку";
        m_status->setText(QStringLiteral("Проверь возраст и сумму"));
        return false;
    }
    *record = {m_name->text(), m_email->text(), m_phone->text(), m_code->text().toUpper(), age, amount};
    return true;
}

void MainWindow::addRecord()
{
    Record record;
    if (!collectForm(&record)) {
        QMessageBox::warning(this, QStringLiteral("Проверка"), m_status->text());
        return;
    }
    m_records.append(record);
    refreshList();
    qInfo() << "Запись добавлена, строка" << m_records.size();
    m_status->setText(QStringLiteral("Запись добавлена, всего: %1").arg(m_records.size()));
}

void MainWindow::removeRecord()
{
    const int row = m_list->currentRow();
    if (row < 0 || row >= m_records.size()) {
        qWarning() << "Удаление отклонено: строка не выбрана";
        QMessageBox::information(this, QStringLiteral("Удаление"), QStringLiteral("Выберите строку в списке"));
        return;
    }
    if (QMessageBox::question(this, QStringLiteral("Удаление"), QStringLiteral("Удалить выбранную запись?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        qInfo() << "Удаление отменено пользователем";
        return;
    }
    Q_ASSERT(row >= 0 && row < m_records.size());
    m_records.removeAt(row);
    refreshList();
    qInfo() << "Запись удалена, строка" << row + 1;
    m_status->setText(QStringLiteral("Запись удалена, всего: %1").arg(m_records.size()));
}

void MainWindow::refreshList()
{
    Q_ASSERT(m_list != nullptr);
    m_list->clear();
    m_summary->clear();
    for (const Record &r : m_records)
        m_list->addItem(QStringLiteral("%1 | %2 | %3 | %4 | возраст %5 | сумма %6")
            .arg(r.name, r.email, r.phone, r.code).arg(r.age)
            .arg(QLocale::c().toString(r.amount, 'f', 2)));
}

void MainWindow::saveToFile()
{
    const auto path = QFileDialog::getSaveFileName(this, QStringLiteral("Сохранить записи"), dataPath(),
                                                  QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) { qInfo() << "Сохранение отменено пользователем"; return; }
    QJsonArray rows;
    for (const Record &r : m_records)
        rows.append(QJsonObject{{"name", r.name}, {"email", r.email}, {"phone", r.phone},
                                {"code", r.code}, {"age", r.age}, {"amount", r.amount}});
    const QByteArray bytes = QJsonDocument(QJsonObject{{"formatVersion", 1}, {"records", rows}})
        .toJson(QJsonDocument::Indented);
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        qCritical() << "Файл не сохранён:" << path << file.errorString();
        QMessageBox::warning(this, QStringLiteral("Сохранение"), file.errorString());
        return;
    }
    qInfo() << "Сохранено записей:" << m_records.size() << "в файл" << path;
    m_status->setText(QStringLiteral("Сохранено: %1").arg(path));
}

void MainWindow::openFromFile()
{
    const auto path = QFileDialog::getOpenFileName(this, QStringLiteral("Открыть записи"), dataPath(),
                                                  QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) { qInfo() << "Открытие отменено пользователем"; return; }
    auto fail = [&](const QString &problem) {
        qCritical() << "Открытие не удалось:" << path << problem;
        QMessageBox::warning(this, QStringLiteral("Открытие"), problem);
    };
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) { fail(file.errorString()); return; }
    const auto bytes = file.readAll();
    if (file.error() != QFileDevice::NoError) { fail(file.errorString()); return; }
    QJsonParseError error{};
    const auto document = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError) { fail(error.errorString()); return; }
    if (!document.isObject() || document.object().value("formatVersion").toInt() != 1
        || !document.object().value("records").isArray()) {
        fail(QStringLiteral("Нужен JSON версии 1 с массивом записей records"));
        return;
    }
    const auto rows = document.object().value("records").toArray();
    QList<Record> loaded;
    qsizetype skipped = 0;
    for (const auto &value : rows) {
        const auto row = value.toObject();
        Record r{row.value("name").toString(), row.value("email").toString(),
                 row.value("phone").toString(), row.value("code").toString(),
                 row.value("age").toInt(-1), row.value("amount").toDouble(-1)};
        if (!acceptable(m_name->validator(), r.name) || !acceptable(m_email->validator(), r.email)
            || !acceptable(m_phone->validator(), r.phone) || !acceptable(m_code->validator(), r.code)
            || r.age < 1 || r.age > 120 || !std::isfinite(r.amount) || r.amount < 0 || r.amount > 1000000
            || std::abs(r.amount * 100 - std::round(r.amount * 100)) > 1e-7) {
            ++skipped;
            continue;
        }
        r.code = r.code.toUpper();
        loaded.append(r);
    }
    if (!rows.isEmpty() && loaded.isEmpty()) {
        fail(QStringLiteral("Все записи повреждены. Текущий список оставлен без изменений."));
        return;
    }
    m_records = loaded;
    refreshList();
    if (skipped > 0) qWarning() << "Пропущено повреждённых записей:" << skipped;
    qInfo() << "Открыт файл:" << path << "записей:" << m_records.size();
    m_status->setText(QStringLiteral("Открыто записей: %1, пропущено: %2")
                      .arg(m_records.size()).arg(skipped));
}

void MainWindow::showSummary()
{
    QList<double> amounts;
    for (const Record &r : m_records) amounts.append(r.amount);
    Summary summary;
    QString problem;
    if (!Statistics::summarize(amounts, &summary, &problem)) {
        m_summary->setText(problem);
        QMessageBox::information(this, QStringLiteral("Сводка"), problem);
        return;
    }
    auto display = [](double x) { return QLocale::c().toString(x, 'f', 2); };
    m_summary->setText(QStringLiteral("Записей: %1 | сумма: %2 | среднее: %3 | минимум: %4 | максимум: %5")
        .arg(summary.count).arg(display(summary.total), display(summary.average),
                                 display(summary.minimum), display(summary.maximum)));
    qInfo() << "Сводка показана по" << summary.count << "записям";
}

void MainWindow::showLogPath()
{
    const auto path = Logger::filePath();
    qInfo() << "Пользователь запросил путь журнала";
    QMessageBox::information(this, QStringLiteral("Журнал"), path.isEmpty()
        ? QStringLiteral("Журнал недоступен") : QStringLiteral("Файл журнала:\n%1").arg(path));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    qInfo() << "Окно закрывается, записей в памяти:" << m_records.size();
    event->accept();
}
