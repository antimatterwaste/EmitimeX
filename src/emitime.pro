QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

include($$PWD/hub/hub.pri)
include($$PWD/utils/utils.pri)
include($$PWD/widgets/widgets.pri)
include($$PWD/glwidgets/glwidgets.pri)

RC_ICONS += \
        $$PWD/../resources/icons/app_icon_dark.ico

