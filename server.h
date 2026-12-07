#ifndef SERVER_H
#define SERVER_H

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
    explicit Database(const QString &fileName = "database.json") : fileName(fileName) {}

    QJsonArray load() const {
        QFile file(fileName);
        if (!file.open(QIODevice::ReadOnly)) return QJsonArray();
        return QJsonDocument::fromJson(file.readAll()).array();
    }

    bool save(const QJsonArray &data) const {
        QFile file(fileName);
        if (!file.open(QIODevice::WriteOnly)) return false;
        return file.write(QJsonDocument(data).toJson()) != -1;
    }

private:
    QString fileName;
};

class HotelServer : public QTcpServer {
    Q_OBJECT
public:
    explicit HotelServer(QObject *parent = nullptr) : QTcpServer(parent) {
        history = db.load();
        connect(this, &QTcpServer::newConnection, this, &HotelServer::onNewConnection);
    }

    bool start() {
        if (!listen(QHostAddress::Any, SERVER_PORT)) {
            qCritical() << "Не удалось запустить сервер:" << errorString();
            return false;
        }
        return true;
    }

private slots:
    void onNewConnection() {
        QTcpSocket *socket = nextPendingConnection();
        clients.append(socket);
        connect(socket, &QTcpSocket::readyRead, this, &HotelServer::onReadyRead);
        connect(socket, &QTcpSocket::disconnected, this, &HotelServer::onDisconnected);
        sendLine(socket, QJsonDocument(history).toJson(QJsonDocument::Compact));
    }

    void onReadyRead() {
        QTcpSocket *socket = qobject_cast<QTcpSocket*>(sender());
        if (!socket) return;

        while (socket->canReadLine()) {
            QJsonDocument doc = QJsonDocument::fromJson(socket->readLine().trimmed());
            if (!doc.isObject()) continue;

            QJsonObject obj = doc.object();
            QString action = obj["action"].toString();

            if (action == "delete") {
                int index = obj["index"].toInt(-1);
                if (index < 0 || index >= history.size()) continue;
                history.removeAt(index);
            } else if (action == "add" && isValidBooking(obj)) {
                obj.remove("action");
                history.append(obj);
            } else {
                continue;
            }

            if (!db.save(history)) qWarning() << "Не удалось сохранить database.json";
            broadcastHistory();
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
        static const QStringList fields = {"name", "room", "checkIn", "checkOut", "services", "total"};
        for (const QString &field : fields) {
            if (obj[field].toString().isEmpty()) return false;
        }
        return true;
    }

    void sendLine(QTcpSocket *socket, const QByteArray &json) {
        QTextStream out(socket);
        out << json << Qt::endl;
    }

    void broadcastHistory() {
        QByteArray data = QJsonDocument(history).toJson(QJsonDocument::Compact);
        for (QTcpSocket *client : clients) {
            sendLine(client, data);
        }
    }

    Database db;
    QList<QTcpSocket*> clients;
    QJsonArray history;
};

#endif