QT += core gui serialport charts

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

TARGET = PowerLineChart
TEMPLATE = app

SOURCES += main.cpp \
    mainwindow.cpp \
    serialportmanager.cpp \
    chartwidget.cpp

HEADERS += mainwindow.h \
    serialportmanager.h \
    chartwidget.h

FORMS +=
