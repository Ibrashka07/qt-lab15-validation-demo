#pragma once
#include <QList>
#include <QWidget>

class QLabel;
class QLineEdit;
class QListWidget;
class QValidator;

class MainWindow final : public QWidget
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
protected:
    void closeEvent(QCloseEvent *event) override;
private slots:
    void addRecord();
    void removeRecord();
    void saveToFile();
    void openFromFile();
    void showSummary();
    void showLogPath();
private:
    struct Record {
        QString name, email, phone, code;
        int age = 0;
        double amount = 0.0;
    };
    void setupUi();
    void refreshList();
    bool collectForm(Record *record);
    void logRejected(const QString &fieldName);
    static bool acceptable(const QValidator *validator, const QString &text);
    static QString dataPath();

    QLineEdit *m_name = nullptr, *m_email = nullptr, *m_phone = nullptr;
    QLineEdit *m_age = nullptr, *m_amount = nullptr, *m_code = nullptr;
    QListWidget *m_list = nullptr;
    QLabel *m_summary = nullptr, *m_status = nullptr;
    QList<Record> m_records;
};
