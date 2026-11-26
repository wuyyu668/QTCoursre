#include "welcomepage.h"

#include <QColor>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
// 三个入口统一用同一种方块按钮，具体配色交给全局样式表里的 #entryButton
QPushButton *createEntryButton(const QString &text, QWidget *parent)
{
    QPushButton *button = new QPushButton(text, parent);
    button->setObjectName(QStringLiteral("entryButton"));
    button->setMinimumSize(200, 150);
    button->setCursor(Qt::PointingHandCursor);

    // 一点点投影，白卡片才不会糊在灰底上
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect(button);
    shadow->setBlurRadius(20);
    shadow->setOffset(0, 4);
    shadow->setColor(QColor(15, 23, 42, 36));
    button->setGraphicsEffect(shadow);
    return button;
}
} // namespace

WelcomePage::WelcomePage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(60, 40, 60, 32);
    rootLayout->setSpacing(18);

    m_greetingLabel = new QLabel(QStringLiteral("欢迎"), this);
    m_greetingLabel->setObjectName(QStringLiteral("greetingLabel"));
    m_greetingLabel->setAlignment(Qt::AlignCenter);
    rootLayout->addWidget(m_greetingLabel);

    // 身份提示：让用户一眼看到自己现在能用哪些功能
    m_roleLabel = new QLabel(this);
    m_roleLabel->setObjectName(QStringLiteral("roleLabel"));
    m_roleLabel->setAlignment(Qt::AlignCenter);
    rootLayout->addWidget(m_roleLabel);

    QHBoxLayout *entriesLayout = new QHBoxLayout;
    entriesLayout->setSpacing(28);

    m_departmentButton = createEntryButton(QStringLiteral("科室管理"), this);
    m_doctorButton = createEntryButton(QStringLiteral("医生管理"), this);
    m_patientButton = createEntryButton(QStringLiteral("患者管理"), this);

    entriesLayout->addStretch();
    entriesLayout->addWidget(m_departmentButton);
    entriesLayout->addWidget(m_doctorButton);
    entriesLayout->addWidget(m_patientButton);
    entriesLayout->addStretch();
    rootLayout->addStretch();
    rootLayout->addLayout(entriesLayout);
    rootLayout->addStretch();

    QHBoxLayout *footerLayout = new QHBoxLayout;
    m_historyButton = new QPushButton(QStringLiteral("查看操作记录"), this);
    m_historyButton->setObjectName(QStringLiteral("historyButton"));
    m_historyButton->setMinimumHeight(34);
    m_historyButton->setCursor(Qt::PointingHandCursor);
    footerLayout->addStretch();
    footerLayout->addWidget(m_historyButton);
    rootLayout->addLayout(footerLayout);

    connect(m_departmentButton, &QPushButton::clicked, this, &WelcomePage::departmentRequested);
    connect(m_doctorButton, &QPushButton::clicked, this, &WelcomePage::doctorRequested);
    connect(m_patientButton, &QPushButton::clicked, this, &WelcomePage::patientRequested);
    connect(m_historyButton, &QPushButton::clicked, this, &WelcomePage::historyRequested);

    setRole(QStringLiteral("doctor"));   // 默认先按最低权限，登录后再刷新
}

void WelcomePage::setUserName(const QString &name)
{
    m_greetingLabel->setText(QStringLiteral("欢迎，%1").arg(name));
}

void WelcomePage::setRole(const QString &role)
{
    const bool isAdmin = role == QStringLiteral("admin");

    // 医生账号只能进患者管理，科室、医生和操作记录属于管理功能
    m_departmentButton->setVisible(isAdmin);
    m_doctorButton->setVisible(isAdmin);
    m_historyButton->setVisible(isAdmin);

    m_roleLabel->setText(isAdmin
                             ? QStringLiteral("当前身份：管理员，可使用全部功能")
                             : QStringLiteral("当前身份：医生，仅可使用患者管理"));
}
