QT       += core gui opengl

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += C++11

# Additional configurations for Windows
win32 {
    # Using ANGLE for OpenGL ES support
    QT += gui-private
    DEFINES += QT_OPENGL_ES_2_ANGLE_SUPPORTED
}

# Enable OpenGL on Windows
win32-g++ {
    # 首先尝试使用系统GLEW库，如果不可用则注释掉这一行
    # 如果你需要使用GLEW，请先安装它并添加相应的路径
    # LIBS += -lglew32
    
    # 只保留基本的OpenGL库
    LIBS += -lopengl32
}

HEADERS += \
    $$PWD/prismaticburstwidget.h \
    
SOURCES += \
	$$PWD/prismaticburstwidget.cpp \
	
include($$PWD/galaxy/galaxy.pri)




