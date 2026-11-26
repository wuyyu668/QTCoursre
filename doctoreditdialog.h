#ifndef DOCTOREDITDIALOG_H
#define DOCTOREDITDIALOG_H

#include <QDialog>
#include <QList>
#include <QPair>
#include <QString>
#include <QVariantMap>

class QComboBox;
class QLabel;
class QLineEdit;

// 医生新增/修改对话框：编号、工号、姓名、所属科室
class DoctorEditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DoctorEditDialog(QWidget *parent = nullptr);

    // 传入科室列表（编号, 名称），下拉框里显示成“D01 内科”，实际保存编号
    void setDepartments(const QList<QPair<QString, QString>> &departments);

    void setDoctor(const QVariantMap &record);
    void setEditMode(bool edit);

    QVariantMap doctor() const;

private slots:
    void onSaveClicked();

private:
    QLineEdit *m_idEdit = nullptr;
    QLineEdit *m_noEdit = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_deptCombo = nullptr;
    QLabel *m_hintLabel = nullptr;
    bool m_editMode = false;
};

#endif // DOCTOREDITDIALOG_H
