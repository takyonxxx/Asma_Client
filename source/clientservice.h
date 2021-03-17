#ifndef MYSERVICE_H
#define MYSERVICE_H

#include <qtservice.h>
#include <QCoreApplication>
#include <QObject>
#include "logger.h"
#include "asmaclient.h"

class ClientService : public QtService<QCoreApplication>
{
public:
    ClientService(int &argc, char **argv);
    ~ClientService();
    void start();
    void pause();
    void resume();
    void stop();

private:
    Logger *logger{nullptr};
    AsmaClient *client{nullptr};
};

#endif // MYSERVICE_H
