#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

// 聊天室统一的 JSON 行协议：每条消息占一行，末尾以 \n 结束，
// 两端都按换行分包，避免一条 TCP 报文里粘多条消息。
namespace Proto {

// —— 消息类型（客户端 -> 服务器）——
const QString TypeLogin = QStringLiteral("login");
const QString TypeMessage = QStringLiteral("message");
const QString TypePrivate = QStringLiteral("private");
const QString TypeLogout = QStringLiteral("logout");

// —— 消息类型（服务器 -> 客户端）——
const QString TypeLoginOk = QStringLiteral("login_ok");
const QString TypeNewUser = QStringLiteral("newuser");
const QString TypeLeave = QStringLiteral("leave");
const QString TypeUserList = QStringLiteral("userlist");
const QString TypeSystem = QStringLiteral("system");

// 把 JSON 对象压缩成一行，作为待发送的文本帧
inline QString toLine(const QJsonObject &obj)
{
    return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

// 解析一行文本成 JSON 对象；解析失败返回空对象，调用方按空对象忽略
inline QJsonObject parseLine(const QString &line)
{
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return QJsonObject();
    return doc.object();
}

// 客户端登录帧
inline QJsonObject buildLogin(const QString &nickname)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("type"), TypeLogin);
    obj.insert(QStringLiteral("nickname"), nickname);
    return obj;
}

// 客户端广播帧
inline QJsonObject buildMessage(const QString &text)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("type"), TypeMessage);
    obj.insert(QStringLiteral("text"), text);
    return obj;
}

// 客户端私发帧（通过服务器中转，选做）
inline QJsonObject buildPrivate(const QString &to, const QString &text)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("type"), TypePrivate);
    obj.insert(QStringLiteral("to"), to);
    obj.insert(QStringLiteral("text"), text);
    return obj;
}

// 服务器广播帧：sender 为发言者昵称
inline QJsonObject buildServerMessage(const QString &sender, const QString &text)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("type"), TypeMessage);
    obj.insert(QStringLiteral("sender"), sender);
    obj.insert(QStringLiteral("text"), text);
    return obj;
}

// 服务器在线用户列表帧
inline QJsonObject buildUserList(const QStringList &users)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("type"), TypeUserList);
    QJsonArray arr;
    for (const QString &u : users)
        arr.append(u);
    obj.insert(QStringLiteral("userlist"), arr);
    return obj;
}

} // namespace Proto

#endif // PROTOCOL_H
