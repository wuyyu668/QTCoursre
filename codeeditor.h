#ifndef CODEEDITOR_H
#define CODEEDITOR_H

#include <QColor>
#include <QPlainTextEdit>
#include <QWidget>

class QPaintEvent;
class QResizeEvent;
class QSize;

// 左侧行号栏：一个很薄的子控件，只负责占位与转发绘制
class LineNumberArea : public QWidget
{
public:
    explicit LineNumberArea(class CodeEditor *editor);

    // 行号栏的推荐宽度等于 CodeEditor 算出来的宽度
    QSize sizeHint() const override;

protected:
    // 绘制工作交回 CodeEditor 完成，行号栏自己不画
    void paintEvent(QPaintEvent *event) override;

private:
    class CodeEditor *m_editor;
};

// 从 QPlainTextEdit 派生的编辑区，额外提供行号显示能力
// 在 Designer 中把这个控件提升（promote）为本类即可获得行号
class CodeEditor : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit CodeEditor(QWidget *parent = nullptr);

    // 行号栏需要占用的宽度，随总行数位数变化
    int lineNumberAreaWidth() const;

    // 由行号栏回调进来，真正绘制行号的函数
    void lineNumberAreaPaintEvent(QPaintEvent *event);

    // 显示或隐藏行号栏
    void setLineNumbersVisible(bool visible);
    bool lineNumbersVisible() const { return m_lineNumbersVisible; }

    // 设置编辑区背景色，行号栏与当前行高亮会一起跟随
    void setBackgroundColor(const QColor &color);
    QColor backgroundColor() const;

protected:
    // 窗口尺寸变化时重新摆放行号栏
    void resizeEvent(QResizeEvent *event) override;

private slots:
    // 总行数变化 - 行号栏可能变宽
    void updateLineNumberAreaWidth(int newBlockCount);
    // 编辑区滚动或刷新 - 行号栏同步刷新
    void updateLineNumberArea(const QRect &rect, int dy);
    // 光标移动 - 高亮当前行
    void highlightCurrentLine();

private:
    LineNumberArea *lineNumberArea;   // 行号栏子控件
    bool m_lineNumbersVisible = true; // 行号是否可见
};

#endif // CODEEDITOR_H
