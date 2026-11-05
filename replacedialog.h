#ifndef REPLACEDIALOG_H
#define REPLACEDIALOG_H

#include <QDialog>
#include <QTextDocument>

class QPlainTextEdit;

namespace Ui {
class ReplaceDialog;
}

// 替换对话框：支持单次替换和全部替换
class ReplaceDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ReplaceDialog(QWidget *parent = nullptr);
    ~ReplaceDialog() override;

    void setEditor(QPlainTextEdit *editor);
    void setFindText(const QString &text);

    // 重新打开时把焦点放回查找输入框
    void focusInput();

public slots:
    // 替换当前选中的匹配项，随后自动定位到下一个
    void replaceOne();
    // 把整篇文档中的匹配项一次全部替换
    void replaceAll();

private:
    QTextDocument::FindFlags findFlags() const;
    // 从当前位置往后找一处匹配，找不到返回空游标
    QTextCursor findNextMatch(const QString &text, const QTextCursor &from) const;
    bool checkFindText();

    Ui::ReplaceDialog *ui;
    QPlainTextEdit *m_editor = nullptr;
};

#endif // REPLACEDIALOG_H
