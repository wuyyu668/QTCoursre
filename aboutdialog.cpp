#include "aboutdialog.h"
#include "ui_aboutdialog.h"

#include <QPushButton>

AboutDialog::AboutDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::AboutDialog)
{
    ui->setupUi(this);

    // 对话框按钮盒子只放了“确定”，把它的 accepted 信号接到关闭对话框
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);

    // 关于对话框不需要最大化和缩小按钮
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
}

AboutDialog::~AboutDialog()
{
    delete ui;
}
