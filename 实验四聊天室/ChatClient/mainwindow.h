#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTcpSocket>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

/*
 * 聊天室客户端：
 *   - QTcpSocket 运行在主线程事件循环中（GUI 程序本身有事件循环，收发均异步非阻塞）；
 *   - 收到 JSON 后解析：登录结果 / 用户列表 / 广播 / 私聊 / 系统消息；
 *   - 发送消息时按目标（所有人 / 指定用户）构造不同的 JSON。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // UI 槽函数
    void onBtnConnectClicked();
    void onBtnSendClicked();

    // 通信槽函数
    void onConnected();
    void onReadyRead();
    void onDisconnected();
    void onSocketError(QAbstractSocket::SocketError error);

private:
    void handleJson(const QJsonObject &obj);
    void sendJson(const QJsonObject &obj);
    void refreshUsers(const QJsonArray &users);
    void appendChat(const QString &text);
    void setConnectedUi(bool connected);
    void setStatusConnectedUi(bool connected);

    Ui::MainWindow *ui = nullptr;
    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;      // 按行缓存，一行一个 JSON
    QString m_name;           // 本机昵称
    bool m_loggedIn = false;
};

#endif // MAINWINDOW_H
