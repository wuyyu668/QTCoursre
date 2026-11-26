#ifndef WELCOMEPAGE_H
#define WELCOMEPAGE_H

#include <QWidget>

class QLabel;
class QPushButton;

// 欢迎页：功能入口方块按钮，按登录账号的角色决定哪些入口可见
class WelcomePage : public QWidget
{
    Q_OBJECT

public:
    explicit WelcomePage(QWidget *parent = nullptr);

    void setUserName(const QString &name);

    // role 为 "admin" 时显示全部入口；"doctor" 只保留患者管理
    void setRole(const QString &role);

signals:
    void patientRequested();
    void doctorRequested();
    void departmentRequested();
    void historyRequested();

private:
    QLabel *m_greetingLabel = nullptr;
    QLabel *m_roleLabel = nullptr;
    QPushButton *m_departmentButton = nullptr;
    QPushButton *m_doctorButton = nullptr;
    QPushButton *m_patientButton = nullptr;
    QPushButton *m_historyButton = nullptr;
};

#endif // WELCOMEPAGE_H
