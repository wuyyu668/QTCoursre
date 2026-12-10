#include "serverwindow.h"
#include "chatserver.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>

ServerWindow::ServerWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("聊天室服务器"));
    resize(760, 560);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 16);
    root->setSpacing(10);

    // —— 顶部：状态、端口、启停按钮 ——
    auto *top = new QHBoxLayout();
    top->setSpacing(10);

    m_stateLabel = new QLabel(QStringLiteral("状态：未启动"), this);
    m_stateLabel->setObjectName(QStringLiteral("stateLabel"));

    auto *portLabel = new QLabel(QStringLiteral("监听端口："), this);
    m_portEdit = new QLineEdit(QStringLiteral("8023"), this);
    m_portEdit->setFixedWidth(90);

    m_toggleButton = new QPushButton(QStringLiteral("启动服务器"), this);
    m_toggleButton->setMinimumHeight(32);
    m_toggleButton->setCursor(Qt::PointingHandCursor);

    top->addWidget(m_stateLabel);
    top->addStretch();
    top->addWidget(portLabel);
    top->addWidget(m_portEdit);
    top->addWidget(m_toggleButton);
    root->addLayout(top);

    // —— 中间：服务器日志 ——
    m_logView = new QTextEdit(this);
    m_logView->setReadOnly(true);
    m_logView->setPlaceholderText(QStringLiteral("服务器日志将显示在这里……"));
    root->addWidget(m_logView, 1);

    m_server = new ChatServer(this);
    connect(m_server, &ChatServer::logLine, this, &ServerWindow::appendLog);
    connect(m_toggleButton, &QPushButton::clicked, this, &ServerWindow::onToggleServer);

    // 窗口打开后自动监听默认端口，便于直接演示
    onToggleServer();
}

void ServerWindow::onToggleServer()
{
    if (m_server->isListening()) {
        m_server->stop();
        m_stateLabel->setText(QStringLiteral("状态：已停止"));
        m_toggleButton->setText(QStringLiteral("启动服务器"));
        m_portEdit->setEnabled(true);
        return;
    }

    bool ok = false;
    const quint16 port = m_portEdit->text().trimmed().toUShort(&ok);
    if (!ok || port == 0) {
        appendLog(QStringLiteral("端口号无效，请输入 1~65535 之间的整数"));
        return;
    }

    if (m_server->start(port)) {
        m_stateLabel->setText(QStringLiteral("状态：监听中（端口 %1）").arg(port));
        m_toggleButton->setText(QStringLiteral("停止服务器"));
        m_portEdit->setEnabled(false);
    }
}

void ServerWindow::appendLog(const QString &line)
{
    m_logView->append(line);
}
