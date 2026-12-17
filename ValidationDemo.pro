QT += widgets
CONFIG += c++17
DEFINES += QT_MESSAGELOGCONTEXT
TARGET = ValidationDemo
SOURCES += main.cpp logger.cpp codevalidator.cpp statistics.cpp mainwindow.cpp
HEADERS += logger.h codevalidator.h statistics.h mainwindow.h
