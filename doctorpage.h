#ifndef DOCTORPAGE_H
#define DOCTORPAGE_H

#include <QList>
#include <QPair>
#include <QString>
#include <QVariantMap>
#include <QWidget>

class QSqlTableModel;
class QTableView;

// 医生信息管理（选做）：管理员可新增、删除，双击单元格也能改，改完点“保存到数据库”提交
class DoctorPage : public QWidget
{
    Q_OBJECT

public:
    explicit DoctorPage(QWidget *parent = nullptr);

    void setCurrentUser(const QString &userId);
    void refresh();
    int recordCount() const;

private slots:
    void onAdd();
    void onRemove();

private:
    // 读科室表，供新增医生的下拉框使用
    QList<QPair<QString, QString>> departmentList() const;
    QVariantMap selectedRecord() const;
    void writeLog(const QString &event);

    QSqlTableModel *m_model = nullptr;
    QTableView *m_view = nullptr;
    QString m_currentUserId;
};

#endif // DOCTORPAGE_H
