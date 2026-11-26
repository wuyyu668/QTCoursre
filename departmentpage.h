#ifndef DEPARTMENTPAGE_H
#define DEPARTMENTPAGE_H

#include <QWidget>

class QSqlTableModel;
class QTableView;

// 科室信息管理（选做）
class DepartmentPage : public QWidget
{
    Q_OBJECT

public:
    explicit DepartmentPage(QWidget *parent = nullptr);

    void refresh();
    int recordCount() const;

private:
    QSqlTableModel *m_model = nullptr;
    QTableView *m_view = nullptr;
};

#endif // DEPARTMENTPAGE_H
