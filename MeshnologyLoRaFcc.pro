QT += widgets serialport

CONFIG += release

# Qt 6 requires C++17; the project still builds on Qt 5.x with C++11.
greaterThan(QT_MAJOR_VERSION, 5) {
    CONFIG += c++17
} else {
    CONFIG += c++11
}

TARGET = Meshnology-LoRaFcc
DESTDIR = $$PWD/Bin

SOURCES += src/main.cpp src/loraform.cpp
HEADERS += src/loraform.h src/appdata.h
