QT += core gui widgets
CONFIG += c++17
CONFIG -= app_bundle
CONFIG += sdk_no_version_check

TARGET = PacMan

SOURCES += main.cpp maze.cpp creatures.cpp board.cpp
HEADERS += maze.h creatures.h board.h
