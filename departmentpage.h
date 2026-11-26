#ifndef DEPARTMENTPAGE_H
#define DEPARTMENTPAGE_H

#include <QString>
#include <QVariantMap>
#include <QWidget>

class QSqlTableModel;
class QTableView;

// 科室信息管理（选做）：管理员可新增、删除，双击单元格也能改名，改完点保存提交
class DepartmentPage : public QWidget
{
    Q_OBJECT

public:
    explicit DepartmentPage(QWidget *parent = nullptr);

    void setCurrentUser(const QString &userId);
    void refresh();
    int recordCount() const;

private slots:
    void onAdd();
    void onRemove();

private:
    QVariantMap selectedRecord() const;
    void writeLog(const QString &event);

    QSqlTableModel *m_model = nullptr;
    QTableView *m_view = nullptr;
    QString m_currentUserId;
};

#endif // DEPARTMENTPAGE_H
