#include "asmaclient.h"
#include "logger.h"

AsmaClient::AsmaClient(QObject *parent, QString &_currentPath)
    : QObject(parent), m_authorized(false), currentPath(_currentPath)
{
    qRegisterMetaType<asset>("asset");
    settingsFile = currentPath + "/sensor.ini";    
}

AsmaClient::~AsmaClient()
{
    clean();
}

void AsmaClient::init()
{
    if (QFile(settingsFile).exists())
    {
        loadSettings();
    }
    else
    {
        qDebug() << "not exists" << settingsFile;
        if( QFile(settingsFile).open( QIODevice::WriteOnly ) )
        {
            _client.hostMqtt = "broker";
            _client.hostMqttPort = "1883";
            _client.loopPeriod = "60";
            _client.uID = "client_service";
            _client.caFilePath = currentPath + "/certs/ca/ca.crt";
            _client.clientCrtFilePath = currentPath + "/certs/client/client.crt";
            _client.clientKeyFilePath = currentPath + "/certs/client/client.key";
            _client.debug = false;

            saveSettings();
        }
    }

    char username[LOGIN_NAME_MAX];
    char osinfo[128] = {0};
    QString device, ip, mac, mask;
    std::string sVendor;
    QJsonObject vendor{};

    _client.type = "client";

    networkTools.getDeviceInfo(device, ip, mac, mask);
    _client.iface = networkTools.cleanQString(device);
    _client.ifaceIp = ip;
    _client.ifaceMac = mac;
    auto netSegment = networkTools.geNetSegment(_client.ifaceIp, mask) + "/24";
    _client.netSegment = netSegment;

    networkTools.getVendor(_client.ifaceMac.toStdString(), sVendor);
    if(!_client.ifaceMac.isEmpty() && !sVendor.empty() && !QString(sVendor.c_str()).contains("errors"))
    {
        vendor[_client.ifaceMac] = networkTools.cleanQString(sVendor.c_str());
        _client.vendor = (QJsonObject)(vendor);
    }

    _client.hostName = networkTools.cleanQString(networkTools.getLocalHostName());
    networkTools.getLoginName(username);
    _client.loginName = networkTools.cleanQString(username);
    networkTools.getOsInfo(osinfo);
    _client.osInfo = networkTools.cleanQString(osinfo);
    _client.softwares = networkTools.getInstalledSoftware();

    if(_client.loopPeriod.toInt() < 60)
        _client.loopPeriod = "60";

    const QString content =
            QString("Client Info:\n   Uid : ") + _client.uID + "\n"
            + QString("   Interface : ") + _client.iface + "\n"
            + QString("   Ip : ") + _client.ifaceIp + "\n"
            + QString("   Mac : ") + _client.ifaceMac + "\n"
            + QString("   Vendor : ") + sVendor.c_str() + "\n"
            + QString("   Netsegment : ") + _client.netSegment + "\n"
            + QString("   Username : ") + _client.loginName + "\n"
            + QString("   MqttHost : ") + _client.hostMqtt + "\n"
            + QString("   MqttHost Port : ") + _client.hostMqttPort + "\n"
            + QString("   Hostaname : ") + _client.hostName + "\n"
            + QString("   Cert ca : ") + _client.caFilePath + "\n"
            + QString("   Cert crt : ") + _client.clientCrtFilePath + "\n"
            + QString("   Cert key : ") + _client.clientKeyFilePath + "\n"
            + QString("   Scan Period : ") + _client.loopPeriod + " secs";


    Logger::getInstance()->write(content);

    mosqManager = new MosqManager(this, _client);
    if(mosqManager)
    {
        connect (mosqManager, &MosqManager::mqttReceivedMessage, this, &AsmaClient::receivedMessage);
        mqttPublisher = new MqttPublisher(this, mosqManager, _client);
        mqttPublisher->start();
    }
}

void AsmaClient::pause()
{
    mosqManager->pauseLoop();
}

void AsmaClient::resume()
{
    mosqManager->resumeLoop();
}

void AsmaClient::stop()
{
    clean();
}

void AsmaClient::clean()
{
    for(auto* adapter : adapterList)
    {
        if(adapter)
        {
            adapter->stopLoop();
        }
    }

    adapterList.clear();

    if(mqttPublisher)
    {
        mqttPublisher->stopLoop();
        mqttPublisher->quit();
        mqttPublisher->wait(500);
    }

    if (mosqManager)
    {
        mosqManager->disconnectMqtt();
    }
}

void AsmaClient::loadSettings()
{
    QSettings settings(settingsFile, QSettings::IniFormat);
    _client.hostMqtt = settings.value("mqhost", "").toString();
    _client.hostMqttPort = settings.value("mqhostport", "").toString();
    _client.loopPeriod = settings.value("loopperiod").toString();
    _client.uID = settings.value("uid").toString();
    if(_client.uID.isEmpty())
        _client.uID = QString("asmaclient");
    _client.caFilePath = settings.value("caFilePath").toString();
    _client.clientCrtFilePath = settings.value("clientCrtFilePath").toString();
    _client.clientKeyFilePath = settings.value("clientKeyFilePath").toString();
    _client.debug = StringToBool(settings.value("debug").toString());
    Logger::getInstance()->setDebug(_client.debug);
    Logger::getInstance()->write(QString("Load settings: sensor.ini"));
}

void AsmaClient::saveSettings()
{
    QSettings settings(settingsFile, QSettings::IniFormat);
    settings.setValue("mqhost", _client.hostMqtt);
    settings.setValue("mqhostport", _client.hostMqttPort);
    settings.setValue("uid", _client.uID);
    settings.setValue("loopperiod", _client.loopPeriod);
    settings.setValue("caFilePath", _client.caFilePath);
    settings.setValue("clientCrtFilePath", _client.clientCrtFilePath);
    settings.setValue("clientKeyFilePath", _client.clientKeyFilePath);
    settings.setValue("debug", BoolToString(_client.debug));
    Logger::getInstance()->setDebug(_client.debug);
    Logger::getInstance()->write(QString("Saved settings: sensor.ini"));
}

void AsmaClient::receivedMessage(QMQTTMessage msg)
{
    if(!mqttPublisher)
        return;

    QJsonDocument jsonResponse = QJsonDocument::fromJson(msg.payload.toUtf8());
    QJsonObject jsonObject = jsonResponse.object();

    auto sensor = jsonObject.value("sensor").toString();

    if(!sensor.isEmpty() && sensor != _client.ifaceIp)
        return;

    //printf("%s : %s\n", msg.topic.toUtf8().toStdString().c_str(), msg.payload.toUtf8().toStdString().c_str());

    if(msg.topic == QString("uid"))
    {
        _client.uID = jsonObject.value("uid").toString() ;
        saveSettings();
        Logger::getInstance()->write(QString("Curent uid changed to : %1").arg ( _client.uID));
    }
    else if(msg.topic == QString("server_replay"))
    {
        QJsonDocument jsonResponse = QJsonDocument::fromJson(msg.payload.toUtf8());
        QJsonObject jsonObject = jsonResponse.object();
        QJsonValue res = jsonObject.value("authorized");
        auto auth = res.toVariant().toBool();
        if(auth != _client.authorized)
        {
            _client.authorized = auth;
            Logger::getInstance()->write(QString("Curent authorization changed to : %1").arg (BoolToString(_client.authorized)));
        }
    }
    else if(msg.topic == QString("sensor_initial"))
    {
        QJsonObject assets = jsonObject["assetList"].toObject();
        if(mqttPublisher)
            mqttPublisher->set_initial_assets(assets);

    }
    else if(msg.topic == QString("sensor_settings"))
    {
        for(auto* adapter : adapterList)
        {
            if(adapter)
            {
                adapter->stopLoop();
            }
        }

        adapterList.clear();

        auto jsonArray = jsonObject["adapters"].toArray();

        foreach (const QJsonValue & value, jsonArray)
        {
            QJsonObject obj = value.toObject();
            auto id = obj["_id"].toString();
            auto mode = obj["mode"].toString();

            QJsonObject sobj = obj["settings"].toObject();
            adapterId key = std::make_pair(id, mode);

            if (!mode.isEmpty())
            {
                Adapter *adapter = new Adapter(this, id, mode, _client);
                adapterList.append(adapter);
                Logger::getInstance()->write(QString("New Adapter [%1] added to sensor. Total [%2]").arg (mode).arg(adapterList.size()));
            }
        }
    }
}

Adapter *AsmaClient::getAdapter(QString& id)
{
    if(adapterList.size() == 0)
        return nullptr;

    for(auto* adapter : adapterList)
    {
        if(adapter->getKey() == id)
        {
            return adapter;
        }
    }
    return nullptr;
}
