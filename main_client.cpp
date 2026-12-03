#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    app.setStyle("Fusion");
    app.setStyleSheet(
        "QWidget { background-color: #F0F0F0; color: #000000; font-family: Segoe UI, sans-serif; }"
        "QGroupBox { border: 1px solid #B0B0B0; margin-top: 6px; padding-top: 10px; font-weight: bold; }"
        "QLineEdit, QComboBox, QDateEdit, QTableWidget { border: 1px solid #A0A0A0; padding: 4px; background-color: #FAFAFA; }"
        "QPushButton { background-color: #E2E2E2; border: 1px solid #777777; padding: 6px; font-weight: bold; }"
        "QPushButton:hover { background-color: #D4D4D4; }"
        "QHeaderView::section { background-color: #E0E0E0; border: 1px solid #B0B0B0; padding: 4px; }"
        "QCheckBox::indicator { border: 1px solid #000000; background-color: #F0F0F0; width: 14px; height: 14px; }"
        "QCheckBox::indicator:checked { background-color: #000000; }"
    );

    MainWindow w;
    w.show();
    return app.exec();
}