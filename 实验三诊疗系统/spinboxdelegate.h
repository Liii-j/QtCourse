#ifndef SPINBOXDELEGATE_H
#define SPINBOXDELEGATE_H

#include <QStyledItemDelegate>

/*
 * 自定义代理：在 TableView 内编辑"身高/体重"列时，
 * 提供一个带范围限制的 QSpinBox 编辑器（实验目标 2：自定义代理）。
 */
class SpinBoxDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    SpinBoxDelegate(int min, int max, const QString &suffix, QObject *parent = nullptr);

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;

    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;

    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const override;

private:
    int m_min;
    int m_max;
    QString m_suffix;
};

#endif // SPINBOXDELEGATE_H
