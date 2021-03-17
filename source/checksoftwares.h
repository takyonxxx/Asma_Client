#ifndef INSTALLED_PROGRAMS
#define INSTALLED_PROGRAMS
#include <Windows.h>
#include <string>
#include <vector>
#include <QString>
#include <QJsonArray>

using namespace std;

enum Arch
{
    UnKnown = 0,
    X86 = 1,
    X64 = 2
};

class RegistryKey
{
public:
    ~RegistryKey(void);
    RegistryKey* OpenSubKey64(wstring subkey);
    RegistryKey* OpenSubKey32(wstring subkey);
    RegistryKey* OpenSubKey(wstring subkey);
    RegistryKey* OpenSubKey(wstring subkey, Arch a);

    vector<wstring> GetSubKeyNames();
    wstring GetValue(wstring query);

    static RegistryKey& HKLM();
    static RegistryKey& HKU();

    Arch KeyArch; // Indicate whether the Key is a 64 bit or 32 bit Key.
private:
    HKEY hkey;
    RegistryKey(HKEY, Arch); // The constructor is private, not explicit initilization is available.
};

class Software
{
public:
	wstring DisplayName;
	wstring InstallLocation;
	wstring Version;
	Arch Architecture; // 32 or 64
	wstring Icon;
	Software(wstring, wstring, wstring, wstring, Arch);
};


class CheckSoftwares
{
public:
    CheckSoftwares(void);
    ~CheckSoftwares(void);
	static vector<Software>* GetInstalledPrograms(bool IncludeUpdates);
    static QJsonArray GetSoftwares();
private:
	static vector<Software>* GetInstalledProgramsImp(bool IncludeUpdates);
	static vector<Software>* GetUninstallKeyPrograms(RegistryKey* UninstallKey, RegistryKey* ClassesKey, vector<Software>*, bool IncludeUpdates);
	static vector<Software>* GetUserInstallerKeyPrograms(RegistryKey* uInstallerKey, vector<Software>* ExistingProgramList);
};

#endif
