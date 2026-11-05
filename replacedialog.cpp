#include "replacedialog.h"
#include "ui_replacedialog.h"

#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextCursor>
#include <QTextDocument>

ReplaceDialog::ReplaceDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ReplaceDialog)
{
    ui->setupUi(this);

    connect(ui->replaceButton, &QPushButton::clicked, this, &ReplaceDialog::replaceOne);
    connect(ui->replaceAllButton, &QPushButton::clicked, this, &ReplaceDialog::replaceAll);
    connect(ui->cancelButton, &QPushButton::clicked, this, &QDialog::reject);

    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
}

ReplaceDialog::~ReplaceDialog()
{
    delete ui;
}

void ReplaceDialog::setEditor(QPlainTextEdit *editor)
{
    m_editor = editor;
}

void ReplaceDialog::setFindText(const QString &text)
{
    ui->findEdit->setText(text);
    ui->findEdit->selectAll();
}

void ReplaceDialog::focusInput()
{
    ui->findEdit->setFocus();
    ui->findEdit->selectAll();
}

QTextDocument::FindFlags ReplaceDialog::findFlags() const
{
    QTextDocument::FindFlags flags;
    if (ui->caseCheck->isChecked())
        flags |= QTextDocument::FindCaseSensitively;
    return flags;
}

bool ReplaceDialog::checkFindText()
{
    if (!m_editor)
        return false;

    if (ui->findEdit->text().isEmpty()) {
        QMessageBox::information(this, tr("替换"), tr("请输入要查找的内容。"));
        ui->findEdit->setFocus();
        return false;
    }
    return true;
}

QTextCursor ReplaceDialog::findNextMatch(const QString &text, const QTextCursor &from) const
{
    QTextCursor cursor = m_editor->document()->find(text, from, findFlags());

    // 到底后按“循环查找”的设置回到文首再找
    if (cursor.isNull() && ui->wrapCheck->isChecked()) {
        QTextCursor start(m_editor->document());
        cursor = m_editor->document()->find(text, start, findFlags());
    }
    return cursor;
}

void ReplaceDialog::replaceOne()
{
    if (!checkFindText())
        return;

    const QString text = ui->findEdit->text();
    QTextCursor cursor = m_editor->textCursor();

    // 先判断当前选中的内容是不是要找的内容（按区分大小写设置比较）
    bool matched = false;
    if (cursor.hasSelection()) {
        const QString selected = cursor.selectedText();
        matched = ui->caseCheck->isChecked()
                      ? (selected == text)
                      : (selected.compare(text, Qt::CaseInsensitive) == 0);
    }

    // 没有选中匹配内容时，先定位到下一处，让用户确认后再按一次“替换”
    if (!matched) {
        QTextCursor found = findNextMatch(text, cursor);
        if (found.isNull()) {
            QMessageBox::information(this, tr("替换"), tr("未找到“%1”。").arg(text));
            return;
        }
        m_editor->setTextCursor(found);
        m_editor->centerCursor();
        m_editor->setFocus();
        return;
    }

    // 选中内容与查找内容一致，直接替换，并继续定位下一处
    cursor.insertText(ui->replaceEdit->text());
    QTextCursor next = findNextMatch(text, cursor);
    if (!next.isNull()) {
        m_editor->setTextCursor(next);
        m_editor->centerCursor();
    } else {
        m_editor->setTextCursor(cursor);
    }
    m_editor->setFocus();
}

void ReplaceDialog::replaceAll()
{
    if (!checkFindText())
        return;

    const QString text = ui->findEdit->text();
    const QString replacement = ui->replaceEdit->text();

    QTextCursor cursor(m_editor->document());
    QTextCursor block(m_editor->document());
    block.beginEditBlock();     // 整体作为一个撤销步骤

    int count = 0;
    while (true) {
        QTextCursor found = m_editor->document()->find(text, cursor, findFlags());
        if (found.isNull())
            break;
        found.insertText(replacement);
        cursor = found;
        ++count;
    }

    block.endEditBlock();

    if (count == 0) {
        QMessageBox::information(this, tr("替换"), tr("未找到“%1”。").arg(text));
    } else {
        QMessageBox::information(this, tr("替换"), tr("共替换 %1 处。").arg(count));
    }
    m_editor->setFocus();
}
