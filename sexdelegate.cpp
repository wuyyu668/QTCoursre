#include "sexdelegate.h"

#include <QApplication>
#include <QComboBox>
#include <QPainter>
#include <QStyle>
#include <QStyleOptionViewItem>

SexDelegate::SexDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

QWidget *SexDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                                   const QModelIndex &index) const
{
    Q_UNUSED(option)
    Q_UNUSED(index)

    // 只能从"女""男"里选，避免手输 0/1 或别的值
    QComboBox *editor = new QComboBox(parent);
    editor->addItem(QStringLiteral("女"), 0);
    editor->addItem(QStringLiteral("男"), 1);
    return editor;
}

void SexDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    QComboBox *comboBox = qobject_cast<QComboBox *>(editor);
    if (comboBox == nullptr)
        return;
    const int value = index.model()->data(index, Qt::EditRole).toInt();
    comboBox->setCurrentIndex(value == 1 ? 1 : 0);
}

void SexDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                               const QModelIndex &index) const
{
    QComboBox *comboBox = qobject_cast<QComboBox *>(editor);
    if (comboBox == nullptr)
        return;
    // 下拉框的 currentData() 就是 0/1，直接写回模型
    model->setData(index, comboBox->currentData().toInt(), Qt::EditRole);
}

void SexDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                        const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    // 库里存的是 0/1，显示时换成中文
    opt.text = index.data(Qt::EditRole).toInt() == 1 ? QStringLiteral("男") : QStringLiteral("女");

    QStyle *style = opt.widget ? opt.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);
}
