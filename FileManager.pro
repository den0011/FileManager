QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = FileManager
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

CONFIG += c++11

# Исходные файлы
SOURCES += \
    main.cpp \
    mainwindow.cpp \
    filetreeview.cpp \
    fileutils.cpp \
    fileoperations.cpp \
    operationprogressdialog.cpp \
    filepropertydialog.cpp \
    conflictdialog.cpp

# Заголовочные файлы
HEADERS += \
    mainwindow.h \
    filetreeview.h \
    fileutils.h \
    fileoperations.h \
    operationprogressdialog.h \
    filepropertydialog.h \
    conflictdialog.h

# UI файлы
FORMS += \
    mainwindow.ui

# Настройки компилятора
QMAKE_CXXFLAGS += -Wall

# Иконки и ресурсы
RESOURCES += res.qrc


