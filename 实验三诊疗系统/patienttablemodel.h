#ifndef PATIENTTABLEMODEL_H
#define PATIENTTABLEMODEL_H

#include <QSqlTableModel>

// Patient 表的列索引（与 databasemanager.cpp 中的建表顺序一致）
namespace PatientCol {
constexpr int Id          = 0;
constexpr int IdCard      = 1;
constexpr int Name        = 2;
constexpr int Sex         = 3;
constexpr int Dob         = 4;
constexpr int Height      = 5;
constexpr int Weight      = 6;
constexpr int MobilePhone = 7;
constexpr int Age         = 8;
constexpr int Created     = 9;
}

/*
 * 患者表模型（View/Model 结构中的 Model）
 * 继承 QSqlTableModel，做两件事：
 * 1. 把 sex 的 0/1 翻译成 "男"/"女" 显示；
 * 2. 提供中文表头。
 */
class PatientTableModel : public QSqlTableModel
{
    Q_OBJECT
public:
    explicit PatientTableModel(QObject *parent = nullptr,
                               QSqlDatabase db = QSqlDatabase());

    QVariant data(const QModelIndex &idx, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
};

#endif // PATIENTTABLEMODEL_H
