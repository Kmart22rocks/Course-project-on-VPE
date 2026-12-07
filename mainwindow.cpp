#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QStatusBar>

namespace {
struct Room { QString number; QString category; double price; };

const QList<Room> ROOMS = {
    {"№101", "Стандарт", 2500.0},
    {"№102", "Стандарт", 2500.0},
    {"№201", "Полулюкс", 4500.0},
    {"№301", "Люкс", 8000.0}
};

const QStringList FIELDS = {"name", "room", "checkIn", "checkOut", "services", "total"};
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Система управления гостиничным комплексом");
    resize(760, 600);

    logic = new BookingLogic(this);
    tcpClient = new TcpClient(this);
    currencyApi = new CurrencyApi(this);

    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout *mainLayout = new QVBoxLayout(central);

    QLabel *infoLabel = new QLabel("Справка: укажите дату заезда и дату выезда для оформления брони и расчета стоимости.");
    infoLabel->setStyleSheet("border: 1px solid #B0B0B0; padding: 6px; background-color: #E8E8E8; font-weight: bold;");
    mainLayout->addWidget(infoLabel);

    createForm(mainLayout);
    createHistory(mainLayout);

    connect(tcpClient, &TcpClient::historyReceived, this, &MainWindow::updateHistoryTable);
    connect(tcpClient, &TcpClient::statusChanged, this, &MainWindow::onStatusChanged);
    connect(currencyApi, &CurrencyApi::rateUpdated, this, &MainWindow::onRateUpdated);
    connect(currencyApi, &CurrencyApi::rateFailed, this, &MainWindow::onRateFailed);

    tcpClient->connectToServer();
    currencyApi->fetchUsdRate();
}

void MainWindow::createForm(QVBoxLayout *mainLayout) {
    QGroupBox *formGroup = new QGroupBox("Оформление бронирования и дополнительных услуг");
    QFormLayout *formLayout = new QFormLayout(formGroup);

    nameEdit = new QLineEdit();
    nameEdit->setPlaceholderText("Иванов Иван Иванович");

    roomCombo = new QComboBox();
    for (const Room &room : ROOMS) {
        roomCombo->addItem(QString("%1 - %2 (%3 руб/сут)")
                           .arg(room.number, room.category)
                           .arg(room.price, 0, 'f', 0));
    }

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

    connect(calcBtn, &QPushButton::clicked, this, &MainWindow::onCalculateClicked);
    connect(bookBtn, &QPushButton::clicked, this, &MainWindow::onBookClicked);
}

void MainWindow::createHistory(QVBoxLayout *mainLayout) {
    QGroupBox *historyGroup = new QGroupBox("История гостей (данные с TCP-сервера)");
    QVBoxLayout *historyLayout = new QVBoxLayout(historyGroup);

    historyTable = new QTableWidget(0, 6);
    historyTable->setHorizontalHeaderLabels({"ФИО гостя", "Номер", "Дата заезда", "Дата выезда", "Доп. услуги", "Сумма"});
    historyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    historyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    historyTable->setSelectionMode(QAbstractItemView::SingleSelection);
    historyLayout->addWidget(historyTable);

    QPushButton *deleteBtn = new QPushButton("Удалить выбранную бронь");
    historyLayout->addWidget(deleteBtn);
    mainLayout->addWidget(historyGroup);

    connect(deleteBtn, &QPushButton::clicked, this, &MainWindow::onDeleteClicked);
}

bool MainWindow::inputIsValid() {
    if (logic->validateBooking(nameEdit->text(), checkInDate->date(), checkOutDate->date())) {
        return true;
    }
    QMessageBox::warning(this, "Ошибка", "Введите ФИО гостя и убедитесь, что дата выезда позже заезда!");
    return false;
}

bool MainWindow::serverIsConnected() {
    if (tcpClient->isConnected()) return true;
    QMessageBox::warning(this, "Ошибка", "Нет соединения с сервером! Запустите сервер и перезапустите клиент.");
    return false;
}

QString MainWindow::calculateTotal() {
    const Room &room = ROOMS[roomCombo->currentIndex()];
    int days = logic->calculateDays(checkInDate->date(), checkOutDate->date());
    double totalRub = logic->calculateTotalRub(days, room.price,
                                               breakfastCheck->isChecked(),
                                               parkingCheck->isChecked(),
                                               spaCheck->isChecked());
    double totalUsd = logic->convertToCurrency(totalRub, currentUsdRate);

    QString rubText = QString::number(totalRub, 'f', 2);
    QString usdText = QString::number(totalUsd, 'f', 2);
    resultLabel->setText(QString("Итоговая стоимость: %1 руб. (%2 USD) за %3 сут.")
                         .arg(rubText, usdText).arg(days));
    return QString("%1 руб. ($%2)").arg(rubText, usdText);
}

void MainWindow::onCalculateClicked() {
    if (inputIsValid()) calculateTotal();
}

void MainWindow::onBookClicked() {
    if (!inputIsValid()) return;

    const Room &room = ROOMS[roomCombo->currentIndex()];
    QStringList occupiedRooms;
    for (int i = 0; i < historyTable->rowCount(); ++i) {
        occupiedRooms << historyTable->item(i, 1)->text();
    }
    if (!logic->isRoomAvailable(room.number, occupiedRooms)) {
        QMessageBox::warning(this, "Ошибка", "Этот номер уже занят!");
        return;
    }
    if (!serverIsConnected()) return;

    QString total = calculateTotal();

    QStringList services;
    if (breakfastCheck->isChecked()) services << "Завтрак";
    if (parkingCheck->isChecked())   services << "Парковка";
    if (spaCheck->isChecked())       services << "СПА";

    QJsonObject record;
    record["name"] = nameEdit->text().trimmed();
    record["room"] = room.number;
    record["checkIn"] = checkInDate->date().toString("dd.MM.yyyy");
    record["checkOut"] = checkOutDate->date().toString("dd.MM.yyyy");
    record["services"] = services.isEmpty() ? QString("Нет") : services.join(", ");
    record["total"] = total;

    tcpClient->sendBooking(record);
    nameEdit->clear();
}

void MainWindow::onDeleteClicked() {
    int row = historyTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Ошибка", "Выберите бронь для удаления!");
        return;
    }
    if (!serverIsConnected()) return;
    tcpClient->deleteBooking(row);
}

void MainWindow::updateHistoryTable(const QJsonArray &history) {
    historyTable->setRowCount(history.size());
    for (int row = 0; row < history.size(); ++row) {
        QJsonObject obj = history[row].toObject();
        for (int col = 0; col < FIELDS.size(); ++col) {
            historyTable->setItem(row, col, new QTableWidgetItem(obj[FIELDS[col]].toString()));
        }
    }
}

void MainWindow::onRateUpdated(double rate) {
    currentUsdRate = rate;
    rateLabel->setText(QString("1 USD = %1 руб. (ЦБ РФ)").arg(rate, 0, 'f', 2));
}

void MainWindow::onRateFailed() {
    rateLabel->setText(QString("Курс не загружен, используется курс по умолчанию: 1 USD = %1 руб.")
                       .arg(currentUsdRate, 0, 'f', 2));
}

void MainWindow::onStatusChanged(const QString &text) {
    statusBar()->showMessage(text);
}