#include <QtTest>
#include <QSignalSpy>
#include "logic.h"

class TestBookingLogic : public QObject {
    Q_OBJECT
private slots:
    void testValidation() {
        BookingLogic logic;
        QDate d1(2026, 5, 10);
        QDate d2(2026, 5, 15);

        QVERIFY(logic.validateBooking("Иванов И.И.", d1, d2) == true);
        QVERIFY(logic.validateBooking("", d1, d2) == false);
        QVERIFY(logic.validateBooking("Петров", d2, d1) == false);
    }

    void testCalculateDays() {
        BookingLogic logic;
        QCOMPARE(logic.calculateDays(QDate(2026, 6, 1), QDate(2026, 6, 5)), 4);
        QCOMPARE(logic.calculateDays(QDate(2026, 6, 5), QDate(2026, 6, 1)), 0);
    }

    void testCalculateTotalAndSignal() {
        BookingLogic logic;
        QSignalSpy spy(&logic, &BookingLogic::calculationCompleted);

        double total = logic.calculateTotalRub(3, 2500.0, true, true, true);
        QCOMPARE(total, 11400.0);

        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.takeFirst().at(0).toDouble(), 11400.0);

        QCOMPARE(logic.calculateTotalRub(0, 2500.0, false, false, false), 0.0);
    }

    void testCurrencyConversion() {
        BookingLogic logic;
        QCOMPARE(logic.convertToCurrency(9000.0, 90.0), 100.0);
        QCOMPARE(logic.convertToCurrency(9000.0, 0.0), 0.0);
    }

    void testRoomAvailability() {
        BookingLogic logic;
        QStringList occupied = {"№101", "№201"};
        QVERIFY(logic.isRoomAvailable("№102", occupied) == true);
        QVERIFY(logic.isRoomAvailable("№101", occupied) == false);
    }
};

QTEST_MAIN(TestBookingLogic)
#include "test_logic.moc"