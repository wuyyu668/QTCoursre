#include "codeeditor.h"

#include <QPainter>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QTextBlock>
#include <QTextEdit>

LineNumberArea::LineNumberArea(CodeEditor *editor)
    : QWidget(editor)
    , m_editor(editor)
{
}

QSize LineNumberArea::sizeHint() const
{
    return QSize(m_editor->lineNumberAreaWidth(), 0);
}

void LineNumberArea::paintEvent(QPaintEvent *event)
{
    m_editor->lineNumberAreaPaintEvent(event);
}

CodeEditor::CodeEditor(QWidget *parent)
    : QPlainTextEdit(parent)
    , lineNumberArea(new LineNumberArea(this))
{
    // 总行数变化时重算宽度；编辑区滚动/刷新时重画行号；光标移动时高亮当前行
    connect(this, &CodeEditor::blockCountChanged, this, &CodeEditor::updateLineNumberAreaWidth);
    connect(this, &CodeEditor::updateRequest, this, &CodeEditor::updateLineNumberArea);
    connect(this, &CodeEditor::cursorPositionChanged, this, &CodeEditor::highlightCurrentLine);

    updateLineNumberAreaWidth(0);
    highlightCurrentLine();
}

int CodeEditor::lineNumberAreaWidth() const
{
    // 行号宽度 = 位数 × 单个数字宽度 + 左右留白
    int digits = 1;
    int maxLines = qMax(1, blockCount());
    while (maxLines >= 10) {
        maxLines /= 10;
        ++digits;
    }
    return 12 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
}

void CodeEditor::setLineNumbersVisible(bool visible)
{
    m_lineNumbersVisible = visible;
    lineNumberArea->setVisible(visible);
    // 可见时给编辑区左侧留出行号栏的位置，不可见时收回
    setViewportMargins(visible ? lineNumberAreaWidth() : 0, 0, 0, 0);
}

QColor CodeEditor::backgroundColor() const
{
    return palette().color(QPalette::Base);
}

void CodeEditor::setBackgroundColor(const QColor &color)
{
    // 只改 Base（文本区底色），不动 Text 颜色，避免覆盖用户设置的字体颜色
    QPalette pal = palette();
    pal.setColor(QPalette::Base, color);
    setPalette(pal);

    lineNumberArea->update();
    highlightCurrentLine();
}

void CodeEditor::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);

    // 行号栏贴在编辑区左侧，高度与编辑区一致
    const QRect cr = contentsRect();
    lineNumberArea->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
}

void CodeEditor::updateLineNumberAreaWidth(int /*newBlockCount*/)
{
    setViewportMargins(m_lineNumbersVisible ? lineNumberAreaWidth() : 0, 0, 0, 0);
}

void CodeEditor::updateLineNumberArea(const QRect &rect, int dy)
{
    if (dy != 0)
        lineNumberArea->scroll(0, dy);      // 竖向滚动时行号跟着滚
    else
        lineNumberArea->update(0, rect.y(), lineNumberArea->width(), rect.height());

    // 编辑区整体重绘时宽度可能变化，重新算一次
    if (rect.contains(viewport()->rect()))
        updateLineNumberAreaWidth(0);
}

void CodeEditor::highlightCurrentLine()
{
    QList<QTextEdit::ExtraSelection> extraSelections;

    if (!isReadOnly()) {
        QTextEdit::ExtraSelection selection;
        // 当前行用比底色略深的颜色铺满整行
        selection.format.setBackground(backgroundColor().darker(108));
        selection.format.setProperty(QTextFormat::FullWidthSelection, true);
        selection.cursor = textCursor();
        selection.cursor.clearSelection();
        extraSelections.append(selection);
    }

    setExtraSelections(extraSelections);
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event)
{
    QPainter painter(lineNumberArea);

    // 行号栏底色比文本区略深，形成分隔
    painter.fillRect(event->rect(), backgroundColor().darker(112));

    // 深色背景配浅灰数字，浅色背景配深灰数字
    QColor numberColor = backgroundColor().lightness() < 128 ? QColor(180, 180, 180)
                                                            : QColor(120, 120, 120);
    painter.setPen(numberColor);

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());

    // 只画当前可见区域内的行号
    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            const QString number = QString::number(blockNumber + 1);
            painter.drawText(0, top, lineNumberArea->width() - 6, fontMetrics().height(),
                             Qt::AlignRight, number);
        }
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}
