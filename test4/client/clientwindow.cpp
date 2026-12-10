#include "clientwindow.h"
#include "protocol.h"

#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QStackedWidget>
#include <QTcpSocket>
#include <QTextBrowser>
#include <QVBoxLayout>

ClientWindow::ClientWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("聊天室客户端"));
    resize(860, 600);

    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::connected, this, &ClientWindow::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientWindow::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientWindow::onReadyRead);
    connect(m_socket, &QTcpSocket::errorOccurred, this, [this]() {
        appendLine(QStringLiteral("连接失败：%1").arg(m_socket->errorString()));
        showLoginPage();
    });

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // —— 顶部标题栏 ——
    auto *header = new QFrame(this);
    header->setFixedHeight(52);
    header->setObjectName(QStringLiteral("headerBar"));
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(20, 0, 20, 0);
    auto *title = new QLabel(QStringLiteral("袁潮城的聊天室（2024414290240）"), header);
    title->setObjectName(QStringLiteral("titleLabel"));
    headerLayout->addWidget(title);
    root->addWidget(header);

    m_stack = new QStackedWidget(this);
    root->addWidget(m_stack, 1);

    // —— 登录页 ——
    auto *loginPage = new QWidget();
    auto *loginOuter = new QVBoxLayout(loginPage);
    loginOuter->setContentsMargins(0, 40, 0, 0);

    auto *card = new QFrame(loginPage);
    card->setFixedWidth(380);
    card->setFrameShape(QFrame::NoFrame);
    auto *form = new QFormLayout(card);
    form->setLabelAlignment(Qt::AlignRight);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(14);

    m_editIp = new QLineEdit(QStringLiteral("127.0.0.1"), card);
    m_editNick = new QLineEdit(card);
    m_editNick->setPlaceholderText(QStringLiteral("输入昵称"));
    m_btnLogin = new QPushButton(QStringLiteral("登录聊天室"), card);
    m_btnLogin->setMinimumHeight(34);
    m_btnLogin->setCursor(Qt::PointingHandCursor);

    form->addRow(QStringLiteral("服务器地址："), m_editIp);
    form->addRow(QStringLiteral("昵　　　称："), m_editNick);
    form->addRow(QString(), m_btnLogin);

    loginOuter->addWidget(card, 0, Qt::AlignHCenter);
    m_stack->addWidget(loginPage);

    connect(m_btnLogin, &QPushButton::clicked, this, &ClientWindow::onConnectClicked);

    // —— 聊天页 ——
    auto *chatPage = new QWidget();
    auto *chatRoot = new QVBoxLayout(chatPage);
    chatRoot->setContentsMargins(20, 16, 20, 16);
    chatRoot->setSpacing(10);

    auto *middle = new QHBoxLayout();
    middle->setSpacing(10);
    m_browser = new QTextBrowser(chatPage);
    m_browser->setReadOnly(true);
    m_listUsers = new QListWidget(chatPage);
    m_listUsers->setFixedWidth(170);
    middle->addWidget(m_browser, 1);
    middle->addWidget(m_listUsers, 0);
    chatRoot->addLayout(middle, 1);

    auto *bottom = new QHBoxLayout();
    bottom->setSpacing(10);
    m_editInput = new QLineEdit(chatPage);
    m_editInput->setPlaceholderText(QStringLiteral("输入消息，回车发送"));
    m_btnSend = new QPushButton(QStringLiteral("发送"), chatPage);
    m_btnLogout = new QPushButton(QStringLiteral("退出"), chatPage);
    m_btnSend->setMinimumHeight(32);
    m_btnLogout->setMinimumHeight(32);
    bottom->addWidget(m_editInput, 1);
    bottom->addWidget(m_btnSend);
    bottom->addWidget(m_btnLogout);
    chatRoot->addLayout(bottom);

    m_stack->addWidget(chatPage);

    connect(m_btnSend, &QPushButton::clicked, this, &ClientWindow::onSendClicked);
    connect(m_btnLogout, &QPushButton::clicked, this, &ClientWindow::onLogoutClicked);
    connect(m_editInput, &QLineEdit::returnPressed, this, &ClientWindow::onSendClicked);
}

void ClientWindow::setServer(const QString &ip, quint16 port)
{
    m_serverIp = ip;
    m_port = port;
    m_editIp->setText(ip);
}

void ClientWindow::setDemoLogin(const QString &nick, bool autoSend)
{
    m_nickname = nick;
    m_autoSend = autoSend;
    m_editNick->setText(nick);
    // 演示模式：填好昵称后直接发起连接，无需手动点登录
    if (autoSend)
        onConnectClicked();
}

void ClientWindow::onConnectClicked()
{
    m_serverIp = m_editIp->text().trimmed();
    m_nickname = m_editNick->text().trimmed();
    if (m_serverIp.isEmpty() || m_nickname.isEmpty()) {
        appendLine(QStringLiteral("请填写服务器地址和昵称"));
        return;
    }

    m_socket->abort();
    m_socket->connectToHost(m_serverIp, m_port);
    m_btnLogin->setEnabled(false);
}

void ClientWindow::onConnected()
{
    sendFrame(Proto::buildLogin(m_nickname));
    showChatPage();
    appendLine(QStringLiteral("● 已连接到 %1:%2").arg(m_serverIp).arg(m_port));

    if (m_autoSend) {
        sendFrame(Proto::buildMessage(
            QStringLiteral("大家好，我是 %1").arg(m_nickname)));
    }
}

void ClientWindow::onDisconnected()
{
    appendLine(QStringLiteral("● 与服务器断开连接"));
    showLoginPage();
}

void ClientWindow::onReadyRead()
{
    m_buffer += m_socket->readAll();

    while (m_buffer.contains('\n')) {
        const int idx = m_buffer.indexOf('\n');
        const QString line = QString::fromUtf8(m_buffer.left(idx)).trimmed();
        m_buffer.remove(0, idx + 1);
        if (line.isEmpty())
            continue;

        const QJsonObject obj = Proto::parseLine(line);
        if (obj.isEmpty())
            continue;

        const QString type = obj.value(QStringLiteral("type")).toString();
        if (type == Proto::TypeMessage) {
            const QString sender = obj.value(QStringLiteral("sender")).toString();
            const QString text = obj.value(QStringLiteral("text")).toString();
            appendLine(QStringLiteral("%1：%2").arg(sender, text));
        } else if (type == Proto::TypePrivate) {
            const QString sender = obj.value(QStringLiteral("sender")).toString();
            const QString text = obj.value(QStringLiteral("text")).toString();
            appendLine(QStringLiteral("[私发] %1：%2").arg(sender, text));
        } else if (type == Proto::TypeNewUser) {
            const QString nick = obj.value(QStringLiteral("nickname")).toString();
            appendLine(QStringLiteral("● %1 进入聊天室").arg(nick));
        } else if (type == Proto::TypeLeave) {
            const QString nick = obj.value(QStringLiteral("nickname")).toString();
            appendLine(QStringLiteral("● %1 退出聊天室").arg(nick));
        } else if (type == Proto::TypeUserList) {
            const QJsonArray arr = obj.value(QStringLiteral("userlist")).toArray();
            QStringList users;
            for (const QJsonValue &v : arr)
                users.append(v.toString());
            refreshUserList(users);
        } else if (type == Proto::TypeSystem) {
            appendLine(QStringLiteral("系统：%1").arg(obj.value(QStringLiteral("text")).toString()));
        }
    }
}

void ClientWindow::onSendClicked()
{
    const QString text = m_editInput->text().trimmed();
    if (text.isEmpty())
        return;
    sendFrame(Proto::buildMessage(text));
    m_editInput->clear();
}

void ClientWindow::onLogoutClicked()
{
    QJsonObject logout;
    logout.insert(QStringLiteral("type"), Proto::TypeLogout);
    sendFrame(logout);
    m_socket->disconnectFromHost();
}

void ClientWindow::sendFrame(const QJsonObject &obj)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    m_socket->write(Proto::toLine(obj).toUtf8() + '\n');
}

void ClientWindow::appendLine(const QString &line)
{
    m_browser->append(line);
}

void ClientWindow::refreshUserList(const QStringList &users)
{
    m_listUsers->clear();
    m_listUsers->addItems(users);
}

void ClientWindow::showChatPage()
{
    m_stack->setCurrentIndex(1);
    m_btnLogin->setEnabled(true);
}

void ClientWindow::showLoginPage()
{
    m_stack->setCurrentIndex(0);
    m_btnLogin->setEnabled(true);
}
