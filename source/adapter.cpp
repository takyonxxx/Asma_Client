#include "adapter.h"

Adapter::Adapter(QObject *parent, QString id, QString mode, asmaclient &client)
    : QObject(parent),  _client(client), m_id(id), m_mode(mode)
{        
    qRegisterMetaType<asset>("asset");

    if(m_mode == "client")
    {
        clientLoop = new ClientLoop(this, _client, m_id, m_mode);
        clientLoop->start();
    }

#if (defined (Q_OS_LINUX))
    else if(m_mode == "Layer-2")
    {
        sniffer = new Sniffer(this, _client, m_id, m_mode);
        sniffer->start();
    }
#endif
}

Adapter::~Adapter()
{

#if (defined (Q_OS_LINUX))
    if (sniffer)
    {
        sniffer->stopLoop();
        sniffer->quit(); //Tell the thread to abort
        sniffer->wait(500); //We have to wait again here!
    }
#endif

    if (clientLoop)
    {
        clientLoop->stopLoop();
        clientLoop->quit(); //Tell the thread to abort
        clientLoop->wait(500); //We have to wait again here!
    }
}

void Adapter::stopLoop()
{

#if (defined (Q_OS_LINUX))
    if (sniffer)
    {
        sniffer->stopLoop();
        sniffer->quit(); //Tell the thread to abort
        sniffer->wait(500); //We have to wait again here!
    }
#endif

    if (clientLoop)
    {
        clientLoop->stopLoop();
        clientLoop->quit(); //Tell the thread to abort
        clientLoop->wait(500); //We have to wait again here!
    }
}

QString Adapter::getKey() const
{
    return m_id;
}
