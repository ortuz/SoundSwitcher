#include "SingleInstance.h"

#include <QDebug>
#include <QLocalSocket>
#include <QThread>

SingleInstance::SingleInstance(const QString &key, QObject *parent)
    : QObject(parent)
    , m_key(key)
{
    connect(&m_server, &QLocalServer::newConnection,
            this, &SingleInstance::handleConnection);
}

SingleInstance::~SingleInstance()
{
    m_server.close();
    QLocalServer::removeServer(m_key);
}

bool SingleInstance::tryStart()
{
    for (int attempt = 0; attempt < 3; ++attempt) {
        QLocalSocket socket;
        socket.connectToServer(m_key);
        if (socket.waitForConnected(350)) {
            socket.write("show\n");
            socket.waitForBytesWritten(350);
            socket.disconnectFromServer();
            return false;
        }
        if (attempt < 2)
            QThread::msleep(120);
    }

    QLocalServer::removeServer(m_key);
    if (!m_server.listen(m_key)) {
        qWarning() << "Could not start single-instance server:" << m_server.errorString();
        // Failing to bind should not prevent the application from starting.
        return true;
    }
    return true;
}

void SingleInstance::handleConnection()
{
    while (m_server.hasPendingConnections()) {
        QLocalSocket *socket = m_server.nextPendingConnection();
        if (!socket)
            continue;

        connect(socket, &QLocalSocket::disconnected, socket, &QLocalSocket::deleteLater);
        if (socket->bytesAvailable() == 0)
            socket->waitForReadyRead(250);

        const QByteArray payload = socket->readAll();
        if (payload.contains("show")) {
            emit activationRequested();
        }
        socket->disconnectFromServer();
    }
}
