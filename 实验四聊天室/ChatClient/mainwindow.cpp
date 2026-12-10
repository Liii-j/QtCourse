#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonParseError>
#include <QMessageBox>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    m_socket = new QTcpSocket(this);

    connect(ui->btnConnect, &QPushButton::clicked,
            this, &MainWindow::onBtnConnectClicked);
    connect(ui->btnSend, &QPushButton::clicked,
            this, &MainWindow::onBtnSendClicked);
    connect(ui->editMessage, &QLineEdit::returnPressed,
            this, &MainWindow::onBtnSendClicked);   // 回车即发送（辅助调试，方便连发）

    connect(m_socket, &QTcpSocket::connected,    this, &MainWindow::onConnected);
    connect(m_socket, &QTcpSocket::readyRead,    this, &MainWindow::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &MainWindow::onDisconnected);
    connect(m_socket, &QTcpSocket::errorOccurred,this, &MainWindow::onSocketError);

    ui->btnSend->setEnabled(false);
    setStatusConnectedUi(false);
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ---------- 连接 / 断开 ----------

void MainWindow::onBtnConnectClicked()
{
    if (m_socket->state() == QAbstractSocket::ConnectedState ||
        m_socket->state() == QAbstractSocket::ConnectingState) {
        // 主动断开
        m_socket->disconnectFromHost();
        return;
    }

    m_name = ui->editName->text().trimmed();
    if (m_name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请先输入昵称！"));
        return;
    }

    appendChat(QStringLiteral("[客户端] 正在连接服务器 %1:%2 ...")
                   .arg(ui->editHost->text()).arg(ui->spinPort->value()));
    m_socket->connectToHost(ui->editHost->text(),
                            static_cast<quint16>(ui->spinPort->value()));
}

void MainWindow::onConnected()
{
    // 连接成功后立刻发送登录请求
    sendJson(QJsonObject{
        { QStringLiteral("type"), QStringLiteral("login") },
        { QStringLiteral("name"), m_name }
    });
    appendChat(QStringLiteral("[客户端] 已连上服务器，正在登录..."));
    ui->labelStatus->setText(QStringLiteral("状态：已连接，登录中..."));
}

void MainWindow::onDisconnected()
{
    setConnectedUi(false);
    setStatusConnectedUi(false);
    m_loggedIn = false;
    m_buffer.clear();
    appendChat(QStringLiteral("[系统] 与服务器断开连接。"));
}

void MainWindow::onSocketError(QAbstractSocket::SocketError error)
{
    if (error == QAbstractSocket::RemoteHostClosedError)  // 正常断开，走 disconnected 流程
        return;
    if (error == QAbstractSocket::ConnectionRefusedError)
        appendChat(QStringLiteral("[错误] 连接被拒绝：服务器可能未启动，请检查 IP 和端口。"));
    else
        appendChat(QStringLiteral("[错误] 网络异常：%1").arg(m_socket->errorString()));
}

// ---------- 收 / 发 ----------

void MainWindow::onReadyRead()
{
    m_buffer.append(m_socket->readAll());
    int pos = 0;
    while ((pos = m_buffer.indexOf('\n')) >= 0) {
        const QByteArray line = m_buffer.left(pos);
        m_buffer.remove(0, pos + 1);
        if (line.trimmed().isEmpty())
            continue;

        QJsonParseError err{};
        const QJsonDocument doc = QJsonDocument::fromJson(line, &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject()) {
            qDebug() << "[Client] JSON 解析失败:" << err.errorString();
            continue;
        }
        handleJson(doc.object());
    }
}

void MainWindow::handleJson(const QJsonObject &obj)
{
    const QString type = obj.value(QStringLiteral("type")).toString();

    if (type == QLatin1String("loginResult")) {
        const bool ok = obj.value(QStringLiteral("ok")).toBool(false);
        if (ok) {
            m_loggedIn = true;
            setConnectedUi(true);
            appendChat(QStringLiteral("[系统] 登录成功，欢迎你，%1！").arg(m_name));
            setStatusConnectedUi(true);
        } else {
            const QString reason = obj.value(QStringLiteral("reason")).toString();
            appendChat(QStringLiteral("[系统] 登录失败：%1").arg(reason));
            m_socket->disconnectFromHost();
        }
    } else if (type == QLatin1String("users")) {
        refreshUsers(obj.value(QStringLiteral("users")).toArray());
    } else if (type == QLatin1String("broadcast")) {
        appendChat(QStringLiteral("[%1] %2 说：%3")
                       .arg(obj.value(QStringLiteral("time")).toString(),
                            obj.value(QStringLiteral("from")).toString(),
                            obj.value(QStringLiteral("text")).toString()));
    } else if (type == QLatin1String("private")) {
        appendChat(QStringLiteral("[%1]（私聊）%2 悄悄对你说：%3")
                       .arg(obj.value(QStringLiteral("time")).toString(),
                            obj.value(QStringLiteral("from")).toString(),
                            obj.value(QStringLiteral("text")).toString()));
    } else if (type == QLatin1String("system")) {
        appendChat(QStringLiteral("[系统] %1").arg(obj.value(QStringLiteral("text")).toString()));
    } else {
        qDebug() << "[Client] 未知消息类型:" << type;
    }
}

void MainWindow::onBtnSendClicked()
{
    if (!m_loggedIn) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("尚未登录，无法发送！"));
        return;
    }

    const QString text = ui->editMessage->text().trimmed();
    if (text.isEmpty())
        return;

    if (ui->comboTarget->currentIndex() == 0) {
        // 广播给所有人
        sendJson(QJsonObject{
            { QStringLiteral("type"), QStringLiteral("msg") },
            { QStringLiteral("text"), text }
        });
    } else {
        // 私聊：目标昵称取自下拉框
        sendJson(QJsonObject{
            { QStringLiteral("type"), QStringLiteral("private") },
            { QStringLiteral("to"),   ui->comboTarget->currentText() },
            { QStringLiteral("text"), text }
        });
    }
    ui->editMessage->clear();
    ui->editMessage->setFocus();
}

void MainWindow::sendJson(const QJsonObject &obj)
{
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    m_socket->write(QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n');
}

// ---------- 界面辅助 ----------

void MainWindow::refreshUsers(const QJsonArray &users)
{
    // 重建用户列表
    ui->listUsers->clear();
    const QString selected = ui->comboTarget->currentText();
    ui->comboTarget->clear();
    ui->comboTarget->addItem(QStringLiteral("所有人"));

    for (const QJsonValue &v : users) {
        const QString name = v.toString();
        ui->listUsers->addItem(name);
        ui->comboTarget->addItem(name);
    }
    // 尽量保持之前的私聊对象选择
    const int idx = ui->comboTarget->findText(selected);
    if (idx > 0)
        ui->comboTarget->setCurrentIndex(idx);
}

void MainWindow::appendChat(const QString &text)
{
    ui->txtChat->appendPlainText(text);
    qDebug().noquote() << text;
}

void MainWindow::setConnectedUi(bool connected)
{
    ui->editHost->setEnabled(!connected);
    ui->spinPort->setEnabled(!connected);
    ui->editName->setEnabled(!connected);
    ui->btnSend->setEnabled(connected);
    ui->btnConnect->setText(connected ? QStringLiteral("断开连接") : QStringLiteral("连接服务器"));
}

void MainWindow::setStatusConnectedUi(bool connected)
{
    ui->labelStatus->setText(connected ? QStringLiteral("状态：已登录")
                                       : QStringLiteral("状态：未连接"));
}
