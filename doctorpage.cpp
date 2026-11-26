#include "doctorpage.h"

#include "dbhelper.h"
#include "doctoreditdialog.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

DoctorPage::DoctorPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 16);
    layout->setSpacing(10);

    QLabel *hint = new QLabel(
        QStringLiteral("医生表通过 DEPARTMENT_ID 关联科室表。管理员可以新增、删除医生，"
                       "也可以双击单元格直接修改，改完点“保存到数据库”生效。"),
        this);
    hint->setObjectName(QStringLiteral("hintLabel"));
    layout->addWidget(hint);

    m_view = new QTableView(this);
    m_view->setAlternatingRowColors(true);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->verticalHeader()->setDefaultSectionSize(32);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setFixedHeight(36);
    m_view->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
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
    m_view->setColumnWidth(0, 110);
    m_view->setColumnWidth(1, 150);
    m_view->setColumnWidth(2, 160);

    QHBoxLayout *buttons = new QHBoxLayout;
    QPushButton *addButton = new QPushButton(QStringLiteral("添加"), this);
    addButton->setObjectName(QStringLiteral("primaryButton"));
    QPushButton *removeButton = new QPushButton(QStringLiteral("删除"), this);
    removeButton->setObjectName(QStringLiteral("dangerButton"));
    QPushButton *saveButton = new QPushButton(QStringLiteral("保存到数据库"), this);
    QPushButton *refreshButton = new QPushButton(QStringLiteral("刷新"), this);
    for (QPushButton *b : {addButton, removeButton, saveButton, refreshButton}) {
        b->setMinimumHeight(32);
        b->setCursor(Qt::PointingHandCursor);
    }
    buttons->addWidget(addButton);
    buttons->addWidget(removeButton);
    buttons->addStretch();
    buttons->addWidget(saveButton);
    buttons->addWidget(refreshButton);
    layout->addLayout(buttons);

    connect(addButton, &QPushButton::clicked, this, &DoctorPage::onAdd);
    connect(removeButton, &QPushButton::clicked, this, &DoctorPage::onRemove);
    connect(saveButton, &QPushButton::clicked, this, [this]() {
        if (m_model->submitAll()) {
            refresh();
        } else {
            QMessageBox::warning(this, QStringLiteral("保存失败"), m_model->lastError().text());
        }
    });
    connect(refreshButton, &QPushButton::clicked, this, &DoctorPage::refresh);
}

void DoctorPage::setCurrentUser(const QString &userId)
{
    m_currentUserId = userId;
}

void DoctorPage::refresh()
{
    m_model->revertAll();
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

QList<QPair<QString, QString>> DoctorPage::departmentList() const
{
    QList<QPair<QString, QString>> items;
    QSqlQuery query(DbHelper::instance().database());
    if (query.exec(QStringLiteral("SELECT ID, NAME FROM Department ORDER BY ID"))) {
        while (query.next())
            items.append(qMakePair(query.value(0).toString(), query.value(1).toString()));
    }
    return items;
}

QVariantMap DoctorPage::selectedRecord() const
{
    QVariantMap record;
    const int row = m_view->currentIndex().row();
    if (row < 0 || row >= m_model->rowCount())
        return record;

    const QSqlRecord sqlRecord = m_model->record(row);
    for (int i = 0; i < sqlRecord.count(); ++i)
        record.insert(sqlRecord.fieldName(i), sqlRecord.value(i));
    return record;
}

void DoctorPage::onAdd()
{
    const auto departments = departmentList();
    if (departments.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"),
                             QStringLiteral("还没有科室记录，请先到科室管理里新增科室。"));
        return;
    }

    DoctorEditDialog dialog(this);
    dialog.setDepartments(departments);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const QVariantMap record = dialog.doctor();
    QSqlDatabase db = DbHelper::instance().database();

    // 编号、工号都要先查重，避免抛出约束错误或出现两条同工号的记录
    QSqlQuery dup(db);
    dup.prepare(QStringLiteral("SELECT COUNT(*) FROM Doctor WHERE ID = ? OR EMPLOYEE_NO = ?"));
    dup.addBindValue(record.value(QStringLiteral("ID")));
    dup.addBindValue(record.value(QStringLiteral("EMPLOYEE_NO")));
    if (dup.exec() && dup.next() && dup.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("添加失败"),
                             QStringLiteral("编号或工号已经存在，请换一个。"));
        return;
    }

    QSqlQuery insert(db);
    insert.prepare(QStringLiteral(
        "INSERT INTO Doctor (ID, EMPLOYEE_NO, NAME, DEPARTMENT_ID) VALUES (?, ?, ?, ?)"));
    insert.addBindValue(record.value(QStringLiteral("ID")));
    insert.addBindValue(record.value(QStringLiteral("EMPLOYEE_NO")));
    insert.addBindValue(record.value(QStringLiteral("NAME")));
    insert.addBindValue(record.value(QStringLiteral("DEPARTMENT_ID")));
    if (!insert.exec()) {
        QMessageBox::critical(this, QStringLiteral("添加失败"), insert.lastError().text());
        return;
    }

    writeLog(QStringLiteral("新增医生：%1（编号 %2）")
                 .arg(record.value(QStringLiteral("NAME")).toString(),
                      record.value(QStringLiteral("ID")).toString()));
    refresh();
    QMessageBox::information(this, QStringLiteral("添加成功"), QStringLiteral("医生记录已写入数据库。"));
}

void DoctorPage::onRemove()
{
    const QVariantMap record = selectedRecord();
    if (record.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请先在表格里选中要删除的医生。"));
        return;
    }

    const QString name = record.value(QStringLiteral("NAME")).toString();
    const QString id = record.value(QStringLiteral("ID")).toString();

    const QMessageBox::StandardButton answer = QMessageBox::question(
        this, QStringLiteral("删除确认"),
        QStringLiteral("确定要删除编号 %1 的医生“%2”吗？删除后无法恢复。").arg(id, name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QSqlQuery remove(DbHelper::instance().database());
    remove.prepare(QStringLiteral("DELETE FROM Doctor WHERE ID = ?"));
    remove.addBindValue(id);
    if (!remove.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), remove.lastError().text());
        return;
    }

    writeLog(QStringLiteral("删除医生：%1（编号 %2）").arg(name, id));
    refresh();
    QMessageBox::information(this, QStringLiteral("删除成功"), QStringLiteral("医生记录已删除。"));
}

void DoctorPage::writeLog(const QString &event)
{
    DbHelper::instance().logEvent(m_currentUserId, event);
}
