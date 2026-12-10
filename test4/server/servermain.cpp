#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QTimer>
#include "serverwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QCommandLineParser parser;
    parser.addOption(QCommandLineOption(QStringList() << QStringLiteral("shot"),
                                        QStringLiteral("启动后把窗口保存为截图"), QStringLiteral("path")));
    parser.process(app);

    ServerWindow window;
    window.show();

    // 演示截图：等待各客户端接入、日志渲染完成后，用 grab() 渲染自身窗口（不受遮挡影响）
    if (parser.isSet(QStringLiteral("shot"))) {
        const QString path = parser.value(QStringLiteral("shot"));
        QTimer::singleShot(4000, [&window, path] {
            window.grab().save(path);
        });
    }
    return app.exec();
}
