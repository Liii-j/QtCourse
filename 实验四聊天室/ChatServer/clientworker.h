#ifndef CLIENTWORKER_H
#define CLIENTWORKER_H

#include <QObject>
#include <QTcpSocket>
#include <QJsonObject>

/*
 * ClientWorker：每个客户端连接对应一个工作对象，运行在独立的子线程中。
 * 演示 Qt 多线程的 "moveToThread()" 实现方法：
 *   - 工作对象被移动到子线程，其槽函数（startWork / onReadyRead / sendJson）
 *     都在子线程的事件循环中执行；
 *   - 与主线程（服务器核心）之间全部通过"队列信号槽"跨线程通信，保证线程安全。
 */
class ClientWorker : public QObject
{
    Q_OBJECT
public:
    explicit ClientWorker(qintptr socketDescriptor, QObject *parent = nullptr);

public slots:
    void startWork();                      // 在子线程内创建 QTcpSocket 并接管描述符
    void sendJson(const QJsonObject &obj); // 跨线程队列调用，向本客户端发送 JSON
    void closeSocket();                    // 服务器关闭时通知该客户端断开

signals:
    void jsonReceived(qintptr id, const QJsonObject &obj);   // 收到客户端消息
    void clientDisconnected(qintptr id);                     // 客户端断开
    void clientError(qintptr id, const QString &message);    // 通信异常

private slots:
    void onReadyRead();
    void onDisconnected();
    void onError(QAbstractSocket::SocketError socketError);

private:
    qintptr m_socketDescriptor;
    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;   // 按行缓存的原始字节（一行 = 一个 JSON 消息）
};

#endif // CLIENTWORKER_H
