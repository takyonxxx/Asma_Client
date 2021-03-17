#include <QCoreApplication>
#include "clientservice.h"

int main(int argc, char *argv[])
{
    ClientService service(argc, argv);
    return service.exec();

    /*QCoreApplication a(argc, argv);

    return a.exec();*/
}
