#include "mainwindow.h"
#include "clientworker.h"
#include "ui_mainwindow.h"

#include <QDateTime>
#include <QJsonArray>
#include <QMetaObject>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    m_server = new ChatServer(this);
    connect(m_server, &ChatServer::newConnectionPending,
            this, &MainWindow::onNewClient);

    connect(ui->btnToggle, &QPushButton::clicked,
            this, &MainWindow::onBtnToggleClicked);

    log(QStringLiteral("服务器就绪，请设置端口后启动。"));
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ---------- 服务器启动 / 停止 ----------

void MainWindow::onBtnToggleClicked()
{
    if (!m_listening) {
        const quint16 port = static_cast<quint16>(ui->spinPort->value());
        if (m_server->listen(QHostAddress::Any, port)) {
            m_listening = true;
            ui->btnToggle->setText(QStringLiteral("停止服务器"));
            ui->labelStatus->setText(QStringLiteral("状态：正在监听端口 %1，等待客户端连接...").arg(port));
            ui->spinPort->setEnabled(false);
            log(QStringLiteral("服务器已启动，监听端口 %1").arg(port));
        } else {
            log(QStringLiteral("服务器启动失败：%1").arg(m_server->errorString()));
        }
    } else {
        // 先通知所有工作线程断开客户端（断开会自动触发 onClientDisconnected 清理）
        for (auto it = m_workers.begin(); it != m_workers.end(); ++it)
            QMetaObject::invokeMethod(it.value(), "closeSocket", Qt::QueuedConnection);
        m_server->close();
        m_listening = false;
        ui->btnToggle->setText(QStringLiteral("启动服务器"));
        ui->labelStatus->setText(QStringLiteral("状态：未启动"));
        ui->spinPort->setEnabled(true);
        log(QStringLiteral("服务器已停止。"));
    }
}

// ---------- 连接管理 ----------

void MainWindow::onNewClient(qintptr socketDescriptor)
{
    ClientWorker *worker = new ClientWorker(socketDescriptor); // 不能指定 parent（要跨线程）
    QThread *thread = new QThread(this);
    worker->moveToThread(thread);   // Qt 多线程第二种实现：moveToThread()

    // 线程结束时自动释放工作对象（跨线程删除用 deleteLater）
    connect(thread, &QThread::finished, worker, &QObject::deleteLater);
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);

    // 跨线程信号槽（自动队列连接）：工作对象在子线程发，主窗口在主线程收
    connect(worker, &ClientWorker::jsonReceived,      this, &MainWindow::onJsonReceived);
    connect(worker, &ClientWorker::clientDisconnected,this, &MainWindow::onClientDisconnected);
    connect(worker, &ClientWorker::clientError,       this, &MainWindow::onClientError);

    // 线程启动后，在子线程内创建 socket 并接管连接
    connect(thread, &QThread::started, worker, &ClientWorker::startWork);

    m_workers.insert(socketDescriptor, worker);
    m_threads.insert(socketDescriptor, thread);
    thread->start();

    log(QStringLiteral("新连接 fd=%1，已创建工作线程（线程ID=%2），当前连接数：%3")
            .arg(socketDescriptor)
            .arg(reinterpret_cast<quintptr>(QThread::currentThreadId()))
            .arg(m_workers.size()));
}

void MainWindow::onClientDisconnected(qintptr id)
{
    ClientWorker *worker = m_workers.value(id);
    QThread *thread = m_threads.value(id);
    if (!worker || !thread)
        return;
    m_workers.remove(id);
    m_threads.remove(id);

    const QString name = m_names.take(id);
    if (!name.isEmpty()) {
        // 已登录用户退出：广播系统消息 + 最新用户列表
        broadcast(QJsonObject{
            { QStringLiteral("type"), QStringLiteral("system") },
            { QStringLiteral("text"), name + QStringLiteral(" 离开了聊天室") }
        });
        broadcastUsers();
        log(QStringLiteral("客户端 fd=%1（%2）退出，当前连接数：%3")
                .arg(id).arg(name).arg(m_workers.size()));
    } else {
        log(QStringLiteral("未登录连接 fd=%1 断开，当前连接数：%2")
                .arg(id).arg(m_workers.size()));
    }

    thread->quit();   // 结束子线程事件循环
    thread->wait();   // 等待线程真正退出（finished -> deleteLater 自动释放 worker）
}

void MainWindow::onClientError(qintptr id, const QString &msg)
{
    log(QStringLiteral("客户端 fd=%1 通信异常：%2").arg(id).arg(msg));
    // 异常不断开：socket 层一般会随后触发 disconnected，由 onClientDisconnected 统一清理
}

// ---------- JSON 消息解析与分发 ----------

void MainWindow::onJsonReceived(qintptr id, const QJsonObject &obj)
{
    const QString type = obj.value(QStringLiteral("type")).toString();

    if (type == QLatin1String("login")) {
        handleLogin(id, obj);
    } else if (type == QLatin1String("msg")) {
        handleChat(id, obj);
    } else if (type == QLatin1String("private")) {
        handlePrivate(id, obj);
    } else {
        log(QStringLiteral("客户端 fd=%1 发来未知消息类型：%2").arg(id).arg(type));
    }
}

void MainWindow::handleLogin(qintptr id, const QJsonObject &obj)
{
    const QString name = obj.value(QStringLiteral("name")).toString().trimmed();

    if (name.isEmpty()) {
        sendTo(id, QJsonObject{
            { QStringLiteral("type"),  QStringLiteral("loginResult") },
            { QStringLiteral("ok"),    false },
            { QStringLiteral("reason"),QStringLiteral("昵称不能为空") }
        });
        return;
    }
    if (m_names.values().contains(name)) {
        sendTo(id, QJsonObject{
            { QStringLiteral("type"),  QStringLiteral("loginResult") },
            { QStringLiteral("ok"),    false },
            { QStringLiteral("reason"),QStringLiteral("昵称已被占用，请换一个") }
        });
        return;
    }

    m_names.insert(id, name);
    sendTo(id, QJsonObject{
        { QStringLiteral("type"), QStringLiteral("loginResult") },
        { QStringLiteral("ok"),   true }
    });

    broadcast(QJsonObject{
        { QStringLiteral("type"), QStringLiteral("system") },
        { QStringLiteral("text"), name + QStringLiteral(" 加入了聊天室") }
    });
    broadcastUsers();
    log(QStringLiteral("fd=%1 登录成功，昵称：%2，当前在线人数：%3")
            .arg(id).arg(name).arg(m_names.size()));
}

void MainWindow::handleChat(qintptr id, const QJsonObject &obj)
{
    if (!m_names.contains(id))   // 未登录不允许发言
        return;

    const QString from = m_names.value(id);
    const QString text = obj.value(QStringLiteral("text")).toString();

    broadcast(QJsonObject{
        { QStringLiteral("type"), QStringLiteral("broadcast") },
        { QStringLiteral("from"), from },
        { QStringLiteral("text"), text },
        { QStringLiteral("time"), QTime::currentTime().toString(QStringLiteral("hh:mm:ss")) }
    });
    log(QStringLiteral("[广播] %1: %2").arg(from, text));
}

void MainWindow::handlePrivate(qintptr id, const QJsonObject &obj)
{
    if (!m_names.contains(id))
        return;

    const QString from    = m_names.value(id);
    const QString to      = obj.value(QStringLiteral("to")).toString();
    const QString text    = obj.value(QStringLiteral("text")).toString();

    // 用户表是 主线程 的 QHash，此处也在主线程执行，查询线程安全
    qintptr toId = -1;
    const auto keys = m_names.keys();
    for (qintptr key : keys) {
        if (m_names.value(key) == to) { toId = key; break; }
    }

    if (toId == -1) {
        sendTo(id, QJsonObject{
            { QStringLiteral("type"), QStringLiteral("system") },
            { QStringLiteral("text"), QStringLiteral("私聊失败：用户 \"%1\" 不在线").arg(to) }
        });
        return;
    }

    sendTo(toId, QJsonObject{
        { QStringLiteral("type"), QStringLiteral("private") },
        { QStringLiteral("from"), from },
        { QStringLiteral("text"), text },
        { QStringLiteral("time"), QTime::currentTime().toString(QStringLiteral("hh:mm:ss")) }
    });
    log(QStringLiteral("[私聊] %1 -> %2: %3").arg(from, to, text));
}

// ---------- 发送辅助 ----------

void MainWindow::broadcast(const QJsonObject &obj)
{
    for (auto it = m_workers.begin(); it != m_workers.end(); ++it) {
        // 跨线程发送：队列调用，write 操作实际在目标工作对象的子线程中执行
        QMetaObject::invokeMethod(it.value(), "sendJson",
                                  Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, obj));
    }
}

void MainWindow::sendTo(qintptr id, const QJsonObject &obj)
{
    ClientWorker *worker = m_workers.value(id);
    if (worker)
        QMetaObject::invokeMethod(worker, "sendJson",
                                  Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, obj));
}

void MainWindow::broadcastUsers()
{
    QJsonArray users;
    const auto values = m_names.values();
    for (const QString &name : values)
        users.append(name);

    broadcast(QJsonObject{
        { QStringLiteral("type"), QStringLiteral("users") },
        { QStringLiteral("users"), users }
    });
}

void MainWindow::log(const QString &text)
{
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss"));
    ui->txtLog->appendPlainText(QStringLiteral("[%1] %2").arg(stamp, text));
    qDebug().noquote() << QStringLiteral("[Server] %1").arg(text);
}
