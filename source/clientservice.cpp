#include "clientservice.h"

ClientService::ClientService(int &argc, char **argv)
    : QtService<QCoreApplication>(argc, argv, "AsmaClient")
{
    setServiceDescription("This is client service. ");
    setServiceFlags(QtServiceBase::CanBeSuspended);
    setStartupType(QtServiceController::AutoStartup);
    QString currentPath;

    currentPath = QtService::instance()->serviceFolder().replace("\\","/");
    std::string f = currentPath.toStdString();
    currentPath = f.substr(0, f.find_last_of( "\\/" )).c_str();
    QString fileName = currentPath + "/client_log.txt";

    logger = new Logger(nullptr, fileName, true, true);
    client = new AsmaClient(nullptr, currentPath);
}

ClientService::~ClientService()
{
    client->stop();
    delete client;
    delete logger;
}

void ClientService::start()
{
    client->init();
    logger->write("Client service started...");
}

void ClientService::pause()
{
    client->pause();
    logger->write("Client service paused...");
}

void ClientService::resume()
{
    client->resume();
    logger->write("Client service resumed...");
}

void ClientService::stop()
{
    client->stop();
    logger->write("Client service stopped...");
}
