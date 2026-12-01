#include "patienttablemodel.h"

#include <QColor>

PatientTableModel::PatientTableModel(QObject *parent, QSqlDatabase db)
    : QSqlTableModel(parent, db)
{
    setTable(QStringLiteral("patient"));
    setEditStrategy(QSqlTableModel::OnRowChange);   // 编辑一行后立即写回数据库
    setSort(PatientCol::Created, Qt::DescendingOrder);
}

QVariant PatientTableModel::data(const QModelIndex &idx, int role) const
{
    if (idx.column() == PatientCol::Sex) {
        if (role == Qt::DisplayRole || role == Qt::EditRole) {
            const int sex = QSqlTableModel::data(idx, Qt::DisplayRole).toInt();
            return sex == 0 ? QStringLiteral("男") : QStringLiteral("女");
        }
    }
    return QSqlTableModel::data(idx, role);
}

QVariant PatientTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        switch (section) {
        case PatientCol::Id:          return QStringLiteral("ID");
        case PatientCol::IdCard:      return QStringLiteral("身份证号");
        case PatientCol::Name:        return QStringLiteral("姓名");
        case PatientCol::Sex:         return QStringLiteral("性别");
        case PatientCol::Dob:         return QStringLiteral("出生日期");
        case PatientCol::Height:      return QStringLiteral("身高(cm)");
        case PatientCol::Weight:      return QStringLiteral("体重(kg)");
        case PatientCol::MobilePhone: return QStringLiteral("手机号");
        case PatientCol::Age:         return QStringLiteral("年龄");
        case PatientCol::Created:     return QStringLiteral("建档时间");
        }
    }
    return QSqlTableModel::headerData(section, orientation, role);
}
