#include <QApplication>
#include "views/AuthWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    AuthWindow fenetre;
    fenetre.show();

    return app.exec();
}