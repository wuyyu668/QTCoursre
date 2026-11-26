#ifndef WELCOMEPAGE_H
#define WELCOMEPAGE_H

#include <QWidget>

class QLabel;

// 欢迎页：三个功能入口方块按钮，做成之后由主窗口切换页面
class WelcomePage : public QWidget
{
    Q_OBJECT

public:
    explicit WelcomePage(QWidget *parent = nullptr);

    void setUserName(const QString &name);

signals:
    void patientRequested();
    void doctorRequested();
    void departmentRequested();
    void historyRequested();

private:
    QLabel *m_greetingLabel = nullptr;
};

#endif // WELCOMEPAGE_H
