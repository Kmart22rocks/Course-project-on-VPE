#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLineEdit>
#include <QComboBox>
#include <QDateEdit>
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include "logic.h"
#include "network.h"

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

private:
    BookingLogic *logic;
    TcpClient *tcpClient;
    CurrencyApi *currencyApi;

    double currentUsdRate = 90.0;

    QLineEdit *nameEdit;
    QComboBox *roomCombo;
    QDateEdit *checkInDate;
    QDateEdit *checkOutDate;
    QCheckBox *breakfastCheck;
    QCheckBox *parkingCheck;
    QCheckBox *spaCheck;
    QLabel *rateLabel;
    QLabel *resultLabel;
    QTableWidget *historyTable;
};

#endif