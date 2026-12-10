#ifndef CLIENTWORKER_H
#define CLIENTWORKER_H

#include <QObject>
#include <QString>

class QTcpSocket;

// 每个客户端连接对应一个 ClientWorker，被 move 到独立 QThread 中运行。
// socket 只能在它所属的线程里创建、读写和析构；主线程（ChatServer）
// 不直接操作 socket，只通过信号把字节帧交给 Worker 线程发送。
class ClientWorker : public QObject
{
    Q_OBJECT
public:
    explicit ClientWorker(qintptr socketDesc, QObject *parent = nullptr);
    ~ClientWorker() override;

    quintptr descriptor() const;
    QString nickname() const;

public slots:
    // 线程启动后调用：在本线程内创建 socket 并挂上描述符
    void start();
    // 收到服务器要广播的字节帧，在本线程内 write
    void sendBytes(const QByteArray &bytes);
    // 主动断开，准备退出线程
    void finish();

signals:
    void loginReceived(quintptr desc, const QString &nickname);
    void messageReceived(quintptr desc, const QString &sender, const QString &text);
    void privateReceived(quintptr desc, const QString &sender, const QString &to, const QString &text);
    void disconnected(quintptr desc, const QString &nickname);
    void logLine(const QString &line);

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    qintptr m_desc;
    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;
    QString m_nickname;
};

#endif // CLIENTWORKER_H
