#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include "databasemanager.h"
#include "patienttablemodel.h"

class QLabel;
class QLineEdit;
class QAction;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

/*
 * 主窗口（View/Controller 层）：
 *  - QStackedWidget：第 0 页登录，第 1 页患者信息管理
 *  - 工具栏用代码方式添加（实验目标 3）
 *  - QTableView + QSqlTableModel 展示患者列表，自定义代理支持表格内编辑
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    // 界面切换 / 登录控制
    void onLoginClicked();

    // 工具栏动作
    void onAddPatient();
    void onEditPatient();
    void onDeletePatient();
    void onRefresh();
    void onSearch();
    void onShowHistory();

private:
    void setupToolbar();     // 代码化定制工具栏
    void setupView();        // TableView + Model + 自定义代理
    void updateStatusInfo(); // 状态栏：记录数 + 开发者信息
    int  currentPatientId() const;

    Ui::MainWindow *ui = nullptr;
    PatientTableModel *m_model = nullptr;

    // 登录状态
    int m_userId = -1;
    QString m_fullName;

    // 代码化添加的工具栏控件
    QList<QAction *> m_actions;      // 登录成功后统一启用
    QAction *m_actAdd = nullptr;
    QAction *m_actEdit = nullptr;
    QAction *m_actDelete = nullptr;
    QAction *m_actHistory = nullptr;
    QLineEdit *m_editSearch = nullptr;
    QLabel *m_lbStatus = nullptr;
};

#endif // MAINWINDOW_H
