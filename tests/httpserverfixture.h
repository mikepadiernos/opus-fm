// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QHash>
#include <QHostAddress>
#include <QList>
#include <QTcpServer>
#include <QTcpSocket>

#include <functional>

/// A request that LocalHttpServer received, with lower-case header names.
struct HttpRequest {
    QByteArray method;
    /// The request target, such as /ocs/v2.php/cloud/user?format=json.
    QByteArray target;
    QHash<QByteArray, QByteArray> headers;
    QByteArray body;
};

/**
 * An HTTP/1.1 server on the loopback interface for tests that talk to a fake
 * web service. It reads each request, with its body, answers it with the raw
 * response that the handler returns and closes the connection.
 */
class LocalHttpServer : public QTcpServer
{
public:
    using Handler = std::function<QByteArray(const HttpRequest &)>;

    using QTcpServer::QTcpServer;

    /// Listens on a free loopback port and answers requests with @p handler.
    bool start(Handler handler)
    {
        m_handler = std::move(handler);
        connect(this, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket *socket = nextPendingConnection()) {
                connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
                connect(socket, &QTcpSocket::readyRead, this, [this, socket, data = QByteArray()]() mutable {
                    data += socket->readAll();
                    const qsizetype end = data.indexOf("\r\n\r\n");
                    if (end < 0) {
                        return;
                    }
                    HttpRequest request;
                    const QList<QByteArray> lines = data.left(end).split('\n');
                    const QList<QByteArray> start = lines.first().trimmed().split(' ');
                    request.method = start.value(0);
                    request.target = start.value(1);
                    for (const QByteArray &line : lines.mid(1)) {
                        const qsizetype colon = line.indexOf(':');
                        if (colon > 0) {
                            request.headers.insert(line.left(colon).trimmed().toLower(), line.mid(colon + 1).trimmed());
                        }
                    }
                    const int length = request.headers.value("content-length").toInt();
                    if (data.size() < end + 4 + length) {
                        return;
                    }
                    request.body = data.mid(end + 4, length);
                    socket->write(m_handler(request));
                    socket->disconnectFromHost();
                });
            }
        });
        return listen(QHostAddress::LocalHost);
    }

private:
    Handler m_handler;
};
