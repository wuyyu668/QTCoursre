#include "mainwindow.h"

#include "dbhelper.h"
#include "departmentpage.h"
#include "doctorpage.h"
#include "historypage.h"
#include "loginpage.h"
#include "patienteditdialog.h"
#include "patientpage.h"
#include "welcomepage.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlQuery>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTextStream>
#include <QVBoxLayout>
#include <QVariantMap>
#include <QWidget>

namespace {
// QStackedWidget 里各页的固定顺序
enum PageIndex {
    LoginIndex = 0,
    WelcomeIndex = 1,
    PatientIndex = 2,
    DoctorIndex = 3,
    DepartmentIndex = 4,
    HistoryIndex = 5
};
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // 先把数据库连接打开，再建界面：
    // QSqlTableModel 依赖打开状态去读取表结构，顺序反了会一直报“Unable to find table”
    QString error;
    const bool dbOpened = DbHelper::instance().open(&error);

    buildUi();

    if (!dbOpened) {
        // 连接失败时把路径和错误一起摊开，避免只弹一句"打开失败"
        const QString detail =
            QStringLiteral("数据库打开失败：\n%1\n\n错误信息：%2\n\n已尝试的路径：\n%3")
                .arg(DbHelper::instance().databasePath(),
                     error,
                     DbHelper::instance().triedPaths().join(QStringLiteral("\n")));
        QMessageBox::critical(this, QStringLiteral("数据库连接失败"), detail);
        m_loginPage->setDatabaseAvailable(false);
        statusBar()->showMessage(QStringLiteral("数据库连接失败，只能查看界面"));
    } else {
        statusBar()->showMessage(QStringLiteral("SQLite 数据库已连接：hospital.db"));
        statusBar()->setToolTip(DbHelper::instance().databasePath());
    }

    switchPage(LoginIndex, QStringLiteral("登录"), false);
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("医院诊疗系统"));
    resize(1220, 720);

    QWidget *central = new QWidget(this);
    QVBoxLayout *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // —— 顶部标题栏：返回、标题、开发者信息 ——
    QWidget *header = new QWidget(central);
    header->setObjectName(QStringLiteral("headerBar"));
    header->setFixedHeight(52);

    QHBoxLayout *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(10, 6, 28, 6);

    m_backButton = new QPushButton(QStringLiteral("‹"), header);
    m_backButton->setObjectName(QStringLiteral("backButton"));
    m_backButton->setFixedSize(34, 30);
    m_backButton->setFlat(true);
    m_backButton->setToolTip(QStringLiteral("返回欢迎页"));
    connect(m_backButton, &QPushButton::clicked, this, &MainWindow::goBack);

    m_titleLabel = new QLabel(header);
    m_titleLabel->setObjectName(QStringLiteral("titleLabel"));
    m_titleLabel->setAlignment(Qt::AlignCenter);

    // 开发者信息：学号 + 姓名，放在标题栏右侧
    QLabel *devLabel = new QLabel(QStringLiteral("开发者：袁潮城　学号：2024414290240"), header);
    devLabel->setObjectName(QStringLiteral("devLabel"));
    devLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    headerLayout->addWidget(m_backButton);
    headerLayout->addStretch();
    headerLayout->addWidget(m_titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(devLabel);
    rootLayout->addWidget(header);

    // —— 页面栈 ——
    m_stack = new QStackedWidget(central);
    m_loginPage = new LoginPage(m_stack);
    m_welcomePage = new WelcomePage(m_stack);
    m_patientPage = new PatientPage(m_stack);
    m_doctorPage = new DoctorPage(m_stack);
    m_departmentPage = new DepartmentPage(m_stack);
    m_historyPage = new HistoryPage(m_stack);

    m_stack->addWidget(m_loginPage);      // 0
    m_stack->addWidget(m_welcomePage);    // 1
    m_stack->addWidget(m_patientPage);    // 2
    m_stack->addWidget(m_doctorPage);     // 3
    m_stack->addWidget(m_departmentPage); // 4
    m_stack->addWidget(m_historyPage);    // 5
    rootLayout->addWidget(m_stack);

    setCentralWidget(central);

    connect(m_loginPage, &LoginPage::loginSucceeded, this, &MainWindow::onLoginSucceeded);
    connect(m_welcomePage, &WelcomePage::patientRequested, this, &MainWindow::showPatientPage);
    connect(m_welcomePage, &WelcomePage::doctorRequested, this, &MainWindow::showDoctorPage);
    connect(m_welcomePage, &WelcomePage::departmentRequested, this, &MainWindow::showDepartmentPage);
    connect(m_welcomePage, &WelcomePage::historyRequested, this, &MainWindow::showHistoryPage);
}

void MainWindow::switchPage(int index, const QString &title, bool showBack)
{
    m_titleLabel->setText(title);
    m_backButton->setVisible(showBack);
    m_stack->setCurrentIndex(index);
}

void MainWindow::onLoginSucceeded(const QString &userId, const QString &userName, const QString &role)
{
    m_currentUserId = userId;
    m_currentUserName = userName;
    m_currentRole = role;

    DbHelper::instance().logEvent(
        userId, role == QStringLiteral("admin") ? QStringLiteral("登录系统（管理员）")
                                                : QStringLiteral("登录系统（医生）"));
    m_welcomePage->setUserName(userName);
    m_welcomePage->setRole(role);
    switchPage(WelcomeIndex, QStringLiteral("欢迎"), false);
}

bool MainWindow::requireAdmin(const QString &pageName)
{
    if (m_currentRole == QStringLiteral("admin"))
        return true;

    QMessageBox::warning(this, QStringLiteral("权限不足"),
                         QStringLiteral("当前登录账号是医生身份，不能进入%1。").arg(pageName));
    switchPage(WelcomeIndex, QStringLiteral("欢迎"), false);
    return false;
}

void MainWindow::showPatientPage()
{
    m_patientPage->setCurrentUser(m_currentUserId);
    m_patientPage->refresh();
    switchPage(PatientIndex, QStringLiteral("患者管理"), true);
}

void MainWindow::showDoctorPage()
{
    if (!requireAdmin(QStringLiteral("医生管理")))
        return;
    m_doctorPage->setCurrentUser(m_currentUserId);
    m_doctorPage->refresh();
    switchPage(DoctorIndex, QStringLiteral("医生管理"), true);
}

void MainWindow::showDepartmentPage()
{
    if (!requireAdmin(QStringLiteral("科室管理")))
        return;
    m_departmentPage->setCurrentUser(m_currentUserId);
    m_departmentPage->refresh();
    switchPage(DepartmentIndex, QStringLiteral("科室管理"), true);
}

void MainWindow::showHistoryPage()
{
    if (!requireAdmin(QStringLiteral("操作记录")))
        return;
    m_historyPage->refresh();
    switchPage(HistoryIndex, QStringLiteral("操作记录"), true);
}

void MainWindow::goBack()
{
    // 从子页面返回欢迎页；回到欢迎页说明换人使用，顺手把登录状态清掉
    if (m_stack->currentIndex() == WelcomeIndex)
        return;
    if (m_stack->currentIndex() != LoginIndex)
        DbHelper::instance().logEvent(m_currentUserId, QStringLiteral("退出当前模块"));
    switchPage(WelcomeIndex, QStringLiteral("欢迎"), false);
}

void MainWindow::captureForReport(const QString &outDir)
{
    QDir().mkpath(outDir);

    grab().save(outDir + QStringLiteral("/01_login.png"));

    QLineEdit *userEdit = m_loginPage->findChild<QLineEdit *>(QStringLiteral("editUsername"));
    QLineEdit *pwdEdit = m_loginPage->findChild<QLineEdit *>(QStringLiteral("editPassword"));
    if (userEdit && pwdEdit) {
        userEdit->setText(QStringLiteral("admin"));
        pwdEdit->setText(QStringLiteral("123456"));
    }
    QMetaObject::invokeMethod(m_loginPage, "onLoginClicked", Qt::DirectConnection);
    QApplication::processEvents();
    grab().save(outDir + QStringLiteral("/02_welcome.png"));

    showPatientPage();
    QApplication::processEvents();
    grab().save(outDir + QStringLiteral("/03_patient.png"));

    // 查找命中效果：按“陈”筛选（截图阶段直接调过滤器，避免弹框阻塞流程）
    QLineEdit *searchEdit = m_patientPage->findChild<QLineEdit *>(QStringLiteral("searchEdit"));
    if (searchEdit)
        searchEdit->setText(QStringLiteral("陈"));
    m_patientPage->applyFilter(QStringLiteral("陈"));
    QApplication::processEvents();
    grab().save(outDir + QStringLiteral("/04_search.png"));
    m_patientPage->refresh();
    QApplication::processEvents();

    // 编辑对话框：用库里第一条患者记录回填
    QVariantMap sample;
    QSqlQuery sampleQuery(DbHelper::instance().database());
    if (sampleQuery.exec(QStringLiteral(
            "SELECT ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP "
            "FROM Patient WHERE ID = 'P001'"))
        && sampleQuery.next()) {
        const QStringList fields = {QStringLiteral("ID"),     QStringLiteral("ID_CARD"),
                                    QStringLiteral("NAME"),   QStringLiteral("SEX"),
                                    QStringLiteral("DOB"),    QStringLiteral("HEIGHT"),
                                    QStringLiteral("WEIGHT"), QStringLiteral("MOBILEPHONE"),
                                    QStringLiteral("AGE"),    QStringLiteral("CREATEDTIMESTAMP")};
        for (int i = 0; i < fields.size(); ++i)
            sample.insert(fields.at(i), sampleQuery.value(i));
    }
    {
        PatientEditDialog editDialog(this);
        editDialog.setWindowTitle(QStringLiteral("编辑患者信息"));
        editDialog.setEditMode(true);
        if (!sample.isEmpty())
            editDialog.setPatient(sample);
        editDialog.show();
        QApplication::processEvents();
        editDialog.grab().save(outDir + QStringLiteral("/05_edit.png"));
        editDialog.close();
        QApplication::processEvents();
    }

    showDoctorPage();
    QApplication::processEvents();
    grab().save(outDir + QStringLiteral("/06_doctor.png"));

    showDepartmentPage();
    QApplication::processEvents();
    grab().save(outDir + QStringLiteral("/07_department.png"));

    // 截图前把本次运行写进去的登录记录清掉，只保留演示用的 H001~H005
    QSqlQuery tidyLog(DbHelper::instance().database());
    tidyLog.exec(QStringLiteral("DELETE FROM History WHERE ID NOT LIKE 'H%'"));

    showHistoryPage();
    QApplication::processEvents();
    grab().save(outDir + QStringLiteral("/08_history.png"));

    // 换成医生账号再登录一次，拍医生身份的欢迎页：只剩患者管理一个入口
    switchPage(LoginIndex, QStringLiteral("登录"), false);
    if (userEdit && pwdEdit) {
        userEdit->setText(QStringLiteral("doctor"));
        pwdEdit->setText(QStringLiteral("123456"));
    }
    QMetaObject::invokeMethod(m_loginPage, "onLoginClicked", Qt::DirectConnection);
    QApplication::processEvents();
    grab().save(outDir + QStringLiteral("/09_welcome_doctor.png"));

    // 各页记录数写进文本，便于确认数据是否真的取到了
    QFile rows(outDir + QStringLiteral("/rows.txt"));
    if (rows.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&rows);
        out << "patient rows=" << m_patientPage->recordCount() << "\n";
        out << "doctor rows=" << m_doctorPage->recordCount() << "\n";
        out << "department rows=" << m_departmentPage->recordCount() << "\n";
    }
}
