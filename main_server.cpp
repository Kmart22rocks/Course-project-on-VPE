#include <QCoreApplication>
#include <QDebug>
#include "server.h"

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    HotelServer server;
    qInfo() << "Hotel TCP Server started on port 5555...";
    return app.exec();
}