#ifndef SERVER_H
#define SERVER_H

#include <QTcpServer>
#include <QTcpSocket>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QFile>

class HotelServer : public QTcpServer {
    Q_OBJECT
public:
    explicit HotelServer(QObject *parent = nullptr) : QTcpServer(parent) {
        loadDatabase();
        listen(QHostAddress::Any, 5555);
    }

protected:
    void incomingConnection(qintptr socketDescriptor) override {
        QTcpSocket *socket = new QTcpSocket(this);
        socket->setSocketDescriptor(socketDescriptor);
        clients.append(socket);

        socket->write(QJsonDocument(history).toJson(QJsonDocument::Compact) + "\n");

        connect(socket, &QTcpSocket::readyRead, this, [this, socket]() {
            while (socket->canReadLine()) {
                QJsonDocument doc = QJsonDocument::fromJson(socket->readLine().trimmed());
                if (doc.isObject()) {
                    QJsonObject obj = doc.object();
                    if (obj["action"].toString() == "delete") {
                        int idx = obj["index"].toInt();
                        if (idx >= 0 && idx < history.size()) {
                            history.removeAt(idx);
                        }
                    } else {
                        history.append(obj);
                    }
                    saveDatabase();
                    broadcastHistory();
                }
            }
        });

        connect(socket, &QTcpSocket::disconnected, this, [this, socket]() {
            clients.removeAll(socket);
            socket->deleteLater();
        });
    }

private:
    QList<QTcpSocket*> clients;
    QJsonArray history;

    void loadDatabase() {
        QFile file("database.json");
        if (file.open(QIODevice::ReadOnly)) {
            history = QJsonDocument::fromJson(file.readAll()).array();
        }
    }

    void saveDatabase() {
        QFile file("database.json");
        if (file.open(QIODevice::WriteOnly)) {
            file.write(QJsonDocument(history).toJson());
        }
    }

    void broadcastHistory() {
        QByteArray data = QJsonDocument(history).toJson(QJsonDocument::Compact) + "\n";
        for (QTcpSocket *client : clients) {
            client->write(data);
        }
    }
};

#endif