#include "mainwindow.h"
#include <QtWidgets>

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

    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *mainLayout = new QVBoxLayout(central);

    auto *infoLabel = new QLabel("Справка: укажите дату заезда и дату выезда для оформления брони и расчета стоимости.");
    infoLabel->setStyleSheet("border: 1px solid #B0B0B0; padding: 6px; background-color: #E8E8E8; font-weight: bold;");
    mainLayout->addWidget(infoLabel);

    createForm(mainLayout);
    createHistory(mainLayout);

    connect(&tcpClient, &TcpClient::historyReceived, this, &MainWindow::updateHistoryTable);
    connect(&tcpClient, &TcpClient::statusChanged, this, &MainWindow::onStatusChanged);
    connect(&currencyApi, &CurrencyApi::rateUpdated, this, &MainWindow::onRateUpdated);
    connect(&currencyApi, &CurrencyApi::rateFailed, this, &MainWindow::onRateFailed);

    tcpClient.connectToServer();
    currencyApi.fetchUsdRate();
}

void MainWindow::createForm(QVBoxLayout *mainLayout) {
    auto *formGroup = new QGroupBox("Оформление бронирования и дополнительных услуг");
    auto *formLayout = new QFormLayout(formGroup);

    nameEdit = new QLineEdit;
    nameEdit->setPlaceholderText("Иванов Иван Иванович");

    roomCombo = new QComboBox;
    for (const Room &room : ROOMS) {
        roomCombo->addItem(QString("%1 - %2 (%3 руб/сут)").arg(room.number, room.category).arg(room.price, 0, 'f', 0));
    }

    checkInDate = new QDateEdit(QDate::currentDate());
    checkOutDate = new QDateEdit(QDate::currentDate().addDays(2));
    checkInDate->setCalendarPopup(true);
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

    auto *calcBtn = new QPushButton("Рассчитать стоимость");
    auto *bookBtn = new QPushButton("Забронировать номер");
    auto *btnLayout = new QHBoxLayout;
    btnLayout->addWidget(calcBtn);
    btnLayout->addWidget(bookBtn);
    formLayout->addRow(btnLayout);
    mainLayout->addWidget(formGroup);

    connect(calcBtn, &QPushButton::clicked, this, &MainWindow::onCalculateClicked);
    connect(bookBtn, &QPushButton::clicked, this, &MainWindow::onBookClicked);
}

void MainWindow::createHistory(QVBoxLayout *mainLayout) {
    auto *historyGroup = new QGroupBox("История гостей (данные с TCP-сервера)");
    auto *historyLayout = new QVBoxLayout(historyGroup);

    historyTable = new QTableWidget(0, 6);
    historyTable->setHorizontalHeaderLabels({"ФИО гостя", "Номер", "Дата заезда", "Дата выезда", "Доп. услуги", "Сумма"});
    historyTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    historyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    historyTable->setSelectionMode(QAbstractItemView::SingleSelection);
    historyLayout->addWidget(historyTable);

    auto *deleteBtn = new QPushButton("Удалить выбранную бронь");
    historyLayout->addWidget(deleteBtn);
    mainLayout->addWidget(historyGroup);

    connect(deleteBtn, &QPushButton::clicked, this, &MainWindow::onDeleteClicked);
}

void MainWindow::warn(const QString &text) {
    QMessageBox::warning(this, "Ошибка", text);
}

bool MainWindow::inputIsValid() {
    bool ok = logic.validateBooking(nameEdit->text(), checkInDate->date(), checkOutDate->date());
    if (!ok) warn("Введите ФИО гостя и убедитесь, что дата выезда позже заезда!");
    return ok;
}

bool MainWindow::serverIsConnected() {
    bool ok = tcpClient.isConnected();
    if (!ok) warn("Нет соединения с сервером! Запустите сервер и перезапустите клиент.");
    return ok;
}

QString MainWindow::calculateTotal() {
    const Room &room = ROOMS[roomCombo->currentIndex()];
    int days = logic.calculateDays(checkInDate->date(), checkOutDate->date());
    double totalRub = logic.calculateTotalRub(days, room.price, breakfastCheck->isChecked(),
                                              parkingCheck->isChecked(), spaCheck->isChecked());
    QString rubText = QString::number(totalRub, 'f', 2);
    QString usdText = QString::number(logic.convertToCurrency(totalRub, currentUsdRate), 'f', 2);
    resultLabel->setText(QString("Итоговая стоимость: %1 руб. (%2 USD) за %3 сут.").arg(rubText, usdText).arg(days));
    return QString("%1 руб. ($%2)").arg(rubText, usdText);
}

void MainWindow::onCalculateClicked() {
    if (inputIsValid()) calculateTotal();
}

void MainWindow::onBookClicked() {
    if (!inputIsValid()) return;

    const Room &room = ROOMS[roomCombo->currentIndex()];
    QStringList occupiedRooms;
    for (int i = 0; i < historyTable->rowCount(); ++i) occupiedRooms << historyTable->item(i, 1)->text();
    if (!logic.isRoomAvailable(room.number, occupiedRooms)) {
        warn("Этот номер уже занят!");
        return;
    }
    if (!serverIsConnected()) return;

    QString total = calculateTotal();
    QStringList services;
    if (breakfastCheck->isChecked()) services << "Завтрак";
    if (parkingCheck->isChecked()) services << "Парковка";
    if (spaCheck->isChecked()) services << "СПА";

    tcpClient.sendBooking({{"name", nameEdit->text().trimmed()},
                           {"room", room.number},
                           {"checkIn", checkInDate->date().toString("dd.MM.yyyy")},
                           {"checkOut", checkOutDate->date().toString("dd.MM.yyyy")},
                           {"services", services.isEmpty() ? QString("Нет") : services.join(", ")},
                           {"total", total}});
    nameEdit->clear();
}

void MainWindow::onDeleteClicked() {
    int row = historyTable->currentRow();
    if (row < 0) {
        warn("Выберите бронь для удаления!");
        return;
    }
    if (serverIsConnected()) tcpClient.deleteBooking(row);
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
    rateLabel->setText(QString("Курс не загружен, используется курс по умолчанию: 1 USD = %1 руб.").arg(currentUsdRate, 0, 'f', 2));
}

void MainWindow::onStatusChanged(const QString &text) {
    statusBar()->showMessage(text);
}