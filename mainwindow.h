#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

class QCloseEvent;
class QLabel;
class QTimer;
class QTextCharFormat;
class CodeEditor;
class FindDialog;
class ReplaceDialog;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// 主窗口：负责菜单、工具栏、编辑区和各个对话框之间的协调
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    // 关闭窗口前检查未保存的修改
    void closeEvent(QCloseEvent *event) override;

private slots:
    void newFile();
    void openFile();
    void showAboutDialog();
    void showFindDialog();
    void showReplaceDialog();
    void chooseFont();
    void chooseTextColor();
    void chooseBackgroundColor();
    void updateStatusBar();
    void updateActionStates();
    void updateWindowTitle();
    void autoSave();

private:
    bool saveFile();
    bool saveFileAs();
    bool maybeSave();                                   // 有修改时询问是否保存
    bool loadFile(const QString &fileName);
    bool writeFile(const QString &fileName, bool quiet = false);
    void setCurrentFile(const QString &fileName);
    void setupConnections();
    void applyCharFormat(const QTextCharFormat &format); // 选中则改选中，否则改全篇

    Ui::MainWindow *ui;
    CodeEditor *editor = nullptr;

    // 状态栏上的三块信息
    QLabel *positionLabel = nullptr;     // 行、列
    QLabel *charCountLabel = nullptr;    // 字符数
    QLabel *stateLabel = nullptr;        // 已保存 / 未保存

    QString currentFile;                 // 当前文件完整路径，空表示未命名

    FindDialog *findDialog = nullptr;
    ReplaceDialog *replaceDialog = nullptr;
    QTimer *autoSaveTimer = nullptr;     // 定时自动保存
};

#endif // MAINWINDOW_H
