#include "finddialog.h"
#include "ui_finddialog.h"

#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextCursor>
#include <QTextDocument>

FindDialog::FindDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::FindDialog)
{
    ui->setupUi(this);

    // 查找按钮触发查找，取消按钮关闭对话框
    connect(ui->findButton, &QPushButton::clicked, this, &FindDialog::findNext);
    connect(ui->cancelButton, &QPushButton::clicked, this, &QDialog::reject);

    // 回车直接查找，省得每次点按钮
    connect(ui->findEdit, &QLineEdit::returnPressed, this, &FindDialog::findNext);

    // 非模态对话框，去掉帮助问号按钮
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
}

FindDialog::~FindDialog()
{
    delete ui;
}

void FindDialog::setEditor(QPlainTextEdit *editor)
{
    m_editor = editor;
}

void FindDialog::setFindText(const QString &text)
{
    ui->findEdit->setText(text);
    ui->findEdit->selectAll();
}

QString FindDialog::findText() const
{
    return ui->findEdit->text();
}

void FindDialog::focusInput()
{
    ui->findEdit->setFocus();
    ui->findEdit->selectAll();
}

bool FindDialog::caseSensitive() const
{
    return ui->caseCheck->isChecked();
}

bool FindDialog::searchBackward() const
{
    return ui->upRadio->isChecked();
}

bool FindDialog::wrapAround() const
{
    return ui->wrapCheck->isChecked();
}

QTextDocument::FindFlags FindDialog::findFlags() const
{
    QTextDocument::FindFlags flags;
    if (caseSensitive())
        flags |= QTextDocument::FindCaseSensitively;
    if (searchBackward())
        flags |= QTextDocument::FindBackward;
    return flags;
}

void FindDialog::findNext()
{
    if (!m_editor)
        return;

    const QString text = findText();
    if (text.isEmpty()) {
        QMessageBox::information(this, tr("查找"), tr("请输入要查找的内容。"));
        ui->findEdit->setFocus();
        return;
    }

    QTextDocument *doc = m_editor->document();
    QTextCursor cursor = doc->find(text, m_editor->textCursor(), findFlags());

    // 第一次没找到且允许循环，就回到文档开头（向上查找则回到末尾）再找一次
    if (cursor.isNull() && wrapAround()) {
        QTextCursor start(doc);
        if (searchBackward())
            start.movePosition(QTextCursor::End);
        cursor = doc->find(text, start, findFlags());
    }

    if (cursor.isNull()) {
        QMessageBox::information(this, tr("查找"),
                                 tr("未找到“%1”。").arg(text));
        return;
    }

    // 选中找到的内容并滚动到可见位置
    m_editor->setTextCursor(cursor);
    m_editor->centerCursor();
    m_editor->setFocus();
}
