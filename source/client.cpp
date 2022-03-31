#include "client.h"
#include "adapter.h"

#if (defined (Q_OS_WIN) || defined (Q_OS_WIN32) || defined (Q_OS_WIN64))
static pcap_if_t *device{};
#elif (defined (Q_OS_UNIX))
static char *device{};
#endif

const unsigned int BLOCK_BYTES_LENGTH = 16 * sizeof(unsigned char);

Client::Client(QObject *parent)
    : QObject(parent), m_authorized(false), host("localhost"), uid("asmaclient")
{
    mutex = new QMutex();

    QString fileName = "sensorlog.txt";
    logger = new Logger(this, fileName);

    PcapManager p_manager;

    settingsFile = QCoreApplication::applicationDirPath() + "/sensor.ini";
    if (QFile(settingsFile).exists())
        loadSettings();
    else
    {
        if( QFile(settingsFile).open( QIODevice::WriteOnly ) )
        {
           saveSettings();
        }
        else
        {
            qDebug() << "Could not open" << settingsFile << "for writing.";
            logger->write("Could not open" + settingsFile + "for writing.");
        }
    }

    device = p_manager.getDevice();
    if(device)
    {

#if defined(Q_OS_WIN)
        ifaceIp = p_manager.getLocalIp(device);
        netSegment = QString(p_manager.geNetSegment(ifaceIp)) + "/24";

#elif (defined (Q_OS_LINUX))
        settings_t ipConfig;
        p_manager.getLocalIp(ipConfig);
        ifaceIp = QString(ipConfig.at(device).c_str());
        netSegment = QString(p_manager.geNetSegment(ifaceIp)) + "/24";
#endif
    }
    else
    {
        fprintf(stderr, "Network interface not found...\n");
        logger->write("Network interface not found...");
        return;
    }

    if(device)
    {

#if defined (Q_OS_WIN)
        fprintf(stderr, "Interface: %s\nIp: %s\nNetSegment: %s\nMqtt Host: %s\n",
                device->name, ifaceIp.toStdString().c_str(), netSegment.toStdString().c_str(), host.toStdString().c_str());
        logger->write(QString("Interface: %1 Ip: %2").arg(device->name).arg(ifaceIp.toStdString().c_str()));
#elif (defined (Q_OS_LINUX))
        fprintf(stderr, "Interface: %s\nIp: %s\nNetSegment: %s\nMqtt Host: %s\n",
                device, ifaceIp.toStdString().c_str(), netSegment.toStdString().c_str(), host.toStdString().c_str());
        logger->write(QString("Interface: %1 Ip: %2").arg(device).arg(ifaceIp.toStdString().c_str()));
#endif
        int port = 1883;
        mosqManager = new MosqManager(this, logger, host, port, uid, ifaceIp, netSegment);
        if(mosqManager)
        {
            connect (mosqManager, &MosqManager::publishMessage, this, &Client::receivedMessage);
            connect (mosqManager, &MosqManager::publishMosqStarted, this, &Client::mosqStarted);
            mosqManager->start();
            asset_sources.clear();
        }
    }
}

void Client::loadSettings()
{
    QSettings settings(settingsFile, QSettings::IniFormat);
    host = settings.value("mqhost", "").toString();
    uid = settings.value("uid").toString();
    if(uid.isEmpty())
        uid = QString("1");
    fprintf(stderr, "Load settings: %s/sensor.ini\n",  QCoreApplication::applicationDirPath().toStdString().c_str());
    logger->write(QString("Load settings: %1/sensor.ini").arg(QCoreApplication::applicationDirPath().toStdString().c_str()));
}

void Client::saveSettings()
{
    QSettings settings(settingsFile, QSettings::IniFormat);
    settings.setValue("mqhost", host);
    settings.setValue("uid", uid);
    fprintf(stderr, "Saved settings: %s/sensor.ini\n",  QCoreApplication::applicationDirPath().toStdString().c_str());
    logger->write(QString("Saved settings: %1/sensor.ini").arg(QCoreApplication::applicationDirPath().toStdString().c_str()));
}

void Client::mosqStarted()
{
    if(mosqManager)
    {
        mosqManager->send_initial();
    }
}

void Client::sendMessage(QString topic, QString message)
{
    mosqManager->sendMessage(topic, message);
}

void Client::receivedMessage(QString topic, QString msg)
{
    QJsonDocument jsonResponse = QJsonDocument::fromJson(msg.toUtf8());

    QJsonObject jsonObject = jsonResponse.object();

    if(topic == QString("uid"))
    {
        uid = jsonObject.value("uid").toString() ;
        saveSettings();
        fprintf(stderr, "Curent uid changed to : %s\n", uid.toStdString().c_str());
        logger->write(QString("Curent uid changed to : %s").arg(uid.toStdString().c_str()));
        saveSettings();

        if(mosqManager)
        {
            mosqManager->stop();
            mosqManager->quit();
            mosqManager->wait();
            delete mosqManager;
            mosqManager = nullptr;
        }

        int port = 1883;
        mosqManager = new MosqManager(this, logger, host, port, uid, ifaceIp, netSegment);
        if(mosqManager)
        {
            connect (mosqManager, &MosqManager::publishMessage, this, &Client::receivedMessage);
            connect (mosqManager, &MosqManager::publishMosqStarted, this, &Client::mosqStarted);
            mosqManager->start();
            asset_sources.clear();
        }
    }
    else if(topic == QString("server_replay"))
    {
        QJsonDocument jsonResponse = QJsonDocument::fromJson(msg.toUtf8());
        QJsonObject jsonObject = jsonResponse.object();
        QJsonValue res = jsonObject.value("authorized");
        m_authorized = res.toVariant().toBool();

        QString boolAuth = m_authorized ? "true" : "false";
        /*fprintf(stderr, "%s : server_replay [authorized = %s]\n",
                QDateTime::currentDateTime().toString("dd.MM.yyyy hh:mm:ss ").toStdString().c_str(), boolAuth.toStdString().c_str());*/

    }
    else if(topic == QString("sensor_initial"))
    {
        asset_sources.clear();

        QJsonObject assets = jsonObject["assetList"].toObject();
        foreach(const QString& key, assets.keys())
        {
            QJsonValue value = assets.value(key);
            assetTimes times = std::make_pair(static_cast<double>(QDateTime::currentMSecsSinceEpoch()/1000.0),
                                              static_cast<double>(QDateTime::currentMSecsSinceEpoch()/1000.0));
            asset_sources.insert (std::pair<QString, assetTimes>(key, times));
        }

        fprintf(stderr, "Received sensor initial asset data [%d]\n", static_cast<int>(asset_sources.size()));
        logger->write(QString("Received sensor initial asset data [%1]").arg(static_cast<int>(asset_sources.size())));
    }
    else if(topic == QString("sensor_settings"))
    {
        adapters.clear();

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
            adapters.insert(std::pair<adapterId, QJsonObject>(key, sobj));


            if(mode == QString("Layer-2"))
            {
#if defined (Q_OS_WIN)
                Adapter *adapter = new Adapter(this, device->name, device, ifaceIp, mode, uid);
#elif (defined (Q_OS_LINUX))
                Adapter *adapter = new Adapter(this, device, nullptr, ifaceIp, mode, uid);
#endif
                std::string filter_exp = "arp";
                adapter->startPcap();
                adapter->setFilter(filter_exp);
                connect (adapter, &Adapter::update_asset_source, this, &Client::update_asset_source);
                adapter->start();
                adapterList.append(adapter);
            }

            fprintf(stderr, "New Adapter [%s] added to sensor. Total [%d]\n", mode.toStdString().c_str(), adapterList.size());
            logger->write(QString("New Adapter [%1] added to sensor. Total [%2]").arg(mode.toStdString().c_str()).arg(adapterList.size()));
        }
    }
}

void Client::publish_asset_source(QString& ip, QString& mac, QString& hostname,
                                  QJsonObject& nmap, QString& key, QString& mode)
{
    if(!m_authorized)
    {
        fprintf(stderr, "Sensor not authorized...\n");
        return;
    }

    QString topic = "sensor/asset";

    double cTime = static_cast<double>(getCreatedTime(ip));
    double uTime = static_cast<double>(getUpdateTime(ip));

    QJsonObject data{};

    data["sensor_name"] = ifaceIp;
    data["ip"] = ip;
    data["mac"] = mac;
    data["hostname"] = hostname;
    data["nmap"] = nmap;
    data["created"] = cTime;
    data["lastseen"] = uTime;
    data["detection_method"] = key;
    data["description"] = QString();
    data["event_type"] = "security";

    QJsonObject payload{};

    payload["sensor"] = ifaceIp;
    payload["sensor_network"] = netSegment;
    payload["uid"] = uid;
    payload["mode"] = mode;
    payload["data"] = data;

    QJsonDocument doc(payload);
    QString strPayload(doc.toJson(QJsonDocument::Compact));
    sendMessage(topic, strPayload);
}


void Client::update_asset_source(QString ip, QString mac, QString hostname, QJsonObject nmap, QString key, QString mode
                                 , double updateTime, bool update)
{
    QMutexLocker locker(mutex);

    auto currentTime = static_cast<double>(QDateTime::currentMSecsSinceEpoch()/1000.0);

    auto it = asset_sources.find(ip);
    if (it == asset_sources.end())
    {
        assetTimes times = std::make_pair(currentTime, updateTime);
        asset_sources.insert (std::pair<QString, assetTimes>(ip, times));
        setCreateTime(ip, currentTime);
        setUpdateTime(ip, updateTime);
        publish_asset_source(ip, mac, hostname, nmap, key, mode);
        const QString content =
                QLatin1String("Found Asset: ")
                + QLatin1String("Ip : ") + ip
                + QLatin1String(" Source : ") + mode
                + QLatin1String(" Total : ") + QString::number(asset_sources.size());

        qDebug() << content;
        logger->write(QString("%1").arg(content));
    }
    else if(update)
    {
        auto diff = currentTime - getUpdateTime(ip);
        if(diff >= LastSeenTime)
        {
            setUpdateTime(ip, currentTime);
            publish_asset_source(ip, mac, hostname, nmap, key, mode);
        }
    }
}

bool Client::isInAdapters(QString& id)
{
    for (auto & element : adapters)
    {
        auto adapter_id =element.first.first;
        if(adapter_id == id)
            return true;
    }
    return false;
}

double Client::getCreatedTime(QString& id)
{
    for (auto & element : asset_sources)
    {
        if(id == element.first)
        {
            return element.second.first;
        }
    }
    return 0.0;
}

double Client::getUpdateTime(QString& id)
{
    for (auto & element : asset_sources)
    {
        if(id == element.first)
        {
            return element.second.second;
        }
    }
    return 0.0;
}

void Client::setCreateTime(QString ip, double cTime)
{
    for (auto & element : asset_sources)
    {
        if(ip == element.first)
        {
            element.second.first = cTime;
        }
    }
}

void Client::setUpdateTime(QString ip, double uTime)
{
    for (auto & element : asset_sources)
    {
        if(ip == element.first)
        {
            element.second.second = uTime;
        }
    }
}

Adapter *Client::getAdapter(QString& id)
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

QJsonObject Client::getAdapterSettings(QString& key)
{
    for (auto & element : adapters)
    {
        auto adapter_key = element.first.first;
        if(adapter_key == key)
            return element.second;
    }

    return QJsonObject();
}
