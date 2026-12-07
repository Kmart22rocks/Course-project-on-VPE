#include <QCoreApplication>
#include "server.h"

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    HotelServer server;
    if (!server.start()) return 1;
    qInfo("Hotel TCP Server started on port %d...", SERVER_PORT);
    return app.exec();
}