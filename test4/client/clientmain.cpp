#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QTimer>
#include "clientwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // 命令行参数用于演示：--ip 127.0.0.1 --port 8023 --nick 张三 --auto
    QCommandLineParser parser;
    parser.addOption(QCommandLineOption(QStringList() << QStringLiteral("ip"),
                                        QStringLiteral("服务器地址"), QStringLiteral("ip"), QStringLiteral("127.0.0.1")));
    parser.addOption(QCommandLineOption(QStringList() << QStringLiteral("port"),
                                        QStringLiteral("监听端口"), QStringLiteral("port"), QStringLiteral("8023")));
    parser.addOption(QCommandLineOption(QStringList() << QStringLiteral("nick"),
                                        QStringLiteral("昵称"), QStringLiteral("nick")));
    parser.addOption(QCommandLineOption(QStringList() << QStringLiteral("auto"),
                                        QStringLiteral("演示模式：连接后自动登录并发送一条广播")));
    parser.addOption(QCommandLineOption(QStringList() << QStringLiteral("shot"),
                                        QStringLiteral("启动后把窗口保存为截图"), QStringLiteral("path")));
    parser.process(app);

    ClientWindow window;
    window.setServer(parser.value(QStringLiteral("ip")),
                     parser.value(QStringLiteral("port")).toUShort());
    window.setDemoLogin(parser.value(QStringLiteral("nick")),
                        parser.isSet(QStringLiteral("auto")));
    window.show();

    // 演示截图：等待其余客户端接入、消息渲染完成后，用 grab() 渲染自身窗口（不受遮挡影响）
    if (parser.isSet(QStringLiteral("shot"))) {
        const QString path = parser.value(QStringLiteral("shot"));
        QTimer::singleShot(2500, [&window, path] {
            window.grab().save(path);
        });
    }
    return app.exec();
}
