#ifndef ASMACLIENT_H
#define ASMACLIENT_H

#include <QObject>
#include "mqttpublisher.h"
#include "adapter.h"
#include "logger.h"


class AsmaClient : public QObject
{
    Q_OBJECT
public:
    AsmaClient(QObject* parent, QString &_currentPath);
    ~AsmaClient();
     void init();
     void pause();
     void resume();
     void stop();
     void clean();

private:
    bool m_authorized{false};
    MqttPublisher *mqttPublisher{};
    MosqManager *mosqManager{};
    NetworkTools networkTools{};

    asmaclient _client{};
    QString settingsFile{};
    QString currentPath{};

    void loadSettings();
    void saveSettings();

    typedef std::pair<QString, QString> adapterId;
    QList<Adapter*> adapterList{};

    Adapter* getAdapter(QString&);

private slots:
    void receivedMessage(QMQTTMessage);
};

#endif // ASMACLIENT_H
