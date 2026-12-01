#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "appinfo.h"
#include "editpatientdialog.h"
#include "historydialog.h"
#include "spinboxdelegate.h"

#include <QAction>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QStatusBar>
#include <QTableView>
#include <QToolBar>
#include <QHBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // 开发者学号、姓名（实验要求 3）
    ui->lbStudentInfo->setText(AppInfo::idNameText());

    // ---------- 数据库支持 ----------
    QString err;
    if (!DatabaseManager::instance().open(&err)) {
        // 数据库连接失败：明确提示，禁用登录
        QMessageBox::critical(this, QStringLiteral("数据库错误"),
            QStringLiteral("数据库连接失败，程序无法使用。\n\n原因：%1").arg(err));
        ui->btnLogin->setEnabled(false);
        ui->editUsername->setEnabled(false);
        ui->editPassword->setEnabled(false);
        return;
    }

    setupView();
    setupToolbar();

    // ---------- 登录 ----------
    connect(ui->btnLogin, &QPushButton::clicked,
            this, &MainWindow::onLoginClicked);
    // 在密码框按回车也触发登录
    connect(ui->editPassword, &QLineEdit::returnPressed,
            this, &MainWindow::onLoginClicked);
    connect(ui->editUsername, &QLineEdit::returnPressed,
            ui->editPassword, [this]() { ui->editPassword->setFocus(); });

    ui->stack->setCurrentIndex(0);     // 先显示登录页
    ui->editUsername->setFocus();
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ---------------- 登录控制 ----------------
void MainWindow::onLoginClicked()
{
    const QString username = ui->editUsername->text().trimmed();
    const QString password = ui->editPassword->text();

    if (username.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("登录失败"),
            QStringLiteral("用户名或密码不能为空！"));
        return;
    }

    int userId = -1;
    QString fullName;
    if (DatabaseManager::instance().verifyUser(username, password, &userId, &fullName)) {
        m_userId = userId;
        m_fullName = fullName;

        DatabaseManager::instance().logHistory(userId, QStringLiteral("登录系统"));

        ui->stack->setCurrentIndex(1);      // 切换到管理界面
        setWindowTitle(QStringLiteral("医院诊疗系统 - 用户信息管理 [%1]").arg(fullName));
        for (QAction *a : m_actions)        // 启用管理功能
            a->setEnabled(true);
        m_model->select();                  // 刷新患者列表
        updateStatusInfo();
    } else {
        // 区分正确与错误凭据
        QMessageBox::warning(this, QStringLiteral("登录失败"),
            QStringLiteral("用户名或密码错误，请重新输入！"));
        ui->editPassword->clear();
        ui->editPassword->setFocus();
    }
}

// ---------------- TableView + Model + 代理 ----------------
void MainWindow::setupView()
{
    m_model = new PatientTableModel(this,
                DatabaseManager::instance().database());
    ui->tableView->setModel(m_model);

    // 自定义代理：身高、体重两列用 QSpinBox 编辑
    ui->tableView->setItemDelegateForColumn(PatientCol::Height,
        new SpinBoxDelegate(0, 250, QStringLiteral(" cm"), this));
    ui->tableView->setItemDelegateForColumn(PatientCol::Weight,
        new SpinBoxDelegate(0, 300, QStringLiteral(" kg"), this));

    // 列显示控制
    ui->tableView->hideColumn(PatientCol::Id);
    ui->tableView->hideColumn(PatientCol::Created);
    ui->tableView->resizeColumnsToContents();

    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->horizontalHeader()->setStretchLastSection(true);
}

// ---------------- 工具栏（代码化添加控件） ----------------
void MainWindow::setupToolbar()
{
    auto *toolBar = addToolBar(QStringLiteral("mainToolBar"));
    toolBar->setMovable(false);

    m_actAdd = toolBar->addAction(QStringLiteral("新增"), this, &MainWindow::onAddPatient);
    m_actEdit = toolBar->addAction(QStringLiteral("编辑"), this, &MainWindow::onEditPatient);
    m_actDelete = toolBar->addAction(QStringLiteral("删除"), this, &MainWindow::onDeletePatient);
    toolBar->addSeparator();
    m_actHistory = toolBar->addAction(QStringLiteral("操作记录"), this, &MainWindow::onShowHistory);
    toolBar->addSeparator();

    // 查询控件直接以代码方式放进工具栏
    m_editSearch = new QLineEdit(toolBar);
    m_editSearch->setPlaceholderText(QStringLiteral("按姓名/身份证/手机号查询"));
    m_editSearch->setClearButtonEnabled(true);
    m_editSearch->setFixedWidth(240);
    connect(m_editSearch, &QLineEdit::returnPressed, this, &MainWindow::onSearch);
    toolBar->addWidget(m_editSearch);

    auto *actSearch = toolBar->addAction(QStringLiteral("查询"), this, &MainWindow::onSearch);
    auto *actRefresh = toolBar->addAction(QStringLiteral("显示全部"), this, &MainWindow::onRefresh);

    // 登录前禁用所有管理动作，登录成功后在 onLoginClicked 里统一启用
    m_actions = { m_actAdd, m_actEdit, m_actDelete, m_actHistory, actSearch, actRefresh };
    for (QAction *a : m_actions)
        a->setEnabled(false);

    // 状态栏
    m_lbStatus = new QLabel(this);
    statusBar()->addWidget(m_lbStatus, 1);
    updateStatusInfo();
}

void MainWindow::onRefresh()
{
    m_editSearch->clear();
    m_model->setFilter(QString());
    m_model->select();
    updateStatusInfo();
}

void MainWindow::onSearch()
{
    // QSqlQuery 场景见 DatabaseManager；列表过滤用 model 的 filter，
    // 单引号转义防止输入破坏 SQL 结构
    const QString kw = m_editSearch->text().trimmed();
    if (kw.isEmpty()) {
        onRefresh();
        return;
    }
    QString safe = kw;
    safe.replace(QLatin1Char('\''), QStringLiteral("''"));
    m_model->setFilter(QStringLiteral(
        "name LIKE '%%1%' OR id_card LIKE '%%1%' OR mobilephone LIKE '%%1%'").arg(safe));
    m_model->select();

    updateStatusInfo();
    if (m_model->rowCount() == 0) {
        statusBar()->showMessage(QStringLiteral("查询无结果"), 3000);
    }
}

void MainWindow::updateStatusInfo()
{
    const QString info = QStringLiteral("患者记录：%1 条    %2")
                             .arg(m_model ? m_model->rowCount() : 0)
                             .arg(AppInfo::idNameText());
    if (m_lbStatus)
        m_lbStatus->setText(info);
}

int MainWindow::currentPatientId() const
{
    const QModelIndex idx = ui->tableView->selectionModel()->currentIndex();
    if (!idx.isValid())
        return -1;
    return m_model->data(m_model->index(idx.row(), PatientCol::Id)).toInt();
}

// ---------------- 新增 ----------------
void MainWindow::onAddPatient()
{
    EditPatientDialog dlg(EditPatientDialog::Add, PatientFields(), this);
    if (dlg.exec() != QDialog::Accepted)
        return;

    PatientFields p = dlg.fields();
    // 身份证号唯一性检查（重复数据场景）
    if (DatabaseManager::instance().idCardExists(p.idCard)) {
        QMessageBox::warning(this, QStringLiteral("新增失败"),
            QStringLiteral("身份证号 %1 已存在，不能重复建档！").arg(p.idCard));
        return;
    }

    QString err;
    if (!DatabaseManager::instance().addPatient(p, &err)) {
        QMessageBox::critical(this, QStringLiteral("新增失败"),
            QStringLiteral("写入数据库失败：%1").arg(err));
        return;
    }

    DatabaseManager::instance().logHistory(m_userId,
        QStringLiteral("新增患者：%1(%2)").arg(p.name, p.idCard));
    m_model->select();          // 修改后 TableView 正确刷新
    updateStatusInfo();
}

// ---------------- 修改 ----------------
void MainWindow::onEditPatient()
{
    const int id = currentPatientId();
    if (id < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
            QStringLiteral("请先在表格中选中要编辑的患者记录。"));
        return;
    }

    PatientFields p;
    p.id = id;
    p.idCard = m_model->data(m_model->index(ui->tableView->currentIndex().row(), PatientCol::IdCard)).toString();
    p.name = m_model->data(m_model->index(ui->tableView->currentIndex().row(), PatientCol::Name)).toString();
    p.sex = (m_model->data(m_model->index(ui->tableView->currentIndex().row(), PatientCol::Sex)).toString()
             == QStringLiteral("男")) ? 0 : 1;
    p.dob = m_model->data(m_model->index(ui->tableView->currentIndex().row(), PatientCol::Dob)).toString();
    p.height = m_model->data(m_model->index(ui->tableView->currentIndex().row(), PatientCol::Height)).toInt();
    p.weight = m_model->data(m_model->index(ui->tableView->currentIndex().row(), PatientCol::Weight)).toInt();
    p.mobilePhone = m_model->data(m_model->index(ui->tableView->currentIndex().row(), PatientCol::MobilePhone)).toString();
    p.age = m_model->data(m_model->index(ui->tableView->currentIndex().row(), PatientCol::Age)).toInt();

    EditPatientDialog dlg(EditPatientDialog::Edit, p, this);
    if (dlg.exec() != QDialog::Accepted)
        return;

    p = dlg.fields();

    // 身份证改成已有别人的号 -> 拒绝
    if (DatabaseManager::instance().idCardExists(p.idCard, id)) {
        QMessageBox::warning(this, QStringLiteral("修改失败"),
            QStringLiteral("身份证号 %1 已被其他患者使用！").arg(p.idCard));
        return;
    }

    QString err;
    if (!DatabaseManager::instance().updatePatient(p, &err)) {
        QMessageBox::critical(this, QStringLiteral("修改失败"),
            QStringLiteral("更新数据库失败：%1").arg(err));
        return;
    }

    DatabaseManager::instance().logHistory(m_userId,
        QStringLiteral("修改患者：%1(%2)").arg(p.name, p.idCard));
    m_model->select();
    updateStatusInfo();
}

// ---------------- 删除 ----------------
void MainWindow::onDeletePatient()
{
    const int id = currentPatientId();
    if (id < 0) {
        QMessageBox::information(this, QStringLiteral("提示"),
            QStringLiteral("请先在表格中选中要删除的患者记录。"));
        return;
    }

    const QString name = m_model->data(
        m_model->index(ui->tableView->currentIndex().row(), PatientCol::Name)).toString();

    // 删除操作进行确认（任务要求）
    const auto ret = QMessageBox::question(this, QStringLiteral("删除确认"),
        QStringLiteral("确定要删除患者“%1”（ID=%2）的记录吗？\n此操作不可恢复！")
            .arg(name).arg(id),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;

    QString err;
    if (!DatabaseManager::instance().deletePatient(id, &err)) {
        QMessageBox::critical(this, QStringLiteral("删除失败"),
            QStringLiteral("删除数据库记录失败：%1").arg(err));
        return;
    }

    DatabaseManager::instance().logHistory(m_userId,
        QStringLiteral("删除患者：%1(ID=%2)").arg(name).arg(id));
    m_model->select();
    updateStatusInfo();
}

// ---------------- 操作记录（选做） ----------------
void MainWindow::onShowHistory()
{
    HistoryDialog dlg(this);
    dlg.exec();
}
