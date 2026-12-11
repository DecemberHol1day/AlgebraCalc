#include <QApplication>
#include "mainwindow.h"

/*
 * Точка входа.
 * Создаём QApplication (цикл событий Qt), показываем MainWindow.
 */
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    MainWindow w;
    w.show();
    return app.exec();
}