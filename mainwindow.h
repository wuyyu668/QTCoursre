#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

class QLabel;
class QPushButton;
class QStackedWidget;
class LoginPage;
class WelcomePage;
class PatientPage;
class DoctorPage;
class DepartmentPage;
class HistoryPage;

// 主窗口：只负责页面的装配和切换，业务逻辑都放在各个页面类里
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // 实训截图辅助：按固定顺序走一遍界面并把窗口存成 PNG（由环境变量 TEST3_CAPTURE 触发）
    void captureForReport(const QString &outDir);

private slots:
    void onLoginSucceeded(const QString &userId, const QString &userName, const QString &role);
    void showPatientPage();
    void showDoctorPage();
    void showDepartmentPage();
    void showHistoryPage();
    void goBack();

private:
    void buildUi();
    void switchPage(int index, const QString &title, bool showBack);
    // 医生账号只能进患者管理，管理类页面统一在这里拦一次
    bool requireAdmin(const QString &pageName);

    QStackedWidget *m_stack = nullptr;
    QLabel *m_titleLabel = nullptr;
    QPushButton *m_backButton = nullptr;

    LoginPage *m_loginPage = nullptr;
    WelcomePage *m_welcomePage = nullptr;
    PatientPage *m_patientPage = nullptr;
    DoctorPage *m_doctorPage = nullptr;
    DepartmentPage *m_departmentPage = nullptr;
    HistoryPage *m_historyPage = nullptr;

    QString m_currentUserId;
    QString m_currentUserName;
    QString m_currentRole = QStringLiteral("doctor");
};

#endif // MAINWINDOW_H
