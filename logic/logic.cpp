#include "logic.h"
#include <cmath>

namespace {
    constexpr double BREAKFAST_PER_DAY = 500.0;
    constexpr double PARKING_PER_DAY = 300.0;
    constexpr double SPA_ONE_TIME = 1500.0;
}

bool BookingLogic::validateBooking(const QString &guestName, const QDate &checkIn, const QDate &checkOut) const {
    return !guestName.trimmed().isEmpty() && checkIn.isValid() && checkOut.isValid() && checkIn < checkOut;
}

int BookingLogic::calculateDays(const QDate &checkIn, const QDate &checkOut) const {
    return qMax(0, int(checkIn.daysTo(checkOut)));
}

double BookingLogic::calculateTotalRub(int days, double roomPricePerDay, bool hasBreakfast, bool hasParking, bool hasSpa) {
    if (days <= 0 || roomPricePerDay < 0) return 0.0;
    double daily = roomPricePerDay + (hasBreakfast ? BREAKFAST_PER_DAY : 0.0) + (hasParking ? PARKING_PER_DAY : 0.0);
    double total = days * daily + (hasSpa ? SPA_ONE_TIME : 0.0);
    emit calculationCompleted(total);
    return total;
}

double BookingLogic::convertToCurrency(double amountRub, double rate) const {
    if (rate <= 0.0 || amountRub <= 0.0) return 0.0;
    return std::round(amountRub / rate * 100.0) / 100.0;
}

bool BookingLogic::isRoomAvailable(const QString &room, const QStringList &occupiedRooms) const {
    return !occupiedRooms.contains(room);
}