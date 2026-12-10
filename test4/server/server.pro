QT += core gui network
greaterThan(QT_MAJOR_VERSION, 5): QT += widgets

TARGET = chatserver
TEMPLATE = app

SOURCES += \
    servermain.cpp \
    chatserver.cpp \
    serverwindow.cpp \
    clientworker.cpp

HEADERS += \
    chatserver.h \
    serverwindow.h \
    clientworker.h

INCLUDEPATH += ../common
