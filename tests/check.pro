QT += widgets testlib
CONFIG += c++17 testcase
DEFINES += QT_MESSAGELOGCONTEXT
TARGET = ValidationDemoCheck
SOURCES += check.cpp ../logger.cpp ../statistics.cpp ../codevalidator.cpp ../mainwindow.cpp
HEADERS += ../mainwindow.h
INCLUDEPATH += ..
