#include "clientworker.h"

#include <QJsonDocument>
#include <QJsonParseError>
#include <QThread>
#include <QDebug>

ClientWorker::ClientWorker(qintptr socketDescriptor, QObject *parent)
    : QObject(parent),
      m_socketDescriptor(socketDescriptor)
{
}

// 本函数由 QThread::started 信号触发，运行在子线程中。
// 注意：QTcpSocket 必须在它所属的线程内创建（"对象所属线程"原则）。
void ClientWorker::startWork()
{
    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::readyRead,    this, &ClientWorker::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientWorker::onDisconnected);
    connect(m_socket, &QTcpSocket::errorOccurred,this, &ClientWorker::onError);

    if (!m_socket->setSocketDescriptor(m_socketDescriptor)) {
        qDebug() << "[Worker" << m_socketDescriptor << "] 接管套接字描述符失败";
        emit clientError(m_socketDescriptor, QStringLiteral("无法接管套接字描述符"));
        emit clientDisconnected(m_socketDescriptor);
        return;
    }
    qDebug() << "[Worker" << m_socketDescriptor << "] 由子线程"
             << QThread::currentThreadId() << "接管连接";
}

// 客户端协议：一行一个 JSON 文本（以 '\n' 分隔），避免粘包问题
void ClientWorker::onReadyRead()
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
            qDebug() << "[Worker" << m_socketDescriptor << "] JSON 解析失败:"
                     << err.errorString();
            continue;
        }
        emit jsonReceived(m_socketDescriptor, doc.object());
    }
}

void ClientWorker::sendJson(const QJsonObject &obj)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    m_socket->write(QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n');
}

void ClientWorker::closeSocket()
{
    if (m_socket && m_socket->state() == QAbstractSocket::ConnectedState)
        m_socket->disconnectFromHost();
}

void ClientWorker::onDisconnected()
{
    qDebug() << "[Worker" << m_socketDescriptor << "] 客户端已断开";
    emit clientDisconnected(m_socketDescriptor);
}

void ClientWorker::onError(QAbstractSocket::SocketError socketError)
{
    // 对端正常关闭不是异常，过滤掉避免误报
    if (socketError == QAbstractSocket::RemoteHostClosedError)
        return;
    qDebug() << "[Worker" << m_socketDescriptor << "] 套接字错误:" << m_socket->errorString();
    emit clientError(m_socketDescriptor, m_socket->errorString());
}
