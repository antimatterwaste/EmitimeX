QT += core gui widgets opengl

CONFIG += c++11

SOURCES += \
    $$PWD/galaxywidget.cpp \
    $$PWD/shaderprogram.cpp

HEADERS += \
    $$PWD/galaxywidget.h \
    $$PWD/shaderprogram.h

RESOURCES += \
    $$PWD/shaders.qrc

# OpenGL库
LIBS += -lopengl32

# 编译器特定设置
win32-msvc*: {
    QMAKE_CXXFLAGS += /W3
} else:win32-g++*: {
    QMAKE_CXXFLAGS += -Wall -Wextra
} else:unix {
    QMAKE_CXXFLAGS += -Wall -Wextra
}
