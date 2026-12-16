QT += core gui widgets network
CONFIG += c++14
CONFIG -= app_bundle
TEMPLATE = app
TARGET = m238-drive
SOURCES += drive.cpp
QMAKE_CXXFLAGS += -Wall -Wextra -Werror
