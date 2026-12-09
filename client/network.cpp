#include "network.h"
#include <QJsonDocument>
#include <QTextStream>

TcpClient::TcpClient(QObject *parent) : QObject(parent) {
    connect(&socket, &QTcpSocket::readyRead, this, &TcpClient::onReadyRead);
    connect(&socket, &QTcpSocket::connected, this, &TcpClient::onConnected);
    connect(&socket, &QTcpSocket::disconnected, this, &TcpClient::onDisconnected);
    connect(&socket, &QTcpSocket::errorOccurred, this, &TcpClient::onError);
}

void TcpClient::connectToServer(const QString &host, quint16 port) { socket.connectToHost(host, port); }

bool TcpClient::isConnected() const { return socket.state() == QAbstractSocket::ConnectedState; }

void TcpClient::sendBooking(QJsonObject record) {
    record["action"] = "add";
    sendJson(record);
}

void TcpClient::deleteBooking(int index) { sendJson({{"action", "delete"}, {"index", index}}); }

void TcpClient::sendJson(const QJsonObject &obj) {
    if (isConnected()) QTextStream(&socket) << QJsonDocument(obj).toJson(QJsonDocument::Compact) << Qt::endl;
}

void TcpClient::onReadyRead() {
    while (socket.canReadLine()) {
        QJsonDocument doc = QJsonDocument::fromJson(socket.readLine());
        if (doc.isArray()) emit historyReceived(doc.array());
    }
}

void TcpClient::onConnected() { emit statusChanged("Подключено к серверу"); }

void TcpClient::onDisconnected() { emit statusChanged("Соединение с сервером потеряно"); }

void TcpClient::onError() { emit statusChanged(QString("Ошибка соединения: %1").arg(socket.errorString())); }

CurrencyApi::CurrencyApi(QObject *parent) : QObject(parent) {
    connect(&netManager, &QNetworkAccessManager::finished, this, &CurrencyApi::onReplyFinished);
}

void CurrencyApi::fetchUsdRate() {
    netManager.get(QNetworkRequest(QUrl("https://www.cbr-xml-daily.ru/daily_json.js")));
}

void CurrencyApi::onReplyFinished(QNetworkReply *reply) {
    double rate = QJsonDocument::fromJson(reply->readAll()).object()["Valute"].toObject()["USD"].toObject()["Value"].toDouble();
    if (rate > 0) emit rateUpdated(rate);
    else emit rateFailed();
    reply->deleteLater();
}