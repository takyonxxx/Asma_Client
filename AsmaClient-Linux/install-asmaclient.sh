#!/bin/bash
#Author:Mehmet OCAL 2020
#Env
SRV=/etc/systemd/system/asmaclient.service
PTH=/etc/asmaclient
APP=asmaclient_unix
CNF=/etc/asmaclient/sensor.ini
GPG=$PWD/.redhat/RPM-GPG-KEY-EPEL-7
REP=$PWD/.redhat/epel.repo
#
usage="
$(basename "$0") [-h --help] [-i] [-oi] [-oc] [-un]
-i  Kaynak Kod Derle ve AsmaClient Unix Kur.
-oi Sadece AsmaClient Unix Kur. NOT:AsmaClient Unix Uygulamasinin Olmasi Gerekir.
-oc Sadece Kaynak Kod Derle.
-un AsmaClient Unix Kaldir.
-h, --help  Yardim.
"
#
install () {
#Install Path Control
if [ ! -d $PTH ]; then sudo mkdir $PTH; fi
#Install
if [ ! -e $SRV ]; then
sudo cp -f $PWD/$APP $PTH/$APP
sudo cp -r $PWD/certs $PTH/certs
sudo chmod a+x $PTH/$APP
sudo bash -c "cat > $CNF" << AOF
[General]
caFilePath=/etc/asmaclient/certs/ca/ca.crt
clientCrtFilePath=/etc/asmaclient/certs/client/client.crt
clientKeyFilePath=/etc/asmaclient/certs/client/client.key
debug=false
loopperiod=60
mqhost=$IP
mqhostport=1883
uid=client_service
AOF
#sudo sed -i "s/broker/\$IP/g"  $CNF
#AsmaClient.Service
sudo bash -c "cat > $SRV" << EOF
[Unit]
Description=Asset Manager Linux Client Service
After=network.target
Wants=network.target

[Service]
User=root
Restart=on-failure
RestartSec=10s
WorkingDirectory=/etc/asmaclient
ExecStart=/bin/bash -c "/etc/asmaclient/asmaclient_unix -e"

[Install]
WantedBy=multi-user.target
EOF
#
sudo systemctl enable asmaclient.service
sudo systemctl start asmaclient.service
sudo systemctl status asmaclient.service
echo  AsmaClient Servis Kurulumu Tamamlandi.
exit 0
else 
echo /etc/systemd/system/asmaclient.service bulunmaktadir.
exit 0
fi
}

address () {
while true;
do
clear
echo -n "Asma Manager IP Adresini Giriniz : " && read IP
if [[ $IP =~ ^[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}$ ]]; then
echo "Girilen IP Adresi : $IP"
install
else
echo -e "\e[31m######## \IP adresi hatali,tekrar giriniz. ##########\e[0m"
fi
done
}

source () {
if [ -d $PWD/source ]; then rm -rf $PWD/source; fi
if [[ ! -s "/etc/centos-release" && ! -s "/etc/redhat-release" ]]; 
then
ubuntu
compile
else
centos
compile
fi
address
}

hello () {
clear
echo -e "\n"
echo -e "\t***************************************************"
echo -e "\t**********   AsmaClient Install Script   **********"
echo -e "\t********************* for *************************"
echo -e "\t****** Debian & Ubuntu & Centos & RedHat **********"
echo -e "\t***************************************************"
echo -e "\n"
read -n 1 -s -r -p "Kaynak Kod Derleme islemine baslamak icin herhangi bir tusa basiniz."
echo -e "\n"
source
}

onlysource () {
clear
echo -e "\n"
echo -e "\t***************************************************"
echo -e "\t**********   AsmaClient Compile Script   **********"
echo -e "\t********************* for *************************"
echo -e "\t****** Debian & Ubuntu & Centos & RedHat **********"
echo -e "\t***************************************************"
echo -e "\n"
sleep 3
echo -e "\n"
if [ -d $PWD/source ]; then rm -rf $PWD/source; fi
if [[ ! -s "/etc/centos-release" && ! -s "/etc/redhat-release" ]];
then
ubuntu
onlycompile
else
centos
onlycompile
fi
}

controlapp () {
if [ -e $PWD/$APP ]; then
address
else
echo -e "\e[31m########$PWD dizinde $APP bulunmamaktadir ##########\e[0m"
echo -e "\e[31m########Kaynak Kodu Derleyiniz ./install-asmaclient.sh -oc ##########\e[0m"
fi
}

uninstall () {
clear
echo -e "\e[31m########***********************************************##########\e[0m"
echo -n "AsmaClient Unix Servis Sistemden Kaldirilacaktir.Emin misin? ( e / * ):" && read TX
echo -e "\e[31m########***********************************************##########\e[0m"
if [ -z $TX ]; then uninstall
elif [ $TX = e ]; then
echo -e "\n"
read -n 1 -s -r -p "AsmaClient Unix Servis Sistemden Kaldirma Onayi Verildi.Devam Etmek Icin Herhangi Bir Tusa Basiniz."
pass
else
echo -e "\e[31m######## AsmaClient Unix Servis Kadirma Islemi Iptal Edildi ##########\e[0m"
fi
}

pass () {
PAS=AdminClient
for i in {3..0}; 
do 
echo -e "\n"
echo -e "\e[31m########***********************************************##########\e[0m"
echo -n "AsmaClient Unix Servisi Sistemden Kaldirmak Icin Uninstall Parolasini Giriniz:" && read PAX
echo -e "\n\e[31m########***********************************************##########\e[0m"
if [[ ! -z $PAX && $PAX = $PAS ]]; then
if [ -s "/etc/systemd/system/asmaclient.service" ]; 
then
sudo systemctl stop asmaclient.service
sudo systemctl disable asmaclient.service
sudo rm -f /etc/systemd/system/asmaclient.service
echo -e "\nSERVICE DELETE OK"
fi
if [ -d "/etc/asmaclient" ]; then sudo rm -rf /etc/asmaclient && echo -e "\nASMACLIENT DELETE OK"; fi
if [[ ! -s "/etc/centos-release" &&  -s "/etc/redhat-release" &&  -s "/etc/pki/rpm-gpg/RPM-GPG-KEY-EPEL-7" ]]; then sudo rm -f /etc/pki/rpm-gpg/RPM-GPG-KEY-EPEL-7 && echo -e "\nKEY DELETE OK" ; fi
if [[ ! -s "/etc/centos-release" &&  -s "/etc/redhat-release" &&  -s "/etc/yum.repos.d/epel.repo" ]]; then sudo rm -f /etc/yum.repos.d/epel.repo && echo -e "\nEPEL-REPO DELETE OK"; fi
echo -e "\e[31m########***********************************************##########\e[0m"
echo -e "AsmaClient Unix Servisi Sistemden Kaldirildi."
echo -e "\e[31m########***********************************************##########\e[0m"
exit 0
else
echo -e "\e[31m########***********************************************##########\e[0m"
clear
echo -en "\nParola Eksik, Bos yada Hatali Girildi, \e[31m$i\e[0m Hakkiniz Bulunmaktadir."
fi
done
clear
echo -e "\n\e[31mParola 3 Defa Eksik Yada Hatali Girildigi Icin Cikis Yapilmistir.\e[0m"
}

centos () {
if [ -s "/etc/centos-release" ]; 
then 
sudo yum -y install epel-release 
else
sudo cp $GPG /etc/pki/rpm-gpg/.
sudo cp $REP /etc/yum.repos.d/.
fi
#CentOS Linux release 7.7.1908 (Core)=< 
if [ ! -s "/etc/yum.repos.d/epel.repo" ]; 
then
sudo cp $GPG /etc/pki/rpm-gpg/. && echo -e "\nKEY OK"
sudo cp $REP /etc/yum.repos.d/. && echo -e "\nEPEL OK"
fi
sudo yum install gcc gcc-c++ kernel-devel make openssl-devel qt5-qtbase qt5-qtbase-devel mosquitto mosquitto-devel -y
OM=qmake-qt5
}

ubuntu () {
sudo apt-get update
sudo apt-get install build-essential libssl-dev qt5-default mosquitto-clients libmosquitto-dev -y
OM=qmake
}

compile () {
sudo tar -zxvf $PWD/source.tar.gz -C $PWD/.
cd $PWD/source
sudo rm -f Makefile
echo -e "\e[31m########***********************************************##########\e[0m"
read -n 1 -s -r -p "$APP derleme islemine devam etmek icin herhangi bir tusa basiniz"
echo -e "\e[31m########***********************************************##########\e[0m"
sudo $OM asmaclient.pro
sudo make clean
echo -e "\n"
read -n 1 -s -r -p "$APP derleme islemine devam etmek icin herhangi bir tusa basiniz"
sudo make
sudo cp asmaclient $APP
sudo cp asmaclient_unix ../.
sudo chown $USER\. ../$APP
}

onlycompile () {
compile
echo -e "\nKaynak Kod Derleme Islemi Tamamlanmistir.\nDerlenmis icerige, $PWD/$APP Dizininden ulasilabilir."
}

for arg in "$@"; do
    case "$arg" in

	-h|--help)
	echo "$usage"
	exit
	;;

	-i)
	 hello
	 exit 0
        ;;

        -oi)
         controlapp
         exit 0
        ;;

        -oc)
         onlysource
         exit 0
        ;;

        -un)
         uninstall
         exit 0
        ;;

        *)
        echo "$usage"
        exit 0
        ;;
     esac
done
