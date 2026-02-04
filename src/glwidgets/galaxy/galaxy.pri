QT += core gui widgets opengl

CONFIG += c++11

SOURCES += \
    galaxywidget.cpp \
    shaderprogram.cpp

HEADERS += \
    galaxywidget.h \
    shaderprogram.h

RESOURCES += \
    shaders.qrc

# OpenGL库
LIBS += -lopengl32

# 包含路径
INCLUDEPATH += .

# 编译器特定设置
win32-msvc*: {
    QMAKE_CXXFLAGS += /W3
} else:win32-g++*: {
    QMAKE_CXXFLAGS += -Wall -Wextra
} else:unix {
    QMAKE_CXXFLAGS += -Wall -Wextra
}