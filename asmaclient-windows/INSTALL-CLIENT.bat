@ECHO OFF
TITLE Asma Client Windows Service Installer
rem :: Author:Mehmet OCAL 2020 
@ECHO OFF
CLS
set batdir=%~dp0
ECHO Microsoft Visual C++ 2019 X86 Additional Runtime 
ECHO Paketi AsmaClient icin gereklidir.
ECHO Eger "Microsoft Visual C++ 2019 X86 Additional Runtime" 
ECHO Paketi kurulu ise, CLOSE ile cikiniz.
pause
ECHO Microsoft Visual C++ 2019 X86 Additional Runtime Paketini 
ECHO Kurmak icin " 1 " 
ECHO Kurulum Yapmadan Devam Etmek icin " 2 " tusuna basiniz.
set /P MC=
IF %MC% == 1 (
start %batdir%VC_redist.x86.exe
CLS
ECHO Sistemi Yeninden Baslatmaniz Istenirse, CTRL+C ile cikis yapiniz.
ECHO Sonrasinda Tekrar "%batdir%INSTALL-CLIENT.bat"i Yonetici Olarak Calistiriniz.    
pause
call:main
) ELSE (
pause
call:main
)
:main
set batdir=%~dp0
IF EXIST %batdir%sensor.ini (
del %batdir%sensor.ini )
IF EXIST %batdir%client_log.txt (
del %batdir%client_log.txt )
ECHO Kurulum Yapilan Dizin^: %batdir%
start "" %batdir%asmaclient.exe -e
start "" %batdir%asmaclient.exe -t
start "" taskkill /IM "asmaclient.exe" /F
start "" %batdir%asmaclient.exe -u
timeout /t 2
IF EXIST %batdir%sensor.ini (
ECHO sensor.ini "broker" OK. ^ 
)
pause
goto :asma
:asma
ECHO Asma Client Setup
set batdir=%~dp0
rem ::
IF EXIST %batdir%sensor.ini GOTO :final
timeout /t 1
ECHO sensor.ini "broker" Bulunamadi. Olusturma Adimina Donuluyor.
GOTO :main
rem ::call:final
:final
set batdir=%~dp0
ECHO Lutfen Asma Manager Ip Adresini giriniz:
set /p IP=

set "hostpath=%~dp0"
set "hostfile=sensor.ini"

REM Make the hosts file writable
rem :: attrib -r -s -h "%hostpath%\%hostfile%"

REM set the string you wish to find
set find=broker
REM set the string you wish to replace with
set replace=%IP%

setlocal enabledelayedexpansion
for /f "delims=" %%a in ('type "%hostpath%%hostfile%"') do (
set "string=%%a"
set "string=!string:%find%=%replace%!"
>> "newfile.txt" echo !string!
)

move /y "newfile.txt" "%hostpath%%hostfile%"

REM Make the hosts file un-writable - not necessary.
rem attrib +r "%hostpath%\%hostfile%"

ECHO sensor.ini "%IP%" OK.

start "" %batdir%asmaclient.exe
timeout /t 3
rem :: Service failure restart 
SC failure AsmaClient actions= restart/60000ms/restart/60000ms/restart/60000ms reset= 5
ECHO %batdir%asmaclient.exe kurulumu tamamlanmistir. 
ECHO Cikis icin herhangi bir tusa basiniz.
pause
exit 0
