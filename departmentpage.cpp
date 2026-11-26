#include "departmentpage.h"

#include "dbhelper.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

DepartmentPage::DepartmentPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 10);
    layout->setSpacing(6);

    QLabel *hint = new QLabel(
        QStringLiteral("科室表是整个系统的基础表，医生表通过 DEPARTMENT_ID 指向这里。"),
        this);
    hint->setStyleSheet(QStringLiteral("color:#4a5568;"));
    layout->addWidget(hint);

    m_view = new QTableView(this);
    m_view->setAlternatingRowColors(true);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->horizontalHeader()->setStretchLastSection(true);
    layout->addWidget(m_view, 1);

    m_model = new QSqlTableModel(this, DbHelper::instance().database());
    m_model->setTable(QStringLiteral("Department"));
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->select();
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("科室编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("科室名称"));
    m_view->setModel(m_model);
    m_view->setColumnWidth(0, 110);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addStretch();
    QPushButton *saveButton = new QPushButton(QStringLiteral("保存到数据库"), this);
    QPushButton *refreshButton = new QPushButton(QStringLiteral("刷新"), this);
    buttons->addWidget(saveButton);
    buttons->addWidget(refreshButton);
    layout->addLayout(buttons);

    connect(saveButton, &QPushButton::clicked, this, [this]() {
        if (m_model->submitAll()) {
            refresh();
        } else {
            QMessageBox::warning(this, QStringLiteral("保存失败"), m_model->lastError().text());
        }
    });
    connect(refreshButton, &QPushButton::clicked, this, &DepartmentPage::refresh);
}

void DepartmentPage::refresh()
{
    m_model->revertAll();
    m_model->select();
    // select() 会重置表头，这里重新写一遍中文列名
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("科室编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("科室名称"));
}

int DepartmentPage::recordCount() const
{
    return m_model ? m_model->rowCount() : -1;
}
