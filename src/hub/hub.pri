QT += core

CONFIG += C++11

HEADERS += \
    $$PWD/hub.h \
    $$PWD/hotkey_manager.h \

SOURCES += \
    $$PWD/main.cpp \
    $$PWD/hub.cpp \
    $$PWD/hotkey_manager.cpp \

INCLUDEPATH += \
    $$PWD/../ \

#include($$PWD/../qhotkey/qhotkey.pri)
