#ifndef HISTORYPAGE_H
#define HISTORYPAGE_H

#include <QWidget>

class QSqlQueryModel;
class QTableView;

// 用户操作记录（选做）：用 QSqlQueryModel 直接展示 History 表
class HistoryPage : public QWidget
{
    Q_OBJECT

public:
    explicit HistoryPage(QWidget *parent = nullptr);

    void refresh();

private:
    void buildQuery();

    QSqlQueryModel *m_model = nullptr;
    QTableView *m_view = nullptr;
};

#endif // HISTORYPAGE_H
