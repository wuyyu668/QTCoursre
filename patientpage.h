#ifndef PATIENTPAGE_H
#define PATIENTPAGE_H

#include <QVariantMap>
#include <QWidget>

class QLabel;
class QLineEdit;
class QSqlTableModel;
class SexDelegate;

namespace Ui {
class PatientPage;
}

// 患者管理页：QSqlTableModel + QTableView 负责列表，工具栏按钮负责增删改查
class PatientPage : public QWidget
{
    Q_OBJECT

public:
    explicit PatientPage(QWidget *parent = nullptr);
    ~PatientPage() override;

    void setCurrentUser(const QString &userId);
    void refresh();                    // 清掉过滤条件，重新查全表
    void applyFilter(const QString &keyword);   // 按关键字过滤表格（查找与截图演示共用）
    int recordCount() const;           // 当前模型里的行数

private slots:
    void onFind();
    void onShowAll();
    void onAdd();
    void onModify();
    void onRemove();
    void onStatistic();
    void onRefreshClicked();
    void updateSummary();              // 状态栏显示总记录数与当前过滤条件

private:
    void buildToolBar();
    void applyHeaderData();            // 每次 select 之后重设中文表头
    QVariantMap selectedRecord() const;
    bool appendRecord(const QVariantMap &record, QString *errorText);
    bool updateRecord(const QVariantMap &record, QString *errorText);
    void writeLog(const QString &event);

    Ui::PatientPage *ui;
    QSqlTableModel *m_model = nullptr;
    SexDelegate *m_sexDelegate = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QLabel *m_summaryLabel = nullptr;
    QString m_currentUserId;
};

#endif // PATIENTPAGE_H
