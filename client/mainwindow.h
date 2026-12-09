#pragma once
#include <QMainWindow>
#include "logic.h"
#include "network.h"

class QVBoxLayout;
class QLineEdit;
class QComboBox;
class QDateEdit;
class QCheckBox;
class QLabel;
class QTableWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
private slots:
    void onCalculateClicked();
    void onBookClicked();
    void onDeleteClicked();
    void updateHistoryTable(const QJsonArray &history);
    void onRateUpdated(double rate);
    void onRateFailed();
    void onStatusChanged(const QString &text);
private:
    void createForm(QVBoxLayout *mainLayout);
    void createHistory(QVBoxLayout *mainLayout);
    void warn(const QString &text);
    bool inputIsValid();
    bool serverIsConnected();
    QString calculateTotal();

    BookingLogic logic;
    TcpClient tcpClient;
    CurrencyApi currencyApi;
    double currentUsdRate = 90.0;
    QLineEdit *nameEdit;
    QComboBox *roomCombo;
    QDateEdit *checkInDate, *checkOutDate;
    QCheckBox *breakfastCheck, *parkingCheck, *spaCheck;
    QLabel *rateLabel, *resultLabel;
    QTableWidget *historyTable;
};