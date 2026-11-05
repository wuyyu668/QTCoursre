#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "aboutdialog.h"
#include "codeeditor.h"
#include "finddialog.h"
#include "replacedialog.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QColorDialog>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDialog>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QMessageBox>
#include <QStatusBar>
#include <QTextBlock>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTimer>
#include <QToolBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    editor = ui->editor;

    // 工具栏按功能分组，用分隔线把四组动作隔开
    ui->mainToolBar->insertSeparator(ui->actionUndo);
    ui->mainToolBar->insertSeparator(ui->actionFind);
    ui->mainToolBar->insertSeparator(ui->actionFontColor);

    // 菜单内部也用分隔线分组
    ui->menuFile->insertSeparator(ui->actionExit);
    ui->menuEdit->insertSeparator(ui->actionCut);
    ui->menuEdit->insertSeparator(ui->actionSelectAll);
    ui->menuEdit->insertSeparator(ui->actionFind);
    ui->menuFormat->insertSeparator(ui->actionWordWrap);

    // 状态栏放三块常驻信息
    positionLabel = new QLabel(this);
    charCountLabel = new QLabel(this);
    stateLabel = new QLabel(this);
    positionLabel->setMinimumWidth(130);
    charCountLabel->setMinimumWidth(120);
    stateLabel->setMinimumWidth(80);
    ui->statusbar->addWidget(positionLabel);
    ui->statusbar->addPermanentWidget(charCountLabel);
    ui->statusbar->addPermanentWidget(stateLabel);

    setupConnections();

    // 初始状态：显示行号、不自动换行
    editor->setLineNumbersVisible(true);
    editor->setLineWrapMode(QPlainTextEdit::NoWrap);

    // 定时自动保存：每 60 秒检查一次，只有勾选了才真正启动
    autoSaveTimer = new QTimer(this);
    autoSaveTimer->setInterval(60000);
    connect(autoSaveTimer, &QTimer::timeout, this, &MainWindow::autoSave);

    setCurrentFile(QString());
    updateStatusBar();
    updateActionStates();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupConnections()
{
    // 文件类动作
    connect(ui->actionNew, &QAction::triggered, this, &MainWindow::newFile);
    connect(ui->actionOpen, &QAction::triggered, this, &MainWindow::openFile);
    connect(ui->actionSave, &QAction::triggered, this, [this]() { saveFile(); });
    connect(ui->actionSaveAs, &QAction::triggered, this, [this]() { saveFileAs(); });
    connect(ui->actionExit, &QAction::triggered, this, &QWidget::close);

    // 编辑类动作，直接复用 QPlainTextEdit 自带的槽函数
    connect(ui->actionUndo, &QAction::triggered, editor, &QPlainTextEdit::undo);
    connect(ui->actionRedo, &QAction::triggered, editor, &QPlainTextEdit::redo);
    connect(ui->actionCut, &QAction::triggered, editor, &QPlainTextEdit::cut);
    connect(ui->actionCopy, &QAction::triggered, editor, &QPlainTextEdit::copy);
    connect(ui->actionPaste, &QAction::triggered, editor, &QPlainTextEdit::paste);
    connect(ui->actionSelectAll, &QAction::triggered, editor, &QPlainTextEdit::selectAll);

    // 查找、替换、关于三个对话框
    connect(ui->actionFind, &QAction::triggered, this, &MainWindow::showFindDialog);
    connect(ui->actionReplace, &QAction::triggered, this, &MainWindow::showReplaceDialog);
    connect(ui->actionAbout, &QAction::triggered, this, &MainWindow::showAboutDialog);

    // 格式类动作
    connect(ui->actionFont, &QAction::triggered, this, &MainWindow::chooseFont);
    connect(ui->actionFontColor, &QAction::triggered, this, &MainWindow::chooseTextColor);
    connect(ui->actionBackgroundColor, &QAction::triggered, this, &MainWindow::chooseBackgroundColor);

    connect(ui->actionWordWrap, &QAction::toggled, this, [this](bool checked) {
        editor->setLineWrapMode(checked ? QPlainTextEdit::WidgetWidth
                                        : QPlainTextEdit::NoWrap);
    });

    // 查看类动作：显示/隐藏工具栏、状态栏、行号
    connect(ui->actionToolBar, &QAction::toggled, ui->mainToolBar, &QWidget::setVisible);
    connect(ui->actionStatusBar, &QAction::toggled, ui->statusbar, &QWidget::setVisible);
    connect(ui->actionLineNumbers, &QAction::toggled, this, [this](bool checked) {
        editor->setLineNumbersVisible(checked);
    });

    // 定时自动保存开关
    connect(ui->actionAutoSave, &QAction::toggled, this, [this](bool checked) {
        if (checked) {
            autoSaveTimer->start();
            statusBar()->showMessage(QStringLiteral("已开启定时自动保存（每 60 秒）"), 3000);
        } else {
            autoSaveTimer->stop();
            statusBar()->showMessage(QStringLiteral("已关闭定时自动保存"), 3000);
        }
    });

    // 撤销、重做是否可用，直接听文档的信号
    connect(editor->document(), &QTextDocument::undoAvailable, ui->actionUndo, &QAction::setEnabled);
    connect(editor->document(), &QTextDocument::redoAvailable, ui->actionRedo, &QAction::setEnabled);

    // 有选中内容时剪切、复制才可用；剪贴板内容变化时粘贴可用性跟着变
    connect(editor, &QPlainTextEdit::copyAvailable, this, &MainWindow::updateActionStates);
    connect(QApplication::clipboard(), &QClipboard::dataChanged, this, &MainWindow::updateActionStates);
    connect(editor, &QPlainTextEdit::cursorPositionChanged, this, &MainWindow::updateActionStates);

    // 状态栏和标题栏随光标、文本、修改状态刷新
    connect(editor, &QPlainTextEdit::cursorPositionChanged, this, &MainWindow::updateStatusBar);
    connect(editor, &QPlainTextEdit::textChanged, this, &MainWindow::updateStatusBar);
    connect(editor->document(), &QTextDocument::modificationChanged, this, [this](bool) {
        updateWindowTitle();
        updateStatusBar();
    });
}

void MainWindow::updateWindowTitle()
{
    const QString name = currentFile.isEmpty() ? QStringLiteral("未命名")
                                               : QFileInfo(currentFile).fileName();
    // [*] 是 Qt 的占位符，由 setWindowModified 决定是否显示星号
    setWindowTitle(QStringLiteral("%1[*] - 简单文本编辑器").arg(name));
    setWindowModified(editor->document()->isModified());
}

void MainWindow::setCurrentFile(const QString &fileName)
{
    currentFile = fileName;
    editor->document()->setModified(false);
    updateWindowTitle();
}

void MainWindow::updateStatusBar()
{
    const QTextCursor cursor = editor->textCursor();
    positionLabel->setText(QStringLiteral("行 %1，列 %2")
                               .arg(cursor.blockNumber() + 1)
                               .arg(cursor.columnNumber() + 1));
    charCountLabel->setText(QStringLiteral("字符数：%1").arg(editor->toPlainText().size()));
    stateLabel->setText(editor->document()->isModified() ? QStringLiteral("未保存")
                                                         : QStringLiteral("已保存"));
}

void MainWindow::updateActionStates()
{
    const bool hasSelection = editor->textCursor().hasSelection();
    ui->actionCut->setEnabled(hasSelection);
    ui->actionCopy->setEnabled(hasSelection);

    const QMimeData *mime = QApplication::clipboard()->mimeData();
    ui->actionPaste->setEnabled(mime != nullptr && mime->hasText());

    ui->actionUndo->setEnabled(editor->document()->isUndoAvailable());
    ui->actionRedo->setEnabled(editor->document()->isRedoAvailable());
}

bool MainWindow::maybeSave()
{
    if (!editor->document()->isModified())
        return true;

    const QMessageBox::StandardButton ret = QMessageBox::warning(
        this, QStringLiteral("保存修改"),
        QStringLiteral("文档已被修改，是否保存更改？"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);

    if (ret == QMessageBox::Save)
        return saveFile();
    if (ret == QMessageBox::Cancel)
        return false;
    return true;    // 选择“不保存”直接放弃修改
}

void MainWindow::newFile()
{
    if (!maybeSave())
        return;

    editor->clear();
    setCurrentFile(QString());
    updateStatusBar();
    statusBar()->showMessage(QStringLiteral("已新建空白文档"), 2000);
}

void MainWindow::openFile()
{
    if (!maybeSave())
        return;

    const QString fileName = QFileDialog::getOpenFileName(
        this, QStringLiteral("打开文件"), QString(),
        QStringLiteral("文本文件 (*.txt *.cpp *.h *.md *.log);;所有文件 (*)"));
    if (fileName.isEmpty()) {
        statusBar()->showMessage(QStringLiteral("已取消打开操作"), 2000);
        return;
    }

    if (!loadFile(fileName)) {
        QMessageBox::warning(this, QStringLiteral("打开失败"),
                             QStringLiteral("无法打开文件：\n%1\n"
                                            "该文件可能不存在、没有读取权限，或者不是文本文件。")
                                 .arg(fileName));
        statusBar()->showMessage(QStringLiteral("打开失败：%1").arg(fileName), 3000);
    }
}

bool MainWindow::loadFile(const QString &fileName)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
        return false;

    const QByteArray data = file.readAll();
    file.close();

    // 文件里出现 \0 说明是二进制内容（如 exe、docx），直接拒绝，避免显示乱码
    if (data.contains('\0'))
        return false;

    QString text = QString::fromUtf8(data);
    // UTF-8 解不出来（出现大量替换字符）时，退回本地编码（中文 Windows 为 GBK）
    if (text.contains(QChar(0xFFFD)))
        text = QString::fromLocal8Bit(data);

    editor->setPlainText(text);
    setCurrentFile(fileName);
    updateStatusBar();
    statusBar()->showMessage(QStringLiteral("已打开 %1").arg(fileName), 3000);
    return true;
}

bool MainWindow::saveFile()
{
    if (currentFile.isEmpty())
        return saveFileAs();
    return writeFile(currentFile);
}

bool MainWindow::saveFileAs()
{
    const QString fileName = QFileDialog::getSaveFileName(
        this, QStringLiteral("另存为"), currentFile,
        QStringLiteral("文本文件 (*.txt);;所有文件 (*)"));
    if (fileName.isEmpty())
        return false;

    return writeFile(fileName);
}

bool MainWindow::writeFile(const QString &fileName, bool quiet)
{
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (!quiet) {
            QMessageBox::warning(this, QStringLiteral("保存失败"),
                                 QStringLiteral("无法写入文件：\n%1\n%2")
                                     .arg(fileName, file.errorString()));
        }
        return false;
    }

    file.write(editor->toPlainText().toUtf8());
    file.close();

    setCurrentFile(fileName);
    updateStatusBar();
    statusBar()->showMessage(QStringLiteral("已保存 %1").arg(fileName), 3000);
    return true;
}

void MainWindow::autoSave()
{
    // 只有内容被改过、并且已经保存过（有路径）的情况才自动保存
    if (!editor->document()->isModified() || currentFile.isEmpty())
        return;

    if (writeFile(currentFile, true)) {
        statusBar()->showMessage(
            QStringLiteral("已定时自动保存 %1").arg(QFileInfo(currentFile).fileName()), 3000);
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}

void MainWindow::applyCharFormat(const QTextCharFormat &format)
{
    QTextCursor cursor = editor->textCursor();
    if (cursor.hasSelection()) {
        // 有选中内容就只改选中部分
        cursor.mergeCharFormat(format);
    } else {
        // 没有选中内容就整篇应用，顺便把后续输入的默认格式也改掉
        cursor.select(QTextCursor::Document);
        cursor.mergeCharFormat(format);
        cursor.clearSelection();
        editor->setTextCursor(cursor);
        editor->mergeCurrentCharFormat(format);
    }
}

void MainWindow::chooseFont()
{
    bool ok = false;
    const QFont font = QFontDialog::getFont(&ok, editor->font(), this,
                                            QStringLiteral("选择字体"));
    if (!ok)
        return;

    QTextCharFormat format;
    format.setFontFamilies(QStringList(font.family()));
    format.setFontPointSize(font.pointSizeF() > 0 ? font.pointSizeF() : 12.0);
    format.setFontWeight(font.weight());
    format.setFontItalic(font.italic());

    applyCharFormat(format);
    statusBar()->showMessage(
        QStringLiteral("字体已设置为 %1 %2pt").arg(font.family()).arg(font.pointSize()), 3000);
}

void MainWindow::chooseTextColor()
{
    const QColor initial = editor->textCursor().charFormat().foreground().color();
    const QColor color = QColorDialog::getColor(initial.isValid() ? initial : QColor(Qt::black),
                                                this, QStringLiteral("选择字体颜色"));
    if (!color.isValid())
        return;

    QTextCharFormat format;
    format.setForeground(color);
    applyCharFormat(format);
    statusBar()->showMessage(QStringLiteral("字体颜色已修改"), 3000);
}

void MainWindow::chooseBackgroundColor()
{
    const QColor color = QColorDialog::getColor(editor->backgroundColor(), this,
                                                QStringLiteral("选择背景颜色"));
    if (!color.isValid())
        return;

    editor->setBackgroundColor(color);
    statusBar()->showMessage(QStringLiteral("背景颜色已修改"), 3000);
}

void MainWindow::showAboutDialog()
{
    AboutDialog dialog(this);
    dialog.exec();
}

void MainWindow::showFindDialog()
{
    if (findDialog == nullptr) {
        findDialog = new FindDialog(this);
        findDialog->setEditor(editor);
    }

    // 编辑区有选中内容时，把它带到查找框里
    if (editor->textCursor().hasSelection())
        findDialog->setFindText(editor->textCursor().selectedText());

    findDialog->show();
    findDialog->raise();
    findDialog->activateWindow();
    findDialog->focusInput();
}

void MainWindow::showReplaceDialog()
{
    if (replaceDialog == nullptr) {
        replaceDialog = new ReplaceDialog(this);
        replaceDialog->setEditor(editor);
    }

    if (editor->textCursor().hasSelection())
        replaceDialog->setFindText(editor->textCursor().selectedText());

    replaceDialog->show();
    replaceDialog->raise();
    replaceDialog->activateWindow();
    replaceDialog->focusInput();
}
