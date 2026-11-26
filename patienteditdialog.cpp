#include "patienteditdialog.h"

#include "ui_patienteditdialog.h"

#include <QDate>
#include <QDateTime>
#include <QMessageBox>
#include <QRegularExpression>

PatientEditDialog::PatientEditDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::PatientEditDialog)
{
    ui->setupUi(this);

    // 主操作按钮蓝色、取消按钮浅色，与全局样式表里的用法保持一致
    ui->btnSave->setObjectName(QStringLiteral("primaryButton"));
    ui->btnSave->setMinimumHeight(32);
    ui->btnCancel->setMinimumHeight(32);
    ui->labelHint->setObjectName(QStringLiteral("noticeLabel"));

    // 身高、体重用普通输入即可：样式表下 spin 的上下小按钮会画歪，索性去掉
    ui->spinHeight->setButtonSymbols(QAbstractSpinBox::NoButtons);
    ui->spinWeight->setButtonSymbols(QAbstractSpinBox::NoButtons);

    connect(ui->btnSave, &QPushButton::clicked, this, &PatientEditDialog::onSaveClicked);
    connect(ui->btnCancel, &QPushButton::clicked, this, &PatientEditDialog::onCancelClicked);

    // 出生日期不能选到今天之后
    ui->dateDob->setDate(QDate(2000, 1, 1));
    ui->dateDob->setMaximumDate(QDate::currentDate());
}

PatientEditDialog::~PatientEditDialog()
{
    delete ui;
}

void PatientEditDialog::setPatient(const QVariantMap &record)
{
    ui->editId->setText(record.value(QStringLiteral("ID")).toString());
    ui->editName->setText(record.value(QStringLiteral("NAME")).toString());
    ui->editIdCard->setText(record.value(QStringLiteral("ID_CARD")).toString());
    // 库里 1 表示男、0 表示女；下拉框里第 0 项是男、第 1 项是女
    ui->comboSex->setCurrentIndex(record.value(QStringLiteral("SEX")).toInt() == 1 ? 0 : 1);

    // 库里存的是 TEXT，读出来是字符串，先按日期解析再兼容 yyyy-MM-dd 文本
    QDate dob = record.value(QStringLiteral("DOB")).toDate();
    if (!dob.isValid())
        dob = QDate::fromString(record.value(QStringLiteral("DOB")).toString(),
                                QStringLiteral("yyyy-MM-dd"));
    if (dob.isValid())
        ui->dateDob->setDate(dob);

    const double height = record.value(QStringLiteral("HEIGHT")).toDouble();
    if (height > 0)
        ui->spinHeight->setValue(height);

    const double weight = record.value(QStringLiteral("WEIGHT")).toDouble();
    if (weight > 0)
        ui->spinWeight->setValue(weight);

    ui->editMobile->setText(record.value(QStringLiteral("MOBILEPHONE")).toString());
    m_createdTimestamp = record.value(QStringLiteral("CREATEDTIMESTAMP")).toString();
}

void PatientEditDialog::setEditMode(bool edit)
{
    m_editMode = edit;
    // 修改时主键不允许动，避免改出两条指向不同编号的记录
    ui->editId->setReadOnly(edit);
    ui->editId->setEnabled(!edit);
    if (edit) {
        ui->labelHint->setText(QStringLiteral("正在修改已有记录：编号不可更改，其余字段可编辑。"));
    }
}

QVariantMap PatientEditDialog::patient() const
{
    QVariantMap record;
    record.insert(QStringLiteral("ID"), ui->editId->text().trimmed());
    record.insert(QStringLiteral("ID_CARD"), ui->editIdCard->text().trimmed());
    record.insert(QStringLiteral("NAME"), ui->editName->text().trimmed());
    record.insert(QStringLiteral("SEX"), ui->comboSex->currentIndex() == 0 ? 1 : 0);
    record.insert(QStringLiteral("DOB"), ui->dateDob->date().toString(QStringLiteral("yyyy-MM-dd")));
    record.insert(QStringLiteral("HEIGHT"), ui->spinHeight->value());
    record.insert(QStringLiteral("WEIGHT"), ui->spinWeight->value());
    record.insert(QStringLiteral("MOBILEPHONE"), ui->editMobile->text().trimmed());
    record.insert(QStringLiteral("AGE"), calculateAge(ui->dateDob->date()));

    const QString created = m_createdTimestamp.isEmpty()
                                ? QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
                                : m_createdTimestamp;
    record.insert(QStringLiteral("CREATEDTIMESTAMP"), created);
    return record;
}

int PatientEditDialog::calculateAge(const QDate &birthday) const
{
    if (!birthday.isValid())
        return 0;
    const QDate today = QDate::currentDate();
    int age = today.year() - birthday.year();
    // 今年生日还没过就减一岁
    if (today.month() < birthday.month()
        || (today.month() == birthday.month() && today.day() < birthday.day())) {
        --age;
    }
    return age < 0 ? 0 : age;
}

void PatientEditDialog::onSaveClicked()
{
    const QString id = ui->editId->text().trimmed();
    const QString name = ui->editName->text().trimmed();
    const QString idCard = ui->editIdCard->text().trimmed();
    const QString mobile = ui->editMobile->text().trimmed();

    // 必填项与格式逐条检查，第一条不合格就停下来提示
    QString message;
    if (id.isEmpty()) {
        message = QStringLiteral("编号不能为空。");
    } else if (!m_editMode && id.size() > 32) {
        message = QStringLiteral("编号长度不能超过 32 个字符。");
    } else if (name.isEmpty()) {
        message = QStringLiteral("姓名不能为空。");
    } else if (idCard.isEmpty()) {
        message = QStringLiteral("身份证号不能为空。");
    } else if (!QRegularExpression(QStringLiteral("^\\d{17}[\\dXx]$")).match(idCard).hasMatch()) {
        message = QStringLiteral("身份证号格式不正确，应为 18 位数字（末位可为 X）。");
    } else if (mobile.isEmpty()) {
        message = QStringLiteral("手机号不能为空。");
    } else if (!QRegularExpression(QStringLiteral("^1\\d{10}$")).match(mobile).hasMatch()) {
        message = QStringLiteral("手机号格式不正确，应为 11 位、以 1 开头的数字。");
    }

    if (!message.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("输入有误"), message);
        return;
    }

    accept();
}

void PatientEditDialog::onCancelClicked()
{
    reject();
}
