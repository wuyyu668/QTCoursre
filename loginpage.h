#ifndef LOGINPAGE_H
#define LOGINPAGE_H

#include <QWidget>

namespace Ui {
class LoginPage;
}

// 登录页：校验 User 表里的用户名与密码
class LoginPage : public QWidget
{
    Q_OBJECT

public:
    explicit LoginPage(QWidget *parent = nullptr);
    ~LoginPage() override;

    // 数据库没连上时禁用登录，避免用户反复点按钮
    void setDatabaseAvailable(bool available);

signals:
    // 登录成功后把用户编号、姓名和角色一起交出去，主窗口按角色决定能看到哪些入口
    void loginSucceeded(const QString &userId, const QString &userName, const QString &role);

private slots:
    void onLoginClicked();
    void onRegisterClicked();

private:
    Ui::LoginPage *ui;
    bool m_dbAvailable = true;
};

#endif // LOGINPAGE_H
