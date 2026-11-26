#ifndef PATIENTEDITDIALOG_H
#define PATIENTEDITDIALOG_H

#include <QDialog>
#include <QVariantMap>

namespace Ui {
class PatientEditDialog;
}

// 患者信息录入/修改对话框：只负责收集与校验输入，真正的写库由患者页完成
class PatientEditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PatientEditDialog(QWidget *parent = nullptr);
    ~PatientEditDialog() override;

    void setPatient(const QVariantMap &record);   // 编辑时回填原记录
    void setEditMode(bool edit);                  // 编辑时不允许改主键
    QVariantMap patient() const;                  // 取回表单内容

private slots:
    void onSaveClicked();
    void onCancelClicked();

private:
    int calculateAge(const QDate &birthday) const;

    Ui::PatientEditDialog *ui;
    bool m_editMode = false;
    QString m_createdTimestamp;   // 编辑时保留原有建档时间
};

#endif // PATIENTEDITDIALOG_H
