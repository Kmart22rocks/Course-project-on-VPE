#ifndef NETWORK_H
#define NETWORK_H

#include <QObject>
#include <QTcpSocket>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonArray>
#include <QJsonObject>

class TcpClient : public QObject {
    Q_OBJECT
public:
    explicit TcpClient(QObject *parent = nullptr);
    void connectToServer(const QString &host = "127.0.0.1", quint16 port = 5555);
    void sendBooking(const QJsonObject &bookingData);
    void deleteBooking(int index);

    signals:
        void historyReceived(const QJsonArray &history);

private slots:
    void onReadyRead();

private:
    QTcpSocket *socket;
    void sendJson(const QJsonObject &obj);
};

class CurrencyApi : public QObject {
    Q_OBJECT
public:
    explicit CurrencyApi(QObject *parent = nullptr);
    void fetchUsdRate();

    signals:
        void rateUpdated(double usdRate);

private slots:
    void onReplyFinished(QNetworkReply *reply);

private:
    QNetworkAccessManager *netManager;
};

#endif