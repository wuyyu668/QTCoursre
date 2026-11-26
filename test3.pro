QT += core gui widgets sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

TARGET = test3
TEMPLATE = app

# 数据库文件随工程一起放着，构建后不复制到 build 目录，程序按候选路径查找

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    dbhelper.cpp \
    loginpage.cpp \
    welcomepage.cpp \
    patientpage.cpp \
    patienteditdialog.cpp \
    doctorpage.cpp \
    doctoreditdialog.cpp \
    departmentpage.cpp \
    historypage.cpp \
    sexdelegate.cpp

HEADERS += \
    mainwindow.h \
    dbhelper.h \
    loginpage.h \
    welcomepage.h \
    patientpage.h \
    patienteditdialog.h \
    doctorpage.h \
    doctoreditdialog.h \
    departmentpage.h \
    historypage.h \
    sexdelegate.h

FORMS += \
    loginpage.ui \
    patientpage.ui \
    patienteditdialog.ui

RESOURCES += \
    resources.qrc

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
