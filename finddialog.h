#ifndef FINDDIALOG_H
#define FINDDIALOG_H

#include <QDialog>
#include <QTextDocument>

class QPlainTextEdit;

namespace Ui {
class FindDialog;
}

// 查找对话框：非模态，可以一直开着反复查找
class FindDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FindDialog(QWidget *parent = nullptr);
    ~FindDialog() override;

    // 绑定要查找的编辑区
    void setEditor(QPlainTextEdit *editor);

    // 把编辑区当前选中的文字带进查找框
    void setFindText(const QString &text);

    // 重新打开时把焦点放回输入框，直接敲键盘就能查找
    void focusInput();

    QString findText() const;
    bool caseSensitive() const;
    bool searchBackward() const;
    bool wrapAround() const;

public slots:
    // 查找下一个：找不到时给出提示，找到则选中并滚动到位置
    void findNext();

private:
    QTextDocument::FindFlags findFlags() const;

    Ui::FindDialog *ui;
    QPlainTextEdit *m_editor = nullptr;
};

#endif // FINDDIALOG_H
