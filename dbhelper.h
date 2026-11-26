#ifndef DBHELPER_H
#define DBHELPER_H

#include <QSqlDatabase>
#include <QString>
#include <QStringList>

// 数据库访问的单例：整个程序只保留一条 SQLite 连接，避免多处 open 造成重复连接
class DbHelper
{
public:
    static DbHelper &instance();

    // 打开数据库；失败时把原因写进 errorMessage
    bool open(QString *errorMessage = nullptr);
    void close();
    QSqlDatabase database() const;
    bool isOpen() const;

    // 写一条操作日志到 History 表
    bool logEvent(const QString &userId, const QString &event);

    // 实际使用的数据库文件路径
    QString databasePath() const;
    // 找不到数据库时，把尝试过的候选路径列出来给用户看
    QStringList triedPaths() const;

private:
    DbHelper() = default;
    DbHelper(const DbHelper &) = delete;
    DbHelper &operator=(const DbHelper &) = delete;

    QString m_path;
    QString m_error;
};

#endif // DBHELPER_H
