QT       += core gui
QT += core gui network
QT += core
QT       += sql
QT += widgets network
QT += core gui widgets network sql
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    apimanager.cpp \
    dictionary.cpp \
    idatabase.cpp \
    main.cpp \
    mainwindow.cpp \
    translator.cpp

HEADERS += \
    apimanager.h \
    dictionary.h \
    idatabase.h \
    mainwindow.h \
    translator.h \
    uihelper.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
