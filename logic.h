#ifndef LOGIC_H
#define LOGIC_H

#include <QObject>
#include <QDate>
#include <QString>
#include <QStringList>

class BookingLogic : public QObject {
    Q_OBJECT
public:
    explicit BookingLogic(QObject *parent = nullptr);

    bool validateBooking(const QString &guestName, const QDate &checkIn, const QDate &checkOut) const;
    int calculateDays(const QDate &checkIn, const QDate &checkOut) const;
    double calculateTotalRub(int days, double roomPricePerDay, bool hasBreakfast, bool hasParking, bool hasSpa);
    double convertToCurrency(double amountRub, double rate) const;
    bool isRoomAvailable(const QString &room, const QStringList &occupiedRooms) const;

    signals:
        void calculationCompleted(double totalRub);
};

#endif