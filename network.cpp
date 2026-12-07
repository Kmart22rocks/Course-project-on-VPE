#include "network.h"
#include <QJsonDocument>
#include <QTextStream>
#include <QUrl>
#include <QNetworkRequest>

TcpClient::TcpClient(QObject *parent) : QObject(parent) {
    socket = new QTcpSocket(this);
    connect(socket, &QTcpSocket::readyRead, this, &TcpClient::onReadyRead);
    connect(socket, &QTcpSocket::connected, this, &TcpClient::onConnected);
    connect(socket, &QTcpSocket::disconnected, this, &TcpClient::onDisconnected);
    connect(socket, &QTcpSocket::errorOccurred, this, &TcpClient::onError);
}

void TcpClient::connectToServer(const QString &host, quint16 port) {
    socket->connectToHost(host, port);
}

bool TcpClient::isConnected() const {
    return socket->state() == QAbstractSocket::ConnectedState;
}

void TcpClient::sendJson(const QJsonObject &obj) {
    if (isConnected()) {
        QTextStream out(socket);
        out << QJsonDocument(obj).toJson(QJsonDocument::Compact) << Qt::endl;
    }
}

void TcpClient::sendBooking(const QJsonObject &bookingData) {
    QJsonObject obj = bookingData;
    obj["action"] = "add";
    sendJson(obj);
}

void TcpClient::deleteBooking(int index) {
    QJsonObject obj;
    obj["action"] = "delete";
    obj["index"] = index;
    sendJson(obj);
}

void TcpClient::onReadyRead() {
    while (socket->canReadLine()) {
        QJsonDocument doc = QJsonDocument::fromJson(socket->readLine().trimmed());
        if (doc.isArray()) {
            emit historyReceived(doc.array());
        }
    }
}

void TcpClient::onConnected() {
    emit statusChanged("Подключено к серверу");
}

void TcpClient::onDisconnected() {
    emit statusChanged("Соединение с сервером потеряно");
}

void TcpClient::onError() {
    emit statusChanged(QString("Ошибка соединения: %1").arg(socket->errorString()));
}

CurrencyApi::CurrencyApi(QObject *parent) : QObject(parent) {
    netManager = new QNetworkAccessManager(this);
    connect(netManager, &QNetworkAccessManager::finished, this, &CurrencyApi::onReplyFinished);
}

void CurrencyApi::fetchUsdRate() {
    QUrl url("https://www.cbr-xml-daily.ru/daily_json.js");
    netManager->get(QNetworkRequest(url));
}

void CurrencyApi::onReplyFinished(QNetworkReply *reply) {
    double rate = 0.0;
    if (reply->error() == QNetworkReply::NoError) {
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        rate = doc.object()["Valute"].toObject()["USD"].toObject()["Value"].toDouble();
    }
    if (rate > 0) emit rateUpdated(rate);
    else          emit rateFailed();
    reply->deleteLater();
}