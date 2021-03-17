#include "sniffer.h"
#include "logger.h"
#define BUFSIZE 2048
#define SnifferSendArpPeriod 10

Sniffer::Sniffer(QObject *parent, asmaclient& client, QString &id, QString &mode)
    : QThread(parent), _client(client), m_id(id), m_mode(mode)
{
    if(segmentIpList.length() == 0)
    {
        char* mask = (char *)"255.255.255.0";
        std::string s = _client.ifaceIp.toStdString();
        char *c_ip = const_cast<char*>(s.c_str());
        struct in_addr ipaddress, subnetmask;

        inet_pton(AF_INET, c_ip, &ipaddress);
        inet_pton(AF_INET, mask, &subnetmask);

        unsigned long first_ip = ntohl(ipaddress.s_addr & subnetmask.s_addr);
        unsigned long last_ip = ntohl(ipaddress.s_addr | ~(subnetmask.s_addr));

        for (unsigned long ip = first_ip; ip <= last_ip; ++ip) {
            unsigned long long_address = htonl(ip);
            struct in_addr addr;
            addr.s_addr = long_address;
            auto sip = inet_ntoa(addr);
            segmentIpList.append(sip);
        }
    }
}

Sniffer::~Sniffer()
{
    m_stop = true;    
}

void Sniffer::stopLoop()
{
    m_stop = true;
}

void Sniffer::run()
{
    int sock_raw;
    sock_raw = socket(PF_PACKET , SOCK_RAW , htons(ETH_P_ALL));//all packets

    if (sock_raw < 0) {       
        Logger::getInstance()->write(QString("Socket Error : %1").arg (strerror(errno)));
        return;
    }

    struct timeval timeout;
    timeout.tv_sec  = 1;
    timeout.tv_usec = 0;

    if (setsockopt(sock_raw, SOL_SOCKET, SO_RCVTIMEO, (const char*)(&timeout), sizeof(timeout)) < 0) {
        Logger::getInstance()->write(QString("failed to set socket timeout."));
        return;
    }

    StartSniffing(sock_raw);
    close(sock_raw);
}

void Sniffer::StartSniffing(unsigned int sniffer)
{
    char *Buffer = (char *)malloc(BUFSIZE); //Its Big!
    int mangobyte;

    if (Buffer == NULL)
    {
        Logger::getInstance()->write(QString("malloc() failed."));
        return;
    }

    do
    {
        if (m_stop)
            break;

        //mangobyte = recv( sniffer, Buffer, BUFSIZE, 0 );
        mangobyte = recvfrom(sniffer , Buffer , BUFSIZE , 0 , 0 , 0); //Eat as much as u can
        if(mangobyte > 0)
        {
            ProcessPacket(Buffer, mangobyte);
        }
        QThread::msleep(10);
    }
    while (mangobyte > 0);

    free(Buffer);
}

void Sniffer::ProcessPacket(char* buffer, int size)
{
    struct ether_header *eth_header{};
    eth_header = (struct ether_header *) buffer;
    auto type = ntohs(eth_header->ether_type);
    QString hexType = QString("%1").arg(type, 4, 16, QLatin1Char( '0' ));

    if(type == ETHERTYPE_ARP )//layer-2
    {
        processArpPacket(buffer, size);
    }
}

void Sniffer::processArpPacket(char* buffer, int size)
{
    struct ether_arp * arp_packet{};

    arp_packet = (struct ether_arp *)(buffer + 14);
    struct arphdr arpheader = arp_packet->ea_hdr;
    auto type = arpheader.ar_op;

    if(ntohs(type) == ARP_REQUEST || ntohs(type) == ARP_REPLY)
    {
        if (ntohs(arpheader.ar_pro) != ETHERTYPE_IP) //? "IPv4
            return;

        auto sip = std::to_string(arp_packet->arp_spa[0]) + "."
                + std::to_string(arp_packet->arp_spa[1]) + "."
                + std::to_string(arp_packet->arp_spa[2]) + "."
                + std::to_string(arp_packet->arp_spa[3]);

        auto smac = intToHexString(arp_packet->arp_sha[0]) + ":" +
                intToHexString(arp_packet->arp_sha[1]) + ":" +
                intToHexString(arp_packet->arp_sha[2]) + ":" +
                intToHexString(arp_packet->arp_sha[3]) + ":" +
                intToHexString(arp_packet->arp_sha[4]) + ":" +
                intToHexString(arp_packet->arp_sha[5]);

        /*auto dip = std::to_string(arp_packet->arp_tpa[0]) + "."
                + std::to_string(arp_packet->arp_tpa[1]) + "."
                + std::to_string(arp_packet->arp_tpa[2]) + "."
                + std::to_string(arp_packet->arp_tpa[3]);

        auto dmac = intToHexString(arp_packet->arp_tha[0]) + ":" +
                intToHexString(arp_packet->arp_tha[1]) + ":" +
                intToHexString(arp_packet->arp_tha[2]) + ":" +
                intToHexString(arp_packet->arp_tha[3]) + ":" +
                intToHexString(arp_packet->arp_tha[4]) + ":" +
                intToHexString(arp_packet->arp_tha[5]);*/

        auto srcIp = QString(sip.c_str());
        auto srcMac = QString(smac.c_str());
        //auto destIp = QString(dip.c_str());
        //auto destMac = QString(dmac.c_str());


        if(validateIP(srcIp.toStdString()) && _client.ifaceIp != srcIp)
        {
            asset m_asset{};
            QString hostname{};
            QJsonArray pArray{};
            QJsonObject jTcp{};
            QJsonObject vendor{};

            m_asset.ip = srcIp;
            m_asset.mac = srcMac;
            m_asset.adapterId = m_id;
            m_asset.adapterMode = m_mode;

            auto it = asset_hostnames.find(m_asset.ip);
            if (it == asset_hostnames.end())
            {
                auto hostname = QString(networkTools.getHostName(m_asset.ip));
                if(!hostname.isEmpty())
                {
                    asset_hostnames.insert (std::pair<QString, QString>(m_asset.ip, hostname));
                    m_asset.hostname = hostname;
                }
            }
            else
            {
                hostname = it->second;
            }

            it = asset_vendors.find(m_asset.ip);
            if (it == asset_vendors.end())
            {
                std::string sVendor;

                networkTools.getVendor(m_asset.mac.toStdString(), sVendor);
                if(!sVendor.empty() && !QString(sVendor.c_str()).contains("errors"))
                {
                    vendor[m_asset.mac] = sVendor.c_str();
                    m_asset.nmap["vendor"] = vendor;
                    asset_vendors.insert (std::pair<QString, QString>(m_asset.ip, sVendor.c_str()));
                }
            }
            else
            {
                vendor[m_asset.mac] = it->second;
                m_asset.nmap["vendor"] = vendor;
            }


            auto portList = networkTools.getOpenPorts((char*)m_asset.ip.toStdString().c_str());
            for(auto &port: portList)
            {
                if(m_stop)
                    break;

                pArray.push_back(port);
                jTcp.insert(port, port);
            }

            if(pArray.size() > 0 && jTcp.size() > 0)
            {
                m_asset.nmap["tcp_open"] = pArray;
                m_asset.nmap["tcp"] = jTcp;
                m_asset.nmap["portseen"] = jTcp;
            }

            MqttPublisher::getInstance()->update_asset(m_asset);
        }
    }
}


