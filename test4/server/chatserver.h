#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QHash>
#include <QMutex>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QJsonObject>
#include <QTcpServer>

class ClientWorker;
class QThread;

// 聊天室服务器：继承 QTcpServer，每个连接交给独立线程上的 ClientWorker。
// 在线用户列表由主线程持有，跨线程访问时用 QMutex 保护；
// 发数据一律通过 deliver 信号转到对应 Worker 线程发送。
class ChatServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr);

    bool start(quint16 port);
    void stop();
    bool isListening() const;
    quint16 port() const;

public slots:
    void onWorkerLogin(quintptr desc, const QString &nickname);
    void onWorkerMessage(quintptr desc, const QString &sender, const QString &text);
    void onWorkerPrivate(quintptr desc, const QString &sender, const QString &to, const QString &text);
    void onWorkerDisconnected(quintptr desc, const QString &nickname);

signals:
    void logLine(const QString &line);
    // 广播帧：所有在线 Worker 线程各自 write 一份
    void frameToAll(const QByteArray &bytes);

protected:
    void incomingConnection(qintptr socketDesc) override;

private:
    void setupConnection(qintptr socketDesc);
    void broadcast(const QJsonObject &msg);
    void sendToWorker(ClientWorker *worker, const QByteArray &bytes);
    void sendUserList();
    QString uniqueNick(const QString &base);

    QMutex m_mutex;
    QHash<quintptr, ClientWorker *> m_workers;
    QHash<quintptr, QString> m_nicknames;
};

#endif // CHATSERVER_H
