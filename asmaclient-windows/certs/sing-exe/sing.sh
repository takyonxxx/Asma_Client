#!/bin/bash
osslsigncode sign -pkcs12 "keyStore.p12" -n "AsmaClient" -i "https://www.barikat.com.tr" -t "http://timestamp.comodoca.com/authenticode" -in "/home/argedev/Desktop/AsmaClient/Windows-Client/asmaclient-windows/asmaclient.exe" -out "/home/argedev/Desktop/AsmaClient/Windows-Client/asmaclient-windows/asmaclient-cer.exe"
