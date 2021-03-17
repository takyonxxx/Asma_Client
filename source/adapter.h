#ifndef ARPSNIFFER_H
#define ARPSNIFFER_H

#include <QThread>
#include "clientloop.h"
#if (defined (Q_OS_LINUX))
#include "sniffer.h"
#endif


class PythonScript;

class Adapter : public QObject
{
    Q_OBJECT

public:
    Adapter(QObject* parent, QString, QString ,asmaclient&);
    ~Adapter();

    QString getKey() const;
    void stopLoop();
private:
    ClientLoop *clientLoop{};
#if (defined (Q_OS_LINUX))
    Sniffer *sniffer{};
#endif
    QThread *threadPcap{};
    asmaclient &_client;

    QString m_id{};
    QString m_mode{};

protected:
    void run();
};

#endif // ARPSNIFFER_H
