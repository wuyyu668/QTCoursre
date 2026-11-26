#ifndef DOCTORPAGE_H
#define DOCTORPAGE_H

#include <QWidget>

class QSqlTableModel;
class QTableView;

// 医生信息管理（选做）：只做浏览与刷新，用 QSqlTableModel 直接映射 Doctor 表
class DoctorPage : public QWidget
{
    Q_OBJECT

public:
    explicit DoctorPage(QWidget *parent = nullptr);

    void refresh();
    int recordCount() const;

private:
    QSqlTableModel *m_model = nullptr;
    QTableView *m_view = nullptr;
};

#endif // DOCTORPAGE_H
