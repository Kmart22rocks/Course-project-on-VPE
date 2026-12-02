#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    app.setStyle("Fusion");
    app.setStyleSheet(
        "QWidget { background-color: #FFFFFF; color: #000000; font-family: Segoe UI, sans-serif; }"
        "QGroupBox { border: 1px solid #CCCCCC; margin-top: 6px; padding-top: 10px; font-weight: bold; }"
        "QLineEdit, QComboBox, QDateEdit, QTableWidget { border: 1px solid #BBBBBB; padding: 4px; background-color: #FAFAFA; }"
        "QPushButton { background-color: #E6F0FA; border: 1px solid #88B0D8; padding: 6px; font-weight: bold; }"
        "QPushButton:hover { background-color: #D0E4F7; }"
        "QHeaderView::section { background-color: #F0F0F0; border: 1px solid #CCCCCC; padding: 4px; }"
    );

    MainWindow w;
    w.show();
    return app.exec();
}