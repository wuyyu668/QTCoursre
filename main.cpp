#include "mainwindow.h"

#include <QApplication>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("医院诊疗系统"));
    QApplication::setOrganizationName(QStringLiteral("DGUT"));

    // 驱动没加载就不必继续往下走，先把原因告诉用户
    if (!QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE"))) {
        QMessageBox::critical(nullptr, QStringLiteral("数据库驱动缺失"),
                              QStringLiteral("没有找到 QSQLITE 驱动，请检查 Qt 的 sqldrivers 插件目录。"));
        return 1;
    }

    MainWindow w;
    w.show();

    // 截图辅助：设置 TEST3_CAPTURE 环境变量后，程序自动走一遍界面并保存 PNG
    const QString captureDir = qEnvironmentVariable("TEST3_CAPTURE");
    if (!captureDir.isEmpty()) {
        QTimer::singleShot(800, &w, [&w, captureDir]() {
            w.captureForReport(captureDir);
            QTimer::singleShot(200, qApp, []() { QCoreApplication::quit(); });
        });
    }
    return a.exec();
}
