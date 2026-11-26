#include "loginpage.h"

#include "dbhelper.h"
#include "ui_loginpage.h"

#include <QBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

LoginPage::LoginPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::LoginPage)
{
    ui->setupUi(this);

    // 标题下面补一行技术栈说明：既交代了本实验用的模块，也把标题和表单之间的空白填住
    QLabel *subtitle = new QLabel(QStringLiteral("QtSQL · SQLite · View-Model"), this);
    subtitle->setObjectName(QStringLiteral("labelSubtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    if (QBoxLayout *root = qobject_cast<QBoxLayout *>(layout())) {
        const int titleIndex = root->indexOf(ui->labelTitle);
        root->insertWidget(titleIndex + 1, subtitle);
    }

    connect(ui->btnLogin, &QPushButton::clicked, this, &LoginPage::onLoginClicked);
    connect(ui->btnRegister, &QPushButton::clicked, this, &LoginPage::onRegisterClicked);
    // 两个输入框里按回车都当作点登录
    connect(ui->editUsername, &QLineEdit::returnPressed, this, &LoginPage::onLoginClicked);
    connect(ui->editPassword, &QLineEdit::returnPressed, this, &LoginPage::onLoginClicked);

    ui->editUsername->setFocus();
}

LoginPage::~LoginPage()
{
    delete ui;
}

void LoginPage::setDatabaseAvailable(bool available)
{
    m_dbAvailable = available;
    ui->btnLogin->setEnabled(available);
    ui->btnRegister->setEnabled(available);
    if (!available)
        ui->btnLogin->setToolTip(QStringLiteral("数据库不可用，登录已禁用"));
}

void LoginPage::onLoginClicked()
{
    const QString username = ui->editUsername->text().trimmed();
    const QString password = ui->editPassword->text();

    // 空输入先拦下来，不往数据库发请求
    if (username.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请输入用户名。"));
        ui->editUsername->setFocus();
        return;
    }
    if (password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请输入密码。"));
        ui->editPassword->setFocus();
        return;
    }
    if (!m_dbAvailable || !DbHelper::instance().isOpen()) {
        QMessageBox::critical(this, QStringLiteral("数据库不可用"),
                              QStringLiteral("数据库没有连接上，无法校验登录信息。"));
        return;
    }

    QSqlQuery query(DbHelper::instance().database());
    query.prepare(QStringLiteral(
        "SELECT ID, FULLNAME, ROLE FROM User WHERE USERNAME = ? AND PASSWORD = ?"));
    query.addBindValue(username);
    query.addBindValue(password);

    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"), query.lastError().text());
        return;
    }

    if (!query.next()) {
        // 不区分"用户不存在"和"密码错误"，避免泄露账号是否存在
        QMessageBox::warning(this, QStringLiteral("登录失败"),
                             QStringLiteral("用户名或密码错误，请重新输入。"));
        ui->editPassword->clear();
        ui->editPassword->setFocus();
        return;
    }

    const QString userId = query.value(0).toString();
    const QString fullName = query.value(1).toString();
    QString role = query.value(2).toString().trimmed().toLower();
    if (role != QStringLiteral("admin"))
        role = QStringLiteral("doctor");   // 库里写了别的值也按最低权限处理
    ui->editPassword->clear();
    emit loginSucceeded(userId, fullName, role);
}

void LoginPage::onRegisterClicked()
{
    if (!m_dbAvailable || !DbHelper::instance().isOpen()) {
        QMessageBox::critical(this, QStringLiteral("数据库不可用"),
                              QStringLiteral("数据库没有连接上，无法注册账号。"));
        return;
    }

    bool ok = false;
    const QString fullName = QInputDialog::getText(this, QStringLiteral("注册账号"),
                                                   QStringLiteral("真实姓名："),
                                                   QLineEdit::Normal, QString(), &ok);
    if (!ok || fullName.trimmed().isEmpty())
        return;

    const QString username = QInputDialog::getText(this, QStringLiteral("注册账号"),
                                                   QStringLiteral("登录用户名："),
                                                   QLineEdit::Normal, QString(), &ok);
    if (!ok || username.trimmed().isEmpty())
        return;

    const QString password = QInputDialog::getText(this, QStringLiteral("注册账号"),
                                                   QStringLiteral("登录密码（至少 6 位）："),
                                                   QLineEdit::Password, QString(), &ok);
    if (!ok)
        return;
    if (password.length() < 6) {
        QMessageBox::warning(this, QStringLiteral("注册失败"),
                             QStringLiteral("密码至少 6 位，请重新注册。"));
        return;
    }

    QSqlQuery dup(DbHelper::instance().database());
    dup.prepare(QStringLiteral("SELECT COUNT(*) FROM User WHERE USERNAME = ?"));
    dup.addBindValue(username.trimmed());
    if (dup.exec() && dup.next() && dup.value(0).toInt() > 0) {
        QMessageBox::warning(this, QStringLiteral("注册失败"),
                             QStringLiteral("用户名“%1”已被占用。").arg(username.trimmed()));
        return;
    }

    QSqlQuery insert(DbHelper::instance().database());
    insert.prepare(QStringLiteral(
        "INSERT INTO User (ID, FULLNAME, USERNAME, PASSWORD, ROLE) VALUES (?, ?, ?, ?, ?)"));
    insert.addBindValue(QUuid::createUuid().toString(QUuid::WithoutBraces).left(28));
    insert.addBindValue(fullName.trimmed());
    insert.addBindValue(username.trimmed());
    insert.addBindValue(password);
    insert.addBindValue(QStringLiteral("doctor"));   // 自助注册的账号一律是医生角色

    if (!insert.exec()) {
        QMessageBox::critical(this, QStringLiteral("注册失败"), insert.lastError().text());
        return;
    }

    DbHelper::instance().logEvent(QStringLiteral("system"),
                                  QStringLiteral("注册账号：%1").arg(username.trimmed()));
    QMessageBox::information(this, QStringLiteral("注册成功"),
                             QStringLiteral("账号已创建，现在可以直接登录。"));
    ui->editUsername->setText(username.trimmed());
    ui->editPassword->clear();
    ui->editPassword->setFocus();
}
