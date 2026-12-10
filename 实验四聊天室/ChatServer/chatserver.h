#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QTcpServer>

/*
 * ChatServer：只做一件事——覆写 incomingConnection()，
 * 把"新建连接"转换为携带 socket 描述符的信号，交给主窗口创建工作线程。
 * 这样 QTcpServer 本身仍然运行在主线程，不阻塞监听。
 */
class ChatServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr) : QTcpServer(parent) {}
signals:
    void newConnectionPending(qintptr socketDescriptor);

protected:
    void incomingConnection(qintptr socketDescriptor) override
    {
        emit newConnectionPending(socketDescriptor);
    }
};

#endif // CHATSERVER_H
