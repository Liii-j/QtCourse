#include "historydialog.h"

#include <QSqlQueryModel>
#include <QTableView>
#include <QVBoxLayout>
#include <QHeaderView>

HistoryDialog::HistoryDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("用户操作记录"));
    resize(620, 400);

    m_model = new QSqlQueryModel(this);
    auto *view = new QTableView(this);
    view->setModel(m_model);
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view->horizontalHeader()->setStretchLastSection(true);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(view);

    refresh();
}

void HistoryDialog::refresh()
{
    m_model->setQuery(QStringLiteral(
        "SELECT h.id AS 记录号, u.fullname AS 操作人,"
        "       h.event AS 操作内容, h.timestamp AS 操作时间"
        "  FROM history h LEFT JOIN user u ON u.id = h.user_id"
        " ORDER BY h.timestamp DESC"));
}
