#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QString>
#include <QStringList>
#include <QWidget>

class QTcpSocket;
class QLineEdit;
class QPushButton;
class QTextBrowser;
class QListWidget;
class QStackedWidget;

// 客户端窗口：登录页与聊天页两态，QTcpSocket 异步收发，断连与连接失败都有明确提示。
class ClientWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ClientWindow(QWidget *parent = nullptr);

    void setServer(const QString &ip, quint16 port);
    // 命令行演示模式：填好昵称，连接成功后自动登录并自动发一条广播
    void setDemoLogin(const QString &nick, bool autoSend);

private slots:
    void onConnectClicked();
    void onSendClicked();
    void onLogoutClicked();
    void onConnected();
    void onDisconnected();
    void onReadyRead();

private:
    void appendLine(const QString &line);
    void refreshUserList(const QStringList &users);
    void sendFrame(const QJsonObject &obj);
    void showChatPage();
    void showLoginPage();

    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;
    QString m_serverIp;
    quint16 m_port = 8023;
    QString m_nickname;
    bool m_autoSend = false;

    QStackedWidget *m_stack = nullptr;
    QLineEdit *m_editIp = nullptr;
    QLineEdit *m_editNick = nullptr;
    QPushButton *m_btnLogin = nullptr;
    QTextBrowser *m_browser = nullptr;
    QListWidget *m_listUsers = nullptr;
    QLineEdit *m_editInput = nullptr;
    QPushButton *m_btnSend = nullptr;
    QPushButton *m_btnLogout = nullptr;
};

#endif // CLIENTWINDOW_H
