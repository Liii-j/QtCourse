#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QJsonObject>
#include <QHash>
#include <QThread>

#include "chatserver.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class ClientWorker;

/*
 * 服务器主窗口（主线程）：
 *   - 负责 TCP 监听的启动 / 停止；
 *   - 每个新连接创建一个 ClientWorker + 独立 QThread；
 *   - 维护在线用户表（连接id -> 昵称）；
 *   - 收到某客户端消息后，负责解析并分发：广播 / 私聊 / 用户列表。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // 服务器 UI 槽函数
    void onBtnToggleClicked();                          // 启动 / 停止服务器

    // 连接管理
    void onNewClient(qintptr socketDescriptor);         // 新连接 -> 创建工作线程
    void onClientDisconnected(qintptr id);              // 客户端断开 -> 清理线程并广播
    void onClientError(qintptr id, const QString &msg); // 某客户端通信异常

    // 消息解析与分发
    void onJsonReceived(qintptr id, const QJsonObject &obj);
    void handleLogin(qintptr id, const QJsonObject &obj);
    void handleChat(qintptr id, const QJsonObject &obj);
    void handlePrivate(qintptr id, const QJsonObject &obj);

private:
    void broadcast(const QJsonObject &obj);             // 向所有已登录客户端发送
    void sendTo(qintptr id, const QJsonObject &obj);    // 向指定客户端发送
    void broadcastUsers();                              // 广播最新用户列表
    void log(const QString &text);                      // 界面日志（辅助调试）

    Ui::MainWindow *ui = nullptr;
    ChatServer *m_server = nullptr;
    bool m_listening = false;

    QHash<qintptr, ClientWorker *> m_workers;  // 连接id -> 工作对象
    QHash<qintptr, QThread *>      m_threads;  // 连接id -> 工作线程
    QHash<qintptr, QString>        m_names;    // 连接id -> 昵称（已登录才存在）
};

#endif // MAINWINDOW_H
