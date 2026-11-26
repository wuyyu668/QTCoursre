#include "welcomepage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
// 三个入口统一用同一种方块按钮，避免每处重复写样式
QPushButton *createEntryButton(const QString &text, QWidget *parent)
{
    QPushButton *button = new QPushButton(text, parent);
    button->setMinimumSize(170, 130);
    button->setCursor(Qt::PointingHandCursor);
    button->setStyleSheet(QStringLiteral(
        "QPushButton{font-size:16px;background:#f7f9fc;border:1px solid #c3cdda;border-radius:6px;}"
        "QPushButton:hover{background:#e9f1fb;border-color:#8fb3dd;}"
        "QPushButton:pressed{background:#dbe8f8;}"));
    return button;
}
} // namespace

WelcomePage::WelcomePage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(40, 30, 40, 30);
    rootLayout->setSpacing(20);

    m_greetingLabel = new QLabel(QStringLiteral("欢迎"), this);
    QFont font = m_greetingLabel->font();
    font.setPointSize(18);
    font.setBold(true);
    m_greetingLabel->setFont(font);
    m_greetingLabel->setAlignment(Qt::AlignCenter);
    rootLayout->addWidget(m_greetingLabel);

    QHBoxLayout *entriesLayout = new QHBoxLayout;
    entriesLayout->setSpacing(40);

    QPushButton *departmentButton = createEntryButton(QStringLiteral("科室管理"), this);
    QPushButton *doctorButton = createEntryButton(QStringLiteral("医生管理"), this);
    QPushButton *patientButton = createEntryButton(QStringLiteral("患者管理"), this);

    entriesLayout->addStretch();
    entriesLayout->addWidget(departmentButton);
    entriesLayout->addWidget(doctorButton);
    entriesLayout->addWidget(patientButton);
    entriesLayout->addStretch();
    rootLayout->addStretch();
    rootLayout->addLayout(entriesLayout);
    rootLayout->addStretch();

    QHBoxLayout *footerLayout = new QHBoxLayout;
    QPushButton *historyButton = new QPushButton(QStringLiteral("查看操作记录"), this);
    historyButton->setMinimumHeight(32);
    footerLayout->addStretch();
    footerLayout->addWidget(historyButton);
    rootLayout->addLayout(footerLayout);

    connect(departmentButton, &QPushButton::clicked, this, &WelcomePage::departmentRequested);
    connect(doctorButton, &QPushButton::clicked, this, &WelcomePage::doctorRequested);
    connect(patientButton, &QPushButton::clicked, this, &WelcomePage::patientRequested);
    connect(historyButton, &QPushButton::clicked, this, &WelcomePage::historyRequested);
}

void WelcomePage::setUserName(const QString &name)
{
    m_greetingLabel->setText(QStringLiteral("欢迎，%1").arg(name));
}