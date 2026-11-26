#include "patientpage.h"

#include "dbhelper.h"
#include "patienteditdialog.h"
#include "sexdelegate.h"
#include "ui_patientpage.h"

#include <QAction>
#include <QDate>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QStringList>
#include <QToolBar>

namespace {
// 患者表在 QSqlTableModel 里的列顺序，和建表语句一致
enum PatientColumn {
    ColId = 0,
    ColIdCard,
    ColName,
    ColSex,
    ColDob,
    ColHeight,
    ColWeight,
    ColMobile,
    ColAge,
    ColCreated
};
} // namespace

PatientPage::PatientPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::PatientPage)
{
    ui->setupUi(this);

    m_model = new QSqlTableModel(this, DbHelper::instance().database());
    m_model->setTable(QStringLiteral("Patient"));
    m_model->setEditStrategy(QSqlTableModel::OnManualSubmit);   // 表格里改完按提交按钮落库

    // 自定义代理：性别列在表格里用下拉框编辑，避免录入 0/1 之外的脏值
    m_sexDelegate = new SexDelegate(this);
    ui->tableView->setItemDelegateForColumn(ColSex, m_sexDelegate);

    ui->tableView->setModel(m_model);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->verticalHeader()->setDefaultSectionSize(32);
    ui->tableView->verticalHeader()->setVisible(false);
    ui->tableView->horizontalHeader()->setFixedHeight(36);
    ui->tableView->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
    ui->tableView->horizontalHeader()->setDefaultSectionSize(100);
    ui->tableView->setColumnWidth(ColIdCard, 190);
    ui->tableView->setColumnWidth(ColName, 90);
    ui->tableView->setColumnWidth(ColCreated, 140);

    buildToolBar();
    refresh();
}

void PatientPage::applyHeaderData()
{
    const QStringList headers = {
        QStringLiteral("编号"), QStringLiteral("身份证"), QStringLiteral("姓名"),
        QStringLiteral("性别"), QStringLiteral("出生日期"), QStringLiteral("身高(cm)"),
        QStringLiteral("体重(kg)"), QStringLiteral("手机号"), QStringLiteral("年龄"),
        QStringLiteral("建档时间")
    };
    for (int i = 0; i < headers.size(); ++i)
        m_model->setHeaderData(i, Qt::Horizontal, headers.at(i));
}

PatientPage::~PatientPage()
{
    delete ui;
}

int PatientPage::recordCount() const
{
    return m_model ? m_model->rowCount() : -1;
}

void PatientPage::buildToolBar()
{
    // 工具栏用代码创建：搜索框 + 五个动作，插入到表格上方
    QToolBar *toolBar = new QToolBar(this);
    toolBar->setMovable(false);
    toolBar->setIconSize(QSize(18, 18));
    toolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);

    m_searchEdit = new QLineEdit(toolBar);
    m_searchEdit->setObjectName(QStringLiteral("searchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("按姓名 / 身份证 / 手机号查找"));
    m_searchEdit->setMinimumWidth(220);
    m_searchEdit->setClearButtonEnabled(true);
    toolBar->addWidget(m_searchEdit);

    QAction *findAction = toolBar->addAction(QStringLiteral("查找"));
    findAction->setToolTip(QStringLiteral("按关键字模糊查询，留空则显示全部"));
    connect(findAction, &QAction::triggered, this, &PatientPage::onFind);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &PatientPage::onFind);

    QAction *allAction = toolBar->addAction(QStringLiteral("显示全部"));
    connect(allAction, &QAction::triggered, this, &PatientPage::onShowAll);

    toolBar->addSeparator();
    QAction *addAction = toolBar->addAction(QStringLiteral("添加"));
    connect(addAction, &QAction::triggered, this, &PatientPage::onAdd);

    QAction *modifyAction = toolBar->addAction(QStringLiteral("修改"));
    connect(modifyAction, &QAction::triggered, this, &PatientPage::onModify);

    QAction *removeAction = toolBar->addAction(QStringLiteral("删除"));
    connect(removeAction, &QAction::triggered, this, &PatientPage::onRemove);

    toolBar->addSeparator();
    QAction *statAction = toolBar->addAction(QStringLiteral("按性别统计"));
    statAction->setToolTip(QStringLiteral("用 QSqlQuery 做一次聚合查询"));
    connect(statAction, &QAction::triggered, this, &PatientPage::onStatistic);

    QAction *refreshAction = toolBar->addAction(QStringLiteral("刷新"));
    connect(refreshAction, &QAction::triggered, this, &PatientPage::onRefreshClicked);

    ui->layoutMain->insertWidget(0, toolBar);

    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setObjectName(QStringLiteral("summaryLabel"));
    ui->layoutMain->addWidget(m_summaryLabel);
}

void PatientPage::setCurrentUser(const QString &userId)
{
    m_currentUserId = userId;
}

void PatientPage::refresh()
{
    if (m_model == nullptr)
        return;
    m_model->setFilter(QString());
    m_model->select();
    applyHeaderData();
    if (m_searchEdit)
        m_searchEdit->clear();
    updateSummary();
}

void PatientPage::onShowAll()
{
    refresh();
}

void PatientPage::onRefreshClicked()
{
    // 表格里可能有没提交的改动，这里先放弃再重新查
    m_model->revertAll();
    m_model->select();
    applyHeaderData();
    updateSummary();
}

void PatientPage::updateSummary()
{
    if (m_summaryLabel == nullptr || m_model == nullptr)
        return;
    const QString filter = m_model->filter();
    if (filter.isEmpty())
        m_summaryLabel->setText(QStringLiteral("共 %1 条患者记录（显示全部）").arg(m_model->rowCount()));
    else if (m_model->rowCount() == 0)
        m_summaryLabel->setText(QStringLiteral("按该条件筛选后没有匹配的记录"));
    else
        m_summaryLabel->setText(QStringLiteral("按条件筛选后共 %1 条记录").arg(m_model->rowCount()));
}

void PatientPage::onFind()
{
    const QString keyword = m_searchEdit->text().trimmed();
    if (keyword.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请输入要查找的姓名、身份证号或手机号。"));
        m_searchEdit->setFocus();
        return;
    }

    // 先用 QSqlQuery 探一下命中条数：没有结果就直接告诉用户，不去改表格
    QSqlQuery probe(DbHelper::instance().database());
    probe.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM Patient WHERE NAME LIKE ? OR ID_CARD LIKE ? OR MOBILEPHONE LIKE ?"));
    const QString pattern = QStringLiteral("%%1%").arg(keyword);
    probe.addBindValue(pattern);
    probe.addBindValue(pattern);
    probe.addBindValue(pattern);

    if (!probe.exec() || !probe.next()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"), probe.lastError().text());
        return;
    }

    const int hits = probe.value(0).toInt();
    if (hits == 0) {
        QMessageBox::information(this, QStringLiteral("查询结果"),
                                 QStringLiteral("没有找到与“%1”匹配的患者记录。").arg(keyword));
        updateSummary();
        return;
    }

    // 命中后交给模型的过滤器去刷视图，View 与 Model 保持同一份数据
    applyFilter(keyword);
    if (m_model->rowCount() == 0) {
        QMessageBox::information(this, QStringLiteral("查询结果"),
                                 QStringLiteral("按该条件筛选后没有可显示的行。"));
    }
}

void PatientPage::applyFilter(const QString &keyword)
{
    const QString kw = keyword.trimmed();

    // 先用 QSqlQuery 查出命中的记录编号，再让模型按编号过滤。
    // 直接把中文条件写进 QSqlTableModel 的 filter 时，SQLite 驱动匹配不到任何行
    // （原生 SQL 能查到，经模型过滤器就变成 0 行），所以这里绕开这个问题。
    QStringList ids;
    if (!kw.isEmpty()) {
        QSqlQuery idQuery(DbHelper::instance().database());
        idQuery.prepare(QStringLiteral(
            "SELECT ID FROM Patient WHERE NAME LIKE ? OR ID_CARD LIKE ? OR MOBILEPHONE LIKE ?"));
        const QString pattern = QStringLiteral("%") + kw + QStringLiteral("%");
        idQuery.addBindValue(pattern);
        idQuery.addBindValue(pattern);
        idQuery.addBindValue(pattern);
        if (idQuery.exec()) {
            while (idQuery.next())
                ids << idQuery.value(0).toString();
        }
    }

    if (ids.isEmpty()) {
        // 没有命中：用一个不可能成立的条件让表格显示 0 行
        m_model->setFilter(QStringLiteral("ID = ''"));
    } else {
        QStringList quoted;
        for (const QString &recordId : ids) {
            QString escaped = recordId;
            escaped.replace(QLatin1Char('\''), QStringLiteral("''"));
            quoted << QStringLiteral("'%1'").arg(escaped);
        }
        m_model->setFilter(QStringLiteral("ID IN (%1)").arg(quoted.join(QLatin1Char(','))));
    }

    m_model->select();
    applyHeaderData();
    updateSummary();
}

QVariantMap PatientPage::selectedRecord() const
{
    QVariantMap record;
    const int row = ui->tableView->currentIndex().row();
    if (row < 0 || row >= m_model->rowCount())
        return record;

    const QSqlRecord sqlRecord = m_model->record(row);
    for (int i = 0; i < sqlRecord.count(); ++i)
        record.insert(sqlRecord.fieldName(i), sqlRecord.value(i));
    return record;
}

void PatientPage::onAdd()
{
    PatientEditDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("添加患者信息"));
    if (dialog.exec() != QDialog::Accepted)
        return;

    QString error;
    if (!appendRecord(dialog.patient(), &error)) {
        QMessageBox::critical(this, QStringLiteral("添加失败"), error);
        return;
    }

    writeLog(QStringLiteral("新增患者：%1").arg(dialog.patient().value(QStringLiteral("NAME")).toString()));
    refresh();
    QMessageBox::information(this, QStringLiteral("添加成功"), QStringLiteral("患者记录已写入数据库。"));
}

bool PatientPage::appendRecord(const QVariantMap &record, QString *errorText)
{
    QSqlDatabase db = DbHelper::instance().database();

    // 主键重复时先拦住，避免直接抛出 SQL 约束错误
    QSqlQuery dup(db);
    dup.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID = ?"));
    dup.addBindValue(record.value(QStringLiteral("ID")));
    if (dup.exec() && dup.next() && dup.value(0).toInt() > 0) {
        if (errorText)
            *errorText = QStringLiteral("编号 %1 已存在，请换一个编号。")
                             .arg(record.value(QStringLiteral("ID")).toString());
        return false;
    }

    QSqlQuery insert(db);
    insert.prepare(QStringLiteral(
        "INSERT INTO Patient (ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    insert.addBindValue(record.value(QStringLiteral("ID")));
    insert.addBindValue(record.value(QStringLiteral("ID_CARD")));
    insert.addBindValue(record.value(QStringLiteral("NAME")));
    insert.addBindValue(record.value(QStringLiteral("SEX")));
    insert.addBindValue(record.value(QStringLiteral("DOB")));
    insert.addBindValue(record.value(QStringLiteral("HEIGHT")));
    insert.addBindValue(record.value(QStringLiteral("WEIGHT")));
    insert.addBindValue(record.value(QStringLiteral("MOBILEPHONE")));
    insert.addBindValue(record.value(QStringLiteral("AGE")));
    insert.addBindValue(record.value(QStringLiteral("CREATEDTIMESTAMP")));

    if (!insert.exec()) {
        if (errorText)
            *errorText = insert.lastError().text();
        return false;
    }
    return true;
}

void PatientPage::onModify()
{
    const int row = ui->tableView->currentIndex().row();
    if (row < 0) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请先在表格里选中一位患者。"));
        return;
    }

    const QVariantMap original = selectedRecord();
    PatientEditDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("编辑患者信息"));
    dialog.setPatient(original);
    dialog.setEditMode(true);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QString error;
    if (!updateRecord(dialog.patient(), &error)) {
        QMessageBox::critical(this, QStringLiteral("修改失败"), error);
        return;
    }

    writeLog(QStringLiteral("修改患者：%1").arg(dialog.patient().value(QStringLiteral("NAME")).toString()));
    refresh();
    QMessageBox::information(this, QStringLiteral("修改成功"), QStringLiteral("记录已更新。"));
}

bool PatientPage::updateRecord(const QVariantMap &record, QString *errorText)
{
    QSqlQuery update(DbHelper::instance().database());
    update.prepare(QStringLiteral(
        "UPDATE Patient SET ID_CARD = ?, NAME = ?, SEX = ?, DOB = ?, HEIGHT = ?, "
        "WEIGHT = ?, MOBILEPHONE = ?, AGE = ? WHERE ID = ?"));
    update.addBindValue(record.value(QStringLiteral("ID_CARD")));
    update.addBindValue(record.value(QStringLiteral("NAME")));
    update.addBindValue(record.value(QStringLiteral("SEX")));
    update.addBindValue(record.value(QStringLiteral("DOB")));
    update.addBindValue(record.value(QStringLiteral("HEIGHT")));
    update.addBindValue(record.value(QStringLiteral("WEIGHT")));
    update.addBindValue(record.value(QStringLiteral("MOBILEPHONE")));
    update.addBindValue(record.value(QStringLiteral("AGE")));
    update.addBindValue(record.value(QStringLiteral("ID")));

    if (!update.exec()) {
        if (errorText)
            *errorText = update.lastError().text();
        return false;
    }
    if (update.numRowsAffected() == 0) {
        if (errorText)
            *errorText = QStringLiteral("没有找到编号为 %1 的记录，可能已被删除。")
                             .arg(record.value(QStringLiteral("ID")).toString());
        return false;
    }
    return true;
}

void PatientPage::onRemove()
{
    const int row = ui->tableView->currentIndex().row();
    if (row < 0) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请先在表格里选中要删除的患者。"));
        return;
    }

    const QVariantMap record = selectedRecord();
    const QString name = record.value(QStringLiteral("NAME")).toString();
    const QString id = record.value(QStringLiteral("ID")).toString();

    // 删除前必须让用户确认
    const QMessageBox::StandardButton answer = QMessageBox::question(
        this, QStringLiteral("删除确认"),
        QStringLiteral("确定要删除编号 %1 的患者“%2”吗？删除后无法恢复。").arg(id, name),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QSqlQuery remove(DbHelper::instance().database());
    remove.prepare(QStringLiteral("DELETE FROM Patient WHERE ID = ?"));
    remove.addBindValue(id);
    if (!remove.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), remove.lastError().text());
        return;
    }

    writeLog(QStringLiteral("删除患者：%1（编号 %2）").arg(name, id));
    refresh();
    QMessageBox::information(this, QStringLiteral("删除成功"), QStringLiteral("记录已从数据库删除。"));
}

void PatientPage::onStatistic()
{
    // QSqlQuery 直接执行聚合语句，把结果拼成一段文字提示
    QSqlQuery query(DbHelper::instance().database());
    if (!query.exec(QStringLiteral(
            "SELECT SEX, COUNT(*) AS CNT, ROUND(AVG(AGE), 1) FROM Patient GROUP BY SEX ORDER BY SEX DESC"))) {
        QMessageBox::critical(this, QStringLiteral("统计失败"), query.lastError().text());
        return;
    }

    QString text;
    while (query.next()) {
        const QString sexText = query.value(0).toInt() == 1 ? QStringLiteral("男") : QStringLiteral("女");
        text += QStringLiteral("%1：%2 人，平均年龄 %3 岁\n")
                    .arg(sexText)
                    .arg(query.value(1).toInt())
                    .arg(query.value(2).toString());
    }
    if (text.isEmpty())
        text = QStringLiteral("当前没有可统计的记录。");

    QMessageBox::information(this, QStringLiteral("患者性别统计"), text);
}

void PatientPage::writeLog(const QString &event)
{
    DbHelper::instance().logEvent(m_currentUserId, event);
}
