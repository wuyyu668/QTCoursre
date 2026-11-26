#ifndef SEXDELEGATE_H
#define SEXDELEGATE_H

#include <QStyledItemDelegate>

// 自定义代理：把患者表里的性别列（0/1）在表格中显示成"男/女"，编辑时给出下拉框
class SexDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit SexDelegate(QObject *parent = nullptr);

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;
    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
};

#endif // SEXDELEGATE_H
