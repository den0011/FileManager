#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    app.setApplicationName("Файловый менеджер");
    app.setOrganizationName("MyOrganization");
    
    MainWindow window;
    window.show();
    
    return app.exec();
}
