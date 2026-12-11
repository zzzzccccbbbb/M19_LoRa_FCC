QT += widgets serialport
CONFIG += c++11 release
TARGET = M19-LoRaFcc
DESTDIR = $$PWD/Bin

SOURCES += src/main.cpp src/loraform.cpp
HEADERS += src/loraform.h src/appdata.h
