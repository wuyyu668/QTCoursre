#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QWidget>

class ChatServer;
class QLabel;
class QLineEdit;
class QTextEdit;
class QPushButton;

// 服务器窗口：显示服务状态、端口和实时日志，按钮在“启动服务器 / 停止服务器”之间切换
class ServerWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ServerWindow(QWidget *parent = nullptr);

private slots:
    void onToggleServer();
    void appendLog(const QString &line);

private:
    ChatServer *m_server = nullptr;
    QLabel *m_stateLabel = nullptr;
    QLineEdit *m_portEdit = nullptr;
    QTextEdit *m_logView = nullptr;
    QPushButton *m_toggleButton = nullptr;
};

#endif // SERVERWINDOW_H
