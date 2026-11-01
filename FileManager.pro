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
    filepanel.cpp \
    filesortproxymodel.cpp \
    fileutils.cpp \
    fileoperations.cpp \
    operationprogressdialog.cpp \
    filepropertydialog.cpp \
    conflictdialog.cpp \
    searchdialog.cpp \
    fileviewer.cpp

# Заголовочные файлы
HEADERS += \
    mainwindow.h \
    filetreeview.h \
    filepanel.h \
    filesortproxymodel.h \
    fileutils.h \
    fileoperations.h \
    operationprogressdialog.h \
    filepropertydialog.h \
    conflictdialog.h \
    searchdialog.h \
    fileviewer.h

# UI файлы
FORMS += \
    mainwindow.ui

# Настройки компилятора
QMAKE_CXXFLAGS += -Wall

# Иконки и ресурсы
RESOURCES += res.qrc


