#pragma once
#include <QTcpServer>
#include <QTcpSocket>
#include <QTextStream>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QFile>
#include <QDebug>

constexpr quint16 SERVER_PORT = 5555;

class Database {
public:
    QJsonArray load() const {
        QFile file(fileName);
        return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).array() : QJsonArray();
    }
    bool save(const QJsonArray &data) const {
        QFile file(fileName);
        return file.open(QIODevice::WriteOnly) && file.write(QJsonDocument(data).toJson()) != -1;
    }
private:
    QString fileName = "database.json";
};

class HotelServer : public QTcpServer {
    Q_OBJECT
public:
    explicit HotelServer(QObject *parent = nullptr) : QTcpServer(parent), history(db.load()) {
        connect(this, &QTcpServer::newConnection, this, &HotelServer::onNewConnection);
    }
    bool start() {
        if (listen(QHostAddress::Any, SERVER_PORT)) return true;
        qCritical() << "Не удалось запустить сервер:" << errorString();
        return false;
    }
private slots:
    void onNewConnection() {
        QTcpSocket *socket = nextPendingConnection();
        clients.append(socket);
        connect(socket, &QTcpSocket::readyRead, this, &HotelServer::onReadyRead);
        connect(socket, &QTcpSocket::disconnected, this, &HotelServer::onDisconnected);
        sendHistory(socket);
    }
    void onReadyRead() {
        QTcpSocket *socket = qobject_cast<QTcpSocket*>(sender());
        while (socket && socket->canReadLine()) {
            QJsonObject obj = QJsonDocument::fromJson(socket->readLine()).object();
            QString action = obj["action"].toString();
            int index = obj["index"].toInt(-1);
            if (action == "delete" && index >= 0 && index < history.size()) {
                history.removeAt(index);
            } else if (action == "add" && isValidBooking(obj)) {
                obj.remove("action");
                history.append(obj);
            } else {
                continue;
            }
            if (!db.save(history)) qWarning() << "Не удалось сохранить database.json";
            for (QTcpSocket *client : clients) sendHistory(client);
        }
    }
    void onDisconnected() {
        QTcpSocket *socket = qobject_cast<QTcpSocket*>(sender());
        if (!socket) return;
        clients.removeAll(socket);
        socket->deleteLater();
    }
private:
    bool isValidBooking(const QJsonObject &obj) const {
        for (const char *field : {"name", "room", "checkIn", "checkOut", "services", "total"}) {
            if (obj[field].toString().isEmpty()) return false;
        }
        return true;
    }
    void sendHistory(QTcpSocket *socket) const {
        QTextStream(socket) << QJsonDocument(history).toJson(QJsonDocument::Compact) << Qt::endl;
    }
    Database db;
    QJsonArray history;
    QList<QTcpSocket*> clients;
};