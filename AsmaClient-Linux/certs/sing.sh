#!/bin/bash
cd /root/client/certs
osslsigncode sign -pkcs12 "keyStore.p12" -n "AsmaClient" -i "https://www.barikat.com.tr" -t "http://timestamp.comodoca.com/authenticode" -in "/root/client/asmaclient.exe" -out "/root/client/asmaclient-cer.exe"
