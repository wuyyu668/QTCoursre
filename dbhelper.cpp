#include "dbhelper.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

DbHelper &DbHelper::instance()
{
    static DbHelper helper;   // C++11 起局部静态变量的初始化是线程安全的
    return helper;
}

QStringList DbHelper::triedPaths() const
{
    // 从可执行文件所在目录开始，向上最多找 4 层，
    // 这样无论 qmake 在源码目录里构建、还是 Qt Creator 用影子构建，都能定位到 database/hospital.db
    QStringList candidates;
    QDir dir(QCoreApplication::applicationDirPath());
    candidates << dir.filePath(QStringLiteral("database/hospital.db"));
    for (int level = 0; level < 4; ++level) {
        if (!dir.cdUp())
            break;
        candidates << dir.filePath(QStringLiteral("database/hospital.db"));
    }
    // 最后再看一眼进程的当前工作目录
    candidates << QDir(QDir::currentPath()).filePath(QStringLiteral("database/hospital.db"));
    return candidates;
}

QString DbHelper::databasePath() const
{
    return m_path;
}

bool DbHelper::open(QString *errorMessage)
{
    if (m_path.isEmpty()) {
        const QStringList candidates = triedPaths();
        for (const QString &candidate : candidates) {
            if (QFileInfo::exists(candidate)) {
                m_path = candidate;
                break;
            }
        }
        if (m_path.isEmpty())
            m_path = candidates.first();   // 找不到也记下来，报错时给用户看
    }

    QSqlDatabase db;
    if (QSqlDatabase::contains(QStringLiteral("hospital")))
        db = QSqlDatabase::database(QStringLiteral("hospital"), false);
    else
        db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("hospital"));

    db.setDatabaseName(m_path);

    if (!db.open()) {
        m_error = db.lastError().text();
        if (errorMessage)
            *errorMessage = m_error;
        qWarning() << "open database failed:" << m_path << m_error;
        return false;
    }

    // 打开后确认表在不在，空库或路径选错时能马上发现
    QSqlQuery check(db);
    if (!check.exec(QStringLiteral("SELECT COUNT(*) FROM User")) || !check.next()) {
        m_error = QStringLiteral("数据库里没有 User 表：%1").arg(check.lastError().text());
        if (errorMessage)
            *errorMessage = m_error;
        db.close();
        return false;
    }
    return true;
}

void DbHelper::close()
{
    if (QSqlDatabase::contains(QStringLiteral("hospital"))) {
        QSqlDatabase db = QSqlDatabase::database(QStringLiteral("hospital"), false);
        if (db.isOpen())
            db.close();
    }
}

QSqlDatabase DbHelper::database() const
{
    // 连接对象在第一次取用时就登记好，这样页面构造阶段拿到的就是命名连接
    if (!QSqlDatabase::contains(QStringLiteral("hospital")))
        QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("hospital"));
    return QSqlDatabase::database(QStringLiteral("hospital"), false);
}

bool DbHelper::isOpen() const
{
    return database().isOpen();
}

bool DbHelper::logEvent(const QString &userId, const QString &event)
{
    QSqlDatabase db = database();
    if (!db.isOpen())
        return false;

    QSqlQuery query(db);
    query.prepare(QStringLiteral(
        "INSERT INTO History (ID, USER_ID, EVENT, TIMESTAMP) VALUES (?, ?, ?, ?)"));
    query.addBindValue(QUuid::createUuid().toString(QUuid::WithoutBraces).left(12));
    query.addBindValue(userId);
    query.addBindValue(event);
    query.addBindValue(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    if (!query.exec()) {
        qWarning() << "log event failed:" << query.lastError().text();
        return false;
    }
    return true;
}
