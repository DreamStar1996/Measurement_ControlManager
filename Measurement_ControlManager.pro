QT       += core gui sql network charts widgets printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
greaterThan(QT_MAJOR_VERSION, 5): QT += core5compat

CONFIG += c++11 warning_off

RC_ICONS += Src/image/AVIC.ico

TARGET      = Measurement_ControlManager
TEMPLATE    = app

#指定编译产生的文件分门别类放到对应目录
MOC_DIR     = temp/moc
RCC_DIR     = temp/rcc
UI_DIR      = temp/ui
OBJECTS_DIR = temp/obj

#指定编译生成的可执行文件放到源码上一级目录下的bin目录
!android {
!wasm {
DESTDIR = $$PWD/bin
}}

#把所有警告都关掉眼不见为净
CONFIG += warn_off
#开启大资源支持
CONFIG += resources_big
#开启后会将打印信息用控制台输出
#CONFIG += console

INCLUDEPATH += $$PWD
RESOURCES   += Src/main.qrc

INCLUDEPATH += $$PWD/QXlsx
include ($$PWD/QXlsx/QXlsx.pri)

INCLUDEPATH += $$PWD/Frm_CoreQui
include ($$PWD/Frm_CoreQui/Frm_CoreQui.pri)

INCLUDEPATH += $$PWD/Frm_DataBase
include ($$PWD/Frm_DataBase/Frm_DataBase.pri)

INCLUDEPATH += $$PWD/Frm_Index
include ($$PWD/Frm_Index/Frm_Index.pri)

INCLUDEPATH += $$PWD/Frm_MenuList
include ($$PWD/Frm_MenuList/Frm_MenuList.pri)

INCLUDEPATH += $$PWD/Frm_DBData
include($$PWD/Frm_DBData/Frm_DBData.pri)

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    main.cpp

HEADERS += \
    head.h

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
