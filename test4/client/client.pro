QT += core gui network
greaterThan(QT_MAJOR_VERSION, 5): QT += widgets

TARGET = chatclient
TEMPLATE = app

SOURCES += \
    clientmain.cpp \
    clientwindow.cpp

HEADERS += \
    clientwindow.h

INCLUDEPATH += ../common
