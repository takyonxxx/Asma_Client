#ifndef SNIFFER_H
#define SNIFFER_H

#include <QObject>
#include <QThread>
#include "mqttpublisher.h"
#include "arp.h"

class Sniffer: public QThread
{
public:
    Sniffer(QObject* parent, asmaclient&, QString&, QString&);
    ~Sniffer();

    void stopLoop();

private:
    void ProcessPacket(char*, int);
    void StartSniffing(unsigned int);
    void processArpPacket(char* buffer, int size);
    NetworkTools networkTools;
    std::map<QString, QString> asset_vendors{};
    std::map<QString, QString> asset_hostnames{};
    bool m_stop{false};
    Arp arp_manager{};
    asmaclient &_client;
    QString m_id{};
    QString m_mode{};
    QStringList segmentIpList{};

protected:
    void run();
};

#endif // SNIFFER_H
