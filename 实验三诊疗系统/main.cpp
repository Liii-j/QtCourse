#include "mainwindow.h"
#include "appinfo.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("HospitalSys"));

    MainWindow w;
    w.show();
    return app.exec();
}
