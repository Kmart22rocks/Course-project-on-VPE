#include "network.h"
#include <QJsonDocument>
#include <QUrl>
#include <QNetworkRequest>

TcpClient::TcpClient(QObject *parent) : QObject(parent) {
    socket = new QTcpSocket(this);
    connect(socket, &QTcpSocket::readyRead, this, &TcpClient::onReadyRead);
}

void TcpClient::connectToServer(const QString &host, quint16 port) {
    socket->connectToHost(host, port);
}

void TcpClient::sendBooking(const QJsonObject &bookingData) {
    if (socket->state() == QAbstractSocket::ConnectedState) {
        QByteArray data = QJsonDocument(bookingData).toJson(QJsonDocument::Compact) + "\n";
        socket->write(data);
    }
}

void TcpClient::onReadyRead() {
    while (socket->canReadLine()) {
        QByteArray line = socket->readLine().trimmed();
        QJsonDocument doc = QJsonDocument::fromJson(line);
        if (doc.isArray()) {
            emit historyReceived(doc.array());
        }
    }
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
    if (reply->error() == QNetworkReply::NoError) {
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        double rate = doc.object()["Valute"].toObject()["USD"].toObject()["Value"].toDouble();
        if (rate > 0) emit rateUpdated(rate);
    }
    reply->deleteLater();
}