#include "clientworker.h"
#include "protocol.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QTcpSocket>

ClientWorker::ClientWorker(qintptr socketDesc, QObject *parent)
    : QObject(parent)
    , m_desc(socketDesc)
{}

ClientWorker::~ClientWorker()
{
    if (m_socket) {
        m_socket->deleteLater();
        m_socket = nullptr;
    }
}

quintptr ClientWorker::descriptor() const
{
    return m_desc;
}

QString ClientWorker::nickname() const
{
    return m_nickname;
}

void ClientWorker::start()
{
    // 在 Worker 所属线程内创建 socket，socket 的线程亲和就是本线程
    m_socket = new QTcpSocket();
    if (!m_socket->setSocketDescriptor(m_desc)) {
        emit logLine(QStringLiteral("socket 描述符无效：%1").arg(m_socket->errorString()));
        return;
    }

    connect(m_socket, &QTcpSocket::readyRead, this, &ClientWorker::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientWorker::onDisconnected);
}

void ClientWorker::sendBytes(const QByteArray &bytes)
{
    if (m_socket && m_socket->state() == QAbstractSocket::ConnectedState)
        m_socket->write(bytes);
}

void ClientWorker::finish()
{
    if (m_socket)
        m_socket->disconnectFromHost();
}

void ClientWorker::onReadyRead()
{
    m_buffer += m_socket->readAll();

    // 按换行分包：一条 JSON 一帧，避免粘包把两条消息拼在一起
    while (m_buffer.contains('\n')) {
        const int idx = m_buffer.indexOf('\n');
        const QString line = QString::fromUtf8(m_buffer.left(idx)).trimmed();
        m_buffer.remove(0, idx + 1);
        if (line.isEmpty())
            continue;

        const QJsonObject obj = Proto::parseLine(line);
        if (obj.isEmpty()) {
            emit logLine(QStringLiteral("收到无法解析的帧：%1").arg(line));
            continue;
        }

        const QString type = obj.value(QStringLiteral("type")).toString();
        if (type == Proto::TypeLogin) {
            m_nickname = obj.value(QStringLiteral("nickname")).toString().trimmed();
            emit loginReceived(m_desc, m_nickname);
        } else if (type == Proto::TypeMessage) {
            const QString text = obj.value(QStringLiteral("text")).toString();
            emit messageReceived(m_desc, m_nickname, text);
        } else if (type == Proto::TypePrivate) {
            const QString to = obj.value(QStringLiteral("to")).toString();
            const QString text = obj.value(QStringLiteral("text")).toString();
            emit privateReceived(m_desc, m_nickname, to, text);
        } else if (type == Proto::TypeLogout) {
            onDisconnected();
        }
    }
}

void ClientWorker::onDisconnected()
{
    // 主动退出或异常断开都会走到这里；通知主线程从在线列表移除
    emit disconnected(m_desc, m_nickname);
    if (m_socket) {
        m_socket->close();
        m_socket->deleteLater();
        m_socket = nullptr;
    }
}
