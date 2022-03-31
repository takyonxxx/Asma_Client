#ifndef CLIENT_H
#define CLIENT_H

#include "mosqmanager.h"
#define LastSeenTime 5.0

class Adapter;
using namespace std;
typedef std::map<string, string> settings_t;

class Client : public QObject
{
    Q_OBJECT

public:
    Client(QObject* parent = nullptr);
    ~Client(){};

private:
    QMutex *mutex{};
    Logger *logger{};
    QString ifaceIp{};
    QString netSegment{};
    QString settingsFile{};
    QString host{};
    QString uid{};
    bool m_authorized;

    typedef std::pair<double, double> assetTimes;
    std::map<QString, assetTimes> asset_sources{};

    typedef std::pair<QString, QString> adapterId;
    std::map<adapterId, QJsonObject> adapters{};
    QList<Adapter*> adapterList{};
    QStringList ipList{};

    Adapter *adapter{};
    MosqManager *mosqManager{};    

    void sendMessage(QString ,QString);
    void loadSettings();
    void saveSettings();
    void publish_asset_source(QString&, QString&, QString&, QJsonObject&, QString&, QString&);
    void update_asset_source(QString, QString, QString, QJsonObject, QString, QString, double, bool);

    double getCreatedTime(QString&);
    double getUpdateTime(QString&);
    void setCreateTime(QString, double);
    void setUpdateTime(QString, double);
    bool isInAdapters(QString&);
    Adapter* getAdapter(QString&);
    QJsonObject getAdapterSettings(QString&);

private slots:
    void mosqStarted();
    void receivedMessage(QString, QString);

};

#endif // CLIENT_H
