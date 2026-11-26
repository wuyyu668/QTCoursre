#include "doctoreditdialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

DoctorEditDialog::DoctorEditDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("添加医生信息"));
    setMinimumWidth(360);

    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setSpacing(10);

    m_hintLabel = new QLabel(QStringLiteral("编号与工号都不能重复，所属科室从下拉列表里选。"), this);
    m_hintLabel->setObjectName(QStringLiteral("hintLabel"));
    rootLayout->addWidget(m_hintLabel);

    QFormLayout *formLayout = new QFormLayout;
    formLayout->setSpacing(8);

    m_idEdit = new QLineEdit(this);
    m_idEdit->setPlaceholderText(QStringLiteral("如 DR06"));
    m_noEdit = new QLineEdit(this);
    m_noEdit->setPlaceholderText(QStringLiteral("如 E1006"));
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("医生姓名"));
    m_deptCombo = new QComboBox(this);

    formLayout->addRow(QStringLiteral("医生编号："), m_idEdit);
    formLayout->addRow(QStringLiteral("员工工号："), m_noEdit);
    formLayout->addRow(QStringLiteral("姓　　名："), m_nameEdit);
    formLayout->addRow(QStringLiteral("所属科室："), m_deptCombo);
    rootLayout->addLayout(formLayout);

    QDialogButtonBox *box = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    box->button(QDialogButtonBox::Save)->setText(QStringLiteral("保存"));
    box->button(QDialogButtonBox::Save)->setObjectName(QStringLiteral("primaryButton"));
    box->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    box->button(QDialogButtonBox::Save)->setMinimumHeight(32);
    box->button(QDialogButtonBox::Cancel)->setMinimumHeight(32);
    rootLayout->addWidget(box);

    connect(box, &QDialogButtonBox::accepted, this, &DoctorEditDialog::onSaveClicked);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void DoctorEditDialog::setDepartments(const QList<QPair<QString, QString>> &departments)
{
    m_deptCombo->clear();
    for (const auto &item : departments)
        m_deptCombo->addItem(QStringLiteral("%1 %2").arg(item.first, item.second), item.first);
}

void DoctorEditDialog::setDoctor(const QVariantMap &record)
{
    m_idEdit->setText(record.value(QStringLiteral("ID")).toString());
    m_noEdit->setText(record.value(QStringLiteral("EMPLOYEE_NO")).toString());
    m_nameEdit->setText(record.value(QStringLiteral("NAME")).toString());

    const QString deptId = record.value(QStringLiteral("DEPARTMENT_ID")).toString();
    const int index = m_deptCombo->findData(deptId);
    if (index >= 0)
        m_deptCombo->setCurrentIndex(index);
}

void DoctorEditDialog::setEditMode(bool edit)
{
    m_editMode = edit;
    // 修改时编号不允许动，否则会变成两条指向不同编号的记录
    m_idEdit->setEnabled(!edit);
    if (edit) {
        setWindowTitle(QStringLiteral("修改医生信息"));
        m_hintLabel->setText(QStringLiteral("正在修改已有记录：编号不可更改，其余字段可编辑。"));
    }
}

QVariantMap DoctorEditDialog::doctor() const
{
    QVariantMap record;
    record.insert(QStringLiteral("ID"), m_idEdit->text().trimmed());
    record.insert(QStringLiteral("EMPLOYEE_NO"), m_noEdit->text().trimmed());
    record.insert(QStringLiteral("NAME"), m_nameEdit->text().trimmed());
    record.insert(QStringLiteral("DEPARTMENT_ID"), m_deptCombo->currentData().toString());
    return record;
}

void DoctorEditDialog::onSaveClicked()
{
    const QString id = m_idEdit->text().trimmed();
    const QString employeeNo = m_noEdit->text().trimmed();
    const QString name = m_nameEdit->text().trimmed();

    QString message;
    if (id.isEmpty()) {
        message = QStringLiteral("医生编号不能为空。");
    } else if (employeeNo.isEmpty()) {
        message = QStringLiteral("员工工号不能为空。");
    } else if (name.isEmpty()) {
        message = QStringLiteral("医生姓名不能为空。");
    } else if (m_deptCombo->count() == 0) {
        message = QStringLiteral("还没有可选的科室，请先到科室管理里新增科室。");
    }

    if (!message.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("输入有误"), message);
        return;
    }
    accept();
}
