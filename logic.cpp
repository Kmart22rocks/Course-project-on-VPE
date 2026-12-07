#include "logic.h"
#include <cmath>

namespace {
    const double BREAKFAST_PER_DAY = 500.0;
    const double PARKING_PER_DAY   = 300.0;
    const double SPA_ONE_TIME      = 1500.0;
}

BookingLogic::BookingLogic(QObject *parent) : QObject(parent) {}

bool BookingLogic::validateBooking(const QString &guestName, const QDate &checkIn, const QDate &checkOut) const {
    if (guestName.trimmed().isEmpty()) return false;
    if (!checkIn.isValid() || !checkOut.isValid()) return false;
    return checkIn < checkOut;
}

int BookingLogic::calculateDays(const QDate &checkIn, const QDate &checkOut) const {
    int days = checkIn.daysTo(checkOut);
    return (days > 0) ? days : 0;
}

double BookingLogic::calculateTotalRub(int days, double roomPricePerDay, bool hasBreakfast, bool hasParking, bool hasSpa) {
    if (days <= 0 || roomPricePerDay < 0) return 0.0;

    double dailyExtras = 0.0;
    if (hasBreakfast) dailyExtras += BREAKFAST_PER_DAY;
    if (hasParking)   dailyExtras += PARKING_PER_DAY;
    double oneTimeExtras = hasSpa ? SPA_ONE_TIME : 0.0;

    double total = days * (roomPricePerDay + dailyExtras) + oneTimeExtras;
    emit calculationCompleted(total);
    return total;
}

double BookingLogic::convertToCurrency(double amountRub, double rate) const {
    if (rate <= 0.0 || amountRub <= 0.0) return 0.0;
    return std::round((amountRub / rate) * 100.0) / 100.0;
}

bool BookingLogic::isRoomAvailable(const QString &room, const QStringList &occupiedRooms) const {
    return !occupiedRooms.contains(room);
}