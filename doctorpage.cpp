#include "doctorpage.h"

#include "dbhelper.h"

#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

DoctorPage::DoctorPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 10);
    layout->setSpacing(6);

    QLabel *hint = new QLabel(
        QStringLiteral("医生表通过 DEPARTMENT_ID 关联科室表，双击单元格可直接修改，改完点“保存到数据库”生效。"),
        this);
    hint->setStyleSheet(QStringLiteral("color:#4a5568;"));
    layout->addWidget(hint);

    m_view = new QTableView(this);
    m_view->setAlternatingRowColors(true);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->horizontalHeader()->setStretchLastSection(true);
    layout->addWidget(m_view, 1);

    m_model = new QSqlTableModel(this, DbHelper::instance().database());
    m_model->setTable(QStringLiteral("Doctor"));
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->select();
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("工号"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("姓名"));
    m_model->setHeaderData(3, Qt::Horizontal, QStringLiteral("所属科室"));
    m_view->setModel(m_model);
    m_view->setColumnWidth(0, 90);
    m_view->setColumnWidth(1, 120);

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
    connect(refreshButton, &QPushButton::clicked, this, &DoctorPage::refresh);
}

void DoctorPage::refresh()
{    m_model->revertAll();
    m_model->select();
    // select() 会重置表头，这里重新写一遍中文列名
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("工号"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("姓名"));
    m_model->setHeaderData(3, Qt::Horizontal, QStringLiteral("所属科室"));
}

int DoctorPage::recordCount() const
{
    return m_model ? m_model->rowCount() : -1;
}
