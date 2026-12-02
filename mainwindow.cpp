#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Система управления гостиничным комплексом");
    resize(700, 520);

    logic = new BookingLogic(this);
    tcpClient = new TcpClient(this);
    currencyApi = new CurrencyApi(this);

    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout *mainLayout = new QVBoxLayout(central);

    QGroupBox *formGroup = new QGroupBox("Оформление бронирования и дополнительных услуг");
    QFormLayout *formLayout = new QFormLayout(formGroup);

    nameEdit = new QLineEdit();
    nameEdit->setPlaceholderText("Например: Иванов Иван Иванович");

    roomCombo = new QComboBox();
    roomCombo->addItem("№101 - Стандарт (2500 руб/сут)", 2500.0);
    roomCombo->addItem("№102 - Стандарт (2500 руб/сут)", 2500.0);
    roomCombo->addItem("№201 - Полулюкс (4500 руб/сут)", 4500.0);
    roomCombo->addItem("№301 - Люкс (8000 руб/сут)", 8000.0);

    checkInDate = new QDateEdit(QDate::currentDate());
    checkInDate->setCalendarPopup(true);
    checkOutDate = new QDateEdit(QDate::currentDate().addDays(2));
    checkOutDate->setCalendarPopup(true);

    breakfastCheck = new QCheckBox("Завтрак (+500 руб/сутки)");
    parkingCheck = new QCheckBox("Парковка (+300 руб/сутки)");
    spaCheck = new QCheckBox("СПА-зона (+1500 руб разово)");

    rateLabel = new QLabel("Курс ЦБ РФ (API): загрузка...");
    resultLabel = new QLabel("Итоговая стоимость: 0 руб. (0 USD)");
    resultLabel->setStyleSheet("font-weight: bold; font-size: 14px;");

    formLayout->addRow("ФИО гостя:", nameEdit);
    formLayout->addRow("Номер:", roomCombo);
    formLayout->addRow("Дата заезда:", checkInDate);
    formLayout->addRow("Дата выезда:", checkOutDate);
    formLayout->addRow("Доп. услуги:", breakfastCheck);
    formLayout->addRow("", parkingCheck);
    formLayout->addRow("", spaCheck);
    formLayout->addRow("Валюта:", rateLabel);
    formLayout->addRow("Расчет:", resultLabel);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    QPushButton *calcBtn = new QPushButton("Рассчитать стоимость");
    QPushButton *bookBtn = new QPushButton("Забронировать номер");
    btnLayout->addWidget(calcBtn);
    btnLayout->addWidget(bookBtn);
    formLayout->addRow(btnLayout);

    mainLayout->addWidget(formGroup);

    QGroupBox *historyGroup = new QGroupBox("История гостей (данные с TCP-сервера)");
    QVBoxLayout *historyLayout = new QVBoxLayout(historyGroup);

    historyTable = new QTableWidget(0, 5);
    historyTable->setHorizontalHeaderLabels({"ФИО гостя", "Номер", "Суток", "Доп. услуги", "Сумма"});
    historyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    historyLayout->addWidget(historyTable);

    mainLayout->addWidget(historyGroup);

    connect(calcBtn, &QPushButton::clicked, this, &MainWindow::onCalculateClicked);
    connect(bookBtn, &QPushButton::clicked, this, &MainWindow::onBookClicked);
    connect(tcpClient, &TcpClient::historyReceived, this, &MainWindow::updateHistoryTable);
    connect(currencyApi, &CurrencyApi::rateUpdated, this, &MainWindow::onRateUpdated);

    tcpClient->connectToServer();
    currencyApi->fetchUsdRate();
}

void MainWindow::onRateUpdated(double rate) {
    currentUsdRate = rate;
    rateLabel->setText(QString("1 USD = %1 руб. (ЦБ РФ)").arg(rate));
}

void MainWindow::onCalculateClicked() {
    if (!logic->validateBooking(nameEdit->text(), checkInDate->date(), checkOutDate->date())) {
        QMessageBox::warning(this, "Ошибка", "Введите ФИО гостя и убедитесь, что дата выезда позже заезда!");
        return;
    }
    int days = logic->calculateDays(checkInDate->date(), checkOutDate->date());
    double pricePerDay = roomCombo->currentData().toDouble();
    double totalRub = logic->calculateTotalRub(days, pricePerDay,
                                               breakfastCheck->isChecked(),
                                               parkingCheck->isChecked(),
                                               spaCheck->isChecked());
    double totalUsd = logic->convertToCurrency(totalRub, currentUsdRate);

    resultLabel->setText(QString("Итоговая стоимость: %1 руб. (%2 USD) за %3 сут.")
                         .arg(totalRub).arg(totalUsd).arg(days));
}

void MainWindow::onBookClicked() {
    if (!logic->validateBooking(nameEdit->text(), checkInDate->date(), checkOutDate->date())) {
        QMessageBox::warning(this, "Ошибка", "Проверьте правильность введенных данных!");
        return;
    }
    onCalculateClicked();

    int days = logic->calculateDays(checkInDate->date(), checkOutDate->date());
    double pricePerDay = roomCombo->currentData().toDouble();
    double totalRub = logic->calculateTotalRub(days, pricePerDay,
                                               breakfastCheck->isChecked(),
                                               parkingCheck->isChecked(),
                                               spaCheck->isChecked());
    double totalUsd = logic->convertToCurrency(totalRub, currentUsdRate);

    QStringList services;
    if (breakfastCheck->isChecked()) services << "Завтрак";
    if (parkingCheck->isChecked())   services << "Парковка";
    if (spaCheck->isChecked())       services << "СПА";

    QJsonObject record;
    record["name"] = nameEdit->text().trimmed();
    record["room"] = roomCombo->currentText().split(" - ").first();
    record["days"] = days;
    record["services"] = services.isEmpty() ? "Нет" : services.join(", ");
    record["total"] = QString("%1 руб. ($%2)").arg(totalRub).arg(totalUsd);

    tcpClient->sendBooking(record);
    nameEdit->clear();
}

void MainWindow::updateHistoryTable(const QJsonArray &history) {
    historyTable->setRowCount(0);
    for (int i = 0; i < history.size(); ++i) {
        QJsonObject obj = history[i].toObject();
        historyTable->insertRow(i);
        historyTable->setItem(i, 0, new QTableWidgetItem(obj["name"].toString()));
        historyTable->setItem(i, 1, new QTableWidgetItem(obj["room"].toString()));
        historyTable->setItem(i, 2, new QTableWidgetItem(QString::number(obj["days"].toInt())));
        historyTable->setItem(i, 3, new QTableWidgetItem(obj["services"].toString()));
        historyTable->setItem(i, 4, new QTableWidgetItem(obj["total"].toString()));
    }
}