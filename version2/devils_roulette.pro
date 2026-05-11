QT       += core gui widgets multimedia

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

TARGET = devils_roulette
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    game.cpp \
    player.cpp \
    gun.cpp

HEADERS += \
    mainwindow.h \
    game.h \
    player.h \
    gun.h \
    prop.h

RESOURCES += \
    resources.qrc
