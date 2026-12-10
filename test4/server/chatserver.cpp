#include "chatserver.h"
#include "clientworker.h"
#include "protocol.h"

#include <QJsonObject>
#include <QTcpServer>
#include <QThread>

ChatServer::ChatServer(QObject *parent) : QTcpServer(parent) {}

bool ChatServer::start(quint16 port)
{
    if (isListening())
        close();

    // 新连接在重写的 incomingConnection 虚函数里接管
    if (!listen(QHostAddress::Any, port)) {
        emit logLine(QStringLiteral("监听端口 %1 失败：%2").arg(port).arg(errorString()));
        return false;
    }
    emit logLine(QStringLiteral("服务器已启动，监听端口 %1").arg(port));
    return true;
}

void ChatServer::stop()
{
    close();
    for (auto *w : m_workers)
        w->finish();
    emit logLine(QStringLiteral("服务器已停止"));
}

bool ChatServer::isListening() const
{
    return QTcpServer::isListening();
}

quint16 ChatServer::port() const
{
    return serverPort();
}

void ChatServer::incomingConnection(qintptr socketDesc)
{
    // 重写 QTcpServer 虚函数：直接拿到描述符，交给新线程上的 Worker
    setupConnection(socketDesc);
}

void ChatServer::setupConnection(qintptr desc)
{
    QThread *thread = new QThread();
    auto *worker = new ClientWorker(desc);
    worker->moveToThread(thread);

    // 线程启动后由 Worker 在本线程内创建 socket
    connect(thread, &QThread::started, worker, &ClientWorker::start);

    // Worker -> 主线程：收发与断线事件，走队列连接
    connect(worker, &ClientWorker::loginReceived, this, &ChatServer::onWorkerLogin);
    connect(worker, &ClientWorker::messageReceived, this, &ChatServer::onWorkerMessage);
    connect(worker, &ClientWorker::privateReceived, this, &ChatServer::onWorkerPrivate);
    connect(worker, &ClientWorker::disconnected, this, &ChatServer::onWorkerDisconnected);
    connect(worker, &ClientWorker::logLine, this, &ChatServer::logLine);

    // 主线程 -> Worker 线程：广播帧由各 Worker 线程各自 write
    connect(this, &ChatServer::frameToAll, worker, &ClientWorker::sendBytes);

    // 断线后退出线程，对象由 finished 信号回收
    connect(worker, &ClientWorker::disconnected, thread, &QThread::quit);
    connect(thread, &QThread::finished, worker, &ClientWorker::deleteLater);
    connect(thread, &QThread::finished, thread, &QThread::deleteLater);

    m_mutex.lock();
    m_workers.insert(desc, worker);
    m_mutex.unlock();

    thread->start();
}

void ChatServer::onWorkerLogin(quintptr desc, const QString &nickname)
{
    const QString nick = uniqueNick(nickname);
    m_mutex.lock();
    m_nicknames.insert(desc, nick);
    m_mutex.unlock();

    QJsonObject newuser;
    newuser.insert(QStringLiteral("type"), Proto::TypeNewUser);
    newuser.insert(QStringLiteral("nickname"), nick);
    broadcast(newuser);
    sendUserList();
    emit logLine(QStringLiteral("新用户进入：%1").arg(nick));
}

void ChatServer::onWorkerMessage(quintptr desc, const QString &/*sender*/, const QString &text)
{
    m_mutex.lock();
    const QString sender = m_nicknames.value(desc);
    m_mutex.unlock();
    if (sender.isEmpty() || text.isEmpty())
        return;

    broadcast(Proto::buildServerMessage(sender, text));
    emit logLine(QStringLiteral("广播：%1 -> %2").arg(sender, text));
}

void ChatServer::onWorkerPrivate(quintptr desc, const QString &/*senderRaw*/,
                                 const QString &to, const QString &text)
{
    m_mutex.lock();
    const QString sender = m_nicknames.value(desc);
    ClientWorker *target = nullptr;
    for (auto it = m_workers.begin(); it != m_workers.end(); ++it) {
        if (m_nicknames.value(it.key()) == to) {
            target = it.value();
            break;
        }
    }
    ClientWorker *self = m_workers.value(desc);
    m_mutex.unlock();

    QJsonObject priv;
    priv.insert(QStringLiteral("type"), Proto::TypePrivate);
    priv.insert(QStringLiteral("sender"), sender);
    priv.insert(QStringLiteral("text"), text);

    if (target) {
        sendToWorker(target, Proto::toLine(priv).toUtf8() + '\n');
        emit logLine(QStringLiteral("私发：%1 -> %2：%3").arg(sender, to, text));
    } else {
        QJsonObject miss;
        miss.insert(QStringLiteral("type"), Proto::TypeSystem);
        miss.insert(QStringLiteral("text"), QStringLiteral("用户 %1 不在线，私发失败").arg(to));
        sendToWorker(self, Proto::toLine(miss).toUtf8() + '\n');
    }
}

void ChatServer::onWorkerDisconnected(quintptr desc, const QString &/*nickname*/)
{
    m_mutex.lock();
    const QString leaveNick = m_nicknames.value(desc);
    m_nicknames.remove(desc);
    m_workers.remove(desc);
    m_mutex.unlock();

    if (!leaveNick.isEmpty()) {
        QJsonObject leave;
        leave.insert(QStringLiteral("type"), Proto::TypeLeave);
        leave.insert(QStringLiteral("nickname"), leaveNick);
        broadcast(leave);
        sendUserList();
        emit logLine(QStringLiteral("用户退出：%1").arg(leaveNick));
    }
}

void ChatServer::broadcast(const QJsonObject &msg)
{
    const QByteArray frame = Proto::toLine(msg).toUtf8() + '\n';
    // 一次 emit，所有在线 Worker 槽各收一份并各自 write
    emit frameToAll(frame);
}

void ChatServer::sendToWorker(ClientWorker *worker, const QByteArray &bytes)
{
    if (!worker)
        return;
    // 跨线程调用：把写入动作排到 Worker 所属线程执行
    QMetaObject::invokeMethod(worker, "sendBytes", Qt::QueuedConnection,
                              Q_ARG(QByteArray, bytes));
}

void ChatServer::sendUserList()
{
    m_mutex.lock();
    const QStringList users = m_nicknames.values();
    m_mutex.unlock();
    broadcast(Proto::buildUserList(users));
}

QString ChatServer::uniqueNick(const QString &base)
{
    QString n = base.trimmed();
    if (n.isEmpty())
        n = QStringLiteral("匿名用户");
    QString candidate = n;
    int i = 1;
    while (m_nicknames.values().contains(candidate)) {
        candidate = n + QString::number(i);
        ++i;
    }
    return candidate;
}
