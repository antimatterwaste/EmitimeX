QT += core

CONFIG += C++11

HEADERS += \  \
    $$PWD/hook.h \
    $$PWD/tools.h \
    $$PWD/system_usage.h \
    $$PWD/drag_move.h \
	$$PWD/window_blur_defins.h \

SOURCES += \
    $$PWD/tools.cpp \
    $$PWD/system_usage.cpp \
    $$PWD/drag_move.cpp\
    $$PWD/hook.cpp \

LIBS += \
    -L C:/Boost/lib/ \
    -luser32 \
    -lpdh \
    -lwsock32 \
    -lws2_32 \
	
include($$PWD/qhotkey/qhotkey.pri)
