# Модуль widgets нужен для QMainWindow, QTableWidget, QDockWidget и т.д.
QT += widgets

# C++17 — нужен для лямбд в connect с захватом и удобного синтаксиса
CONFIG += c++17

# main.cpp и mainwindow.cpp — интерфейс (Qt/C++)
# formulas.c — «чистая» математика (без Qt)
# solution.c — обёртки формул + логирование шагов
SOURCES += \
    main.cpp \
    mainwindow.cpp \
    formulas.c \
    solution.c

HEADERS += \
    mainwindow.h \
    formulas.h \
    solution.h