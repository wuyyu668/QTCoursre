#include "departmentpage.h"

#include "dbhelper.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QTableView>
#include <QVBoxLayout>

DepartmentPage::DepartmentPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 16);
    layout->setSpacing(10);

    QLabel *hint = new QLabel(
        QStringLiteral("科室表是整个系统的基础表，医生表通过 DEPARTMENT_ID 指向这里。"
                       "管理员可以新增、删除科室；科室下面还有医生时不允许删除。"),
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
    m_model->setTable(QStringLiteral("Department"));
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);
    m_model->select();
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("科室编号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("科室名称"));
    m_view->setModel(m_model);
    m_view->setColumnWidth(0, 140);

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

    connect(addButton, &QPushButton::clicked, this, &DepartmentPage::onAdd);
    connect(removeButton, &QPushButton::clicked, this, &DepartmentPage::onRemove);
    connect(saveButton, &QPushButton::clicked, this, [this]() {
        if (m_model->submitAll()) {
            refresh();
        } else {
            QMessageBox::warning(this, QStringLiteral("保存失败"), m_model->lastError().text());
        }
    });
    connect(refreshButton, &QPushButton::clicked, this, &DepartmentPage::refresh);
}

void DepartmentPage::setCurrentUser(const QString &userId)
{
    m_currentUserId = userId;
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

QVariantMap DepartmentPage::selectedRecord() const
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

void DepartmentPage::onAdd()
{
    QSqlDatabase db = DbHelper::instance().database();
    bool ok = false;

    const QString id = QInputDialog::getText(this, QStringLiteral("新增科室"),
                                             QStringLiteral("科室编号（如 D06）："),
                                             QLineEdit::Normal, QString(), &ok)
                           .trimmed();
    if (!ok || id.isEmpty())
        return;
    if (id.size() > 32) {
        QMessageBox::warning(this, QStringLiteral("添加失败"), QStringLiteral("科室编号不能超过 32 个字符。"));
        return;
    }

    QSqlQuery dup(db);
    dup.prepare(QStringLiteral("SELECT COUNT(*) FROM Department WHERE ID = ?"));
    dup.addBindValue(id);
    if (dup.exec() && dup.next() && dup.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("添加失败"),
                             QStringLiteral("科室编号 %1 已存在，请换一个。").arg(id));
        return;
    }

    const QString name = QInputDialog::getText(this, QStringLiteral("新增科室"),
                                               QStringLiteral("科室编号 %1，请输入科室名称：").arg(id),
                                               QLineEdit::Normal, QString(), &ok)
                             .trimmed();
    if (!ok)
        return;
    if (name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("添加失败"), QStringLiteral("科室名称不能为空。"));
        return;
    }

    QSqlQuery insert(db);
    insert.prepare(QStringLiteral("INSERT INTO Department (ID, NAME) VALUES (?, ?)"));
    insert.addBindValue(id);
    insert.addBindValue(name);
    if (!insert.exec()) {
        QMessageBox::critical(this, QStringLiteral("添加失败"), insert.lastError().text());
        return;
    }

    writeLog(QStringLiteral("新增科室：%1（编号 %2）").arg(name, id));
    refresh();
    QMessageBox::information(this, QStringLiteral("添加成功"), QStringLiteral("科室记录已写入数据库。"));
}

void DepartmentPage::onRemove()
{
    const QVariantMap record = selectedRecord();
    if (record.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请先在表格里选中要删除的科室。"));
        return;
    }

    const QString id = record.value(QStringLiteral("ID")).toString();
    const QString name = record.value(QStringLiteral("NAME")).toString();
    QSqlDatabase db = DbHelper::instance().database();

    // 科室下面还有医生就先拦住，避免留下指向空科室的医生记录
    QSqlQuery ref(db);
    ref.prepare(QStringLiteral("SELECT COUNT(*) FROM Doctor WHERE DEPARTMENT_ID = ?"));
    ref.addBindValue(id);
    if (ref.exec() && ref.next() && ref.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("不能删除"),
                             QStringLiteral("科室 %1 下面还有 %2 名医生，请先删除或改派这些医生。")
                                 .arg(name)
                                 .arg(ref.value(0).toInt()));
        return;
    }

    const QMessageBox::StandardButton answer = QMessageBox::question(
        this, QStringLiteral("删除确认"),
        QStringLiteral("确定要删除科室 %1（%2）吗？删除后无法恢复。").arg(id, name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QSqlQuery remove(db);
    remove.prepare(QStringLiteral("DELETE FROM Department WHERE ID = ?"));
    remove.addBindValue(id);
    if (!remove.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), remove.lastError().text());
        return;
    }

    writeLog(QStringLiteral("删除科室：%1（编号 %2）").arg(name, id));
    refresh();
    QMessageBox::information(this, QStringLiteral("删除成功"), QStringLiteral("科室记录已删除。"));
}

void DepartmentPage::writeLog(const QString &event)
{
    DbHelper::instance().logEvent(m_currentUserId, event);
}
