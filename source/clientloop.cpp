#include "clientloop.h"

ClientLoop::ClientLoop(QObject *parent, asmaclient& client, QString id, QString mode)
    : QThread(parent), _client(client), _id(id), _mode(mode)
{
    qRegisterMetaType<asset>("asset");
}

ClientLoop::~ClientLoop()
{

}

void ClientLoop::stopLoop()
{
    m_stop = true;
}

void ClientLoop::run()
{
    while (true)
    {
        if(m_stop)
            break;

        if(!_client.authorized)
            continue;

        std::string sVendor;
        QJsonObject vendor{};

        char username[LOGIN_NAME_MAX];
        char osinfo[128] = {0};
        QString device, ip, mac, mask;

        networkTools.getDeviceInfo(device, ip, mac, mask);
        _client.iface = networkTools.cleanQString(device);

        if(ip != _client.ifaceIp)
        {
            _client.ifaceIp = ip;
            auto netSegment = networkTools.geNetSegment(_client.ifaceIp, mask) + "/24";
            _client.netSegment = netSegment;
        }

        if(mac != _client.ifaceMac)
        {
            _client.ifaceMac = mac;

            networkTools.getVendor(_client.ifaceMac.toStdString(), sVendor);
            if(!_client.ifaceMac.isEmpty() && !sVendor.empty() && !QString(sVendor.c_str()).contains("errors"))
            {
                vendor[_client.ifaceMac] = networkTools.cleanQString(sVendor.c_str());
                _client.vendor = (QJsonObject)(vendor);
            }
        }

        _client.hostName = networkTools.cleanQString(networkTools.getLocalHostName());
        networkTools.getLoginName(username);
        _client.loginName = networkTools.cleanQString(username);
        networkTools.getOsInfo(osinfo);
        _client.osInfo = networkTools.cleanQString(osinfo);

        asset _asset{};
        _asset.ip = _client.ifaceIp;
        _asset.mac = _client.ifaceMac;
        _asset.netSegment = _client.netSegment;
        _asset.hostname = _client.hostName;
        _asset.os = _client.osInfo;
        _asset.category = _client.type;
        _asset.softwares = networkTools.getInstalledSoftware();
        _asset.nmap["vendor"] = _client.vendor;
        _asset.nmap["osname"] = _client.osInfo;
        _asset.nmap["username"] = _client.loginName;
        _asset.nmap["device_type"] = _client.type;
        _asset.adapterId = _id;
        _asset.adapterMode = _mode;
        _asset.isClient = true;

        QJsonArray pArray{};
        QJsonObject jTcp{};

        auto portList = networkTools.getOpenPorts((char*)_asset.ip.toStdString().c_str());
        for(auto &port: portList)
        {
            if(m_stop)
                break;
            pArray.push_back(port);
            jTcp.insert(port, port);
        }

        if(pArray.size() > 0 && jTcp.size() > 0)
        {
            _asset.nmap["tcp_open"] = pArray;
            _asset.nmap["tcp"] = jTcp;
            _asset.nmap["portseen"] = jTcp;
        }

        MqttPublisher::getInstance()->update_asset(_asset);
        QThread::sleep(_client.loopPeriod.toInt());
    }
}
