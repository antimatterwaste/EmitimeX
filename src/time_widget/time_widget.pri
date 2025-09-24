QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += C++11

HEADERS += \
        $$PWD/time_widget.h
    
SOURCES += \
    $$PWD/time_widget.cpp

INCLUDEPATH += \
    $$PWD/../ \
