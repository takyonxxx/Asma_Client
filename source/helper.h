#ifndef HELPER_H
#define HELPER_H
#include "networktools.h"

#define LastSeenTime 5.0
#define ARP_REQUEST 1    // Taken from <linux/if_arp.h>
#define ARP_REPLY 2

template <typename T>
bool Contains( std::list<T>& List, const T& Element )
{
    auto it = std::find(List.begin(), List.end(), Element);
    return it != List.end();
}

typedef struct _client asmaclient;
struct _client {
    QString uID{};
    QString iface{};
    QString ifaceIp{};
    QString ifaceMac{};
    QString netSegment{};
    QString hostName{};
    QString loginName{};
    QJsonObject vendor{};
    QString osInfo{};
    QString type{};
    QString hostMqtt{};
    QString hostMqttPort{};
    QString loopPeriod{};
    QJsonArray softwares{};
    QString caFilePath{};
    QString clientCrtFilePath{};
    QString clientKeyFilePath{};
    bool authorized{false};
    bool debug{false};
};

typedef struct _asset asset;
struct _asset {
    QString ip{};
    QString mac{};
    QString hostname{};
    QString os{};
    QString category{};
    QJsonArray softwares{};
    QString adapterId{};
    QString adapterMode{};
    QJsonObject nmap{};
    bool isClient{false};
};

Q_DECLARE_METATYPE(asset)

/*21: ftp
22: ssh
23: telnet
25: smtp
53: domain name system
80: http
110: pop3
111: rpcbind
135: msrpc
139: netbios-ssn
143: imap
443: https
445: microsoft-ds
902: iss-realsecure
993: imaps
995: pop3s
1723: pptp
3306: mysql
3389: ms-wbt-server
5900: vnc
8080: http-proxy*/

static std::initializer_list<unsigned short> scanPorts = {20,21,22,23,25,53,80,110,111,135,139,143,443,445,623,902,993,995,1723,3306,3389,5040,5700,5900,7680,8080,9000,9001,16992,49664};

static std::string intToHexString(int intValue)
{
    std::string hexStr;
    /// integer value to hex-string
    std::stringstream sstream;
    sstream << std::setfill ('0') << std::setw(2) << std::hex << static_cast<int>(intValue);

    hexStr= sstream.str();
    sstream.clear();    //clears out the stream-string
    return hexStr;
}

// Function to split string str using given delimiter
static std::vector<std::string> split(const std::string& str, char delim)
{
    auto i = 0;
    std::vector<std::string> list;

    auto pos = str.find(delim);

    while (pos != std::string::npos)
    {
        list.push_back(str.substr(i, pos - i));
        i = ++pos;
        pos = str.find(delim, pos);
    }

    list.push_back(str.substr(i, str.length()));

    return list;
}

// check if given string is a numeric string or not
static bool isNumber(const std::string& str)
{
    // std::find_first_not_of searches the string for the first character
    // that does not match any of the characters specified in its arguments
    return !str.empty() &&
            (str.find_first_not_of("[0123456789]") == std::string::npos);
}


// Function to validate an IP address
static bool validateIP(std::string ip)
{
    // split the string into tokens
    std::vector<std::string> list = split(ip, '.');

    // if token size is not equal to four
    if (list.size() != 4)
        return false;

    // validate each token
    for (std::string str : list)
    {
        // verify that string is number or not and the numbers
        // are in the valid range
        if (!isNumber(str) || stoi(str) > 255 || stoi(str) < 0)
            return false;
    }

    if(ip == std::string("0.0.0.0"))
        return false;

    return true;
}

static inline QString BoolToString(bool b)
{
    return b ? "true" : "false";
}

static inline bool StringToBool(QString b)
{
    if(b.contains("true"))
        return true;
    else if(b.contains("false"))
        return false;
}

#endif // HELPER_H
