#ifndef CLIENTLOOP_H
#define CLIENTLOOP_H

#include <QObject>
#include "mqttpublisher.h"

inline bool operator==(const asset& lhs, const asset& rhs)
{
    return lhs.adapterId == rhs.adapterId &&
            lhs.adapterMode == rhs.adapterMode &&
            lhs.category == rhs.category &&
            lhs.hostname == rhs.hostname &&
            lhs.ip == rhs.ip &&
            lhs.isClient == rhs.isClient &&
            lhs.mac == rhs.mac &&
            lhs.nmap == rhs.nmap &&
            lhs.os == rhs.os &&
            lhs.softwares == rhs.softwares;
}


class ClientLoop: public QThread
{
    Q_OBJECT
public:
    ClientLoop(QObject* parent, asmaclient &, QString, QString);
    ~ClientLoop();

    void stopLoop();
private:
    NetworkTools networkTools{};
    asmaclient &_client;
    QString _id;
    QString _mode;
    asset m_asset{};
    bool m_stop{false};

protected:
    void run();

};

#endif // CLIENTLOOP_H
