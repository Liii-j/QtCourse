#ifndef HISTORYDIALOG_H
#define HISTORYDIALOG_H

#include <QDialog>

class QSqlQueryModel;

// 操作记录查询（选做项）：用 QSqlQuery 做连接查询，QSqlQueryModel 展示
class HistoryDialog : public QDialog
{
    Q_OBJECT
public:
    explicit HistoryDialog(QWidget *parent = nullptr);

private:
    void refresh();

    QSqlQueryModel *m_model = nullptr;
};

#endif // HISTORYDIALOG_H
