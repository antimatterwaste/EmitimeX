QT += core

CONFIG += C++11

HEADERS += \
    $$PWD/hub.h \

SOURCES += \
    $$PWD/hub.cpp \

INCLUDEPATH += \
    $$PWD/../ \

#include($$PWD/../qhotkey/qhotkey.pri)
