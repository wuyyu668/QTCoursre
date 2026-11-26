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
    void loginSucceeded(const QString &userId, const QString &userName);

private slots:
    void onLoginClicked();
    void onRegisterClicked();

private:
    Ui::LoginPage *ui;
    bool m_dbAvailable = true;
};

#endif // LOGINPAGE_H
