#include "historypage.h"

#include "dbhelper.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QTableView>
#include <QVBoxLayout>

HistoryPage::HistoryPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 16);
    layout->setSpacing(10);

    QLabel *hint = new QLabel(
        QStringLiteral("登录、退出、增删改患者都会写入 History 表，这里按时间倒序显示最近的操作。"),
        this);
    hint->setObjectName(QStringLiteral("hintLabel"));
    layout->addWidget(hint);

    m_view = new QTableView(this);
    m_view->setAlternatingRowColors(true);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->verticalHeader()->setDefaultSectionSize(32);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setFixedHeight(36);
    m_view->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_view->horizontalHeader()->setStretchLastSection(true);
    layout->addWidget(m_view, 1);

    m_model = new QSqlQueryModel(this);
    m_view->setModel(m_model);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addStretch();
    QPushButton *refreshButton = new QPushButton(QStringLiteral("刷新"), this);
    refreshButton->setMinimumHeight(32);
    refreshButton->setCursor(Qt::PointingHandCursor);
    buttons->addWidget(refreshButton);
    layout->addLayout(buttons);

    connect(refreshButton, &QPushButton::clicked, this, &HistoryPage::refresh);
    refresh();
}

void HistoryPage::refresh()
{
    buildQuery();
}

void HistoryPage::buildQuery()
{
    m_model->setQuery(QStringLiteral(
                          "SELECT ID, USER_ID, EVENT, TIMESTAMP FROM History "
                          "ORDER BY TIMESTAMP DESC, ID DESC LIMIT 200"),
                      DbHelper::instance().database());
    if (m_model->lastError().isValid())
        qWarning("查询操作记录失败：%s", qPrintable(m_model->lastError().text()));
    m_model->setHeaderData(0, Qt::Horizontal, QStringLiteral("记录号"));
    m_model->setHeaderData(1, Qt::Horizontal, QStringLiteral("用户"));
    m_model->setHeaderData(2, Qt::Horizontal, QStringLiteral("操作内容"));
    m_model->setHeaderData(3, Qt::Horizontal, QStringLiteral("时间"));
    m_view->setColumnWidth(0, 110);
    m_view->setColumnWidth(1, 90);
    m_view->setColumnWidth(2, 320);
    m_view->setColumnWidth(3, 170);
}
