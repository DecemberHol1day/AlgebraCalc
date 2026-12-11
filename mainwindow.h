#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "formulas.h"
#include <QPointer>   // для QPointer<QWidget> lastInput

/* Предварительные объявления — ускоряют сборку и уменьшают зависимости.
 * Полные определения подключаются в mainwindow.cpp через <QtWidgets>. */
class QSpinBox;
class QTableWidget;
class QTextEdit;
class QLineEdit;
class QComboBox;
class QPushButton;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget* parent = nullptr);

private slots:
    /* Слоты — обработчики нажатий кнопок и изменения спинбоксов. */
    void onResizeMatrices();   // «Применить размеры» на вкладке «Матрицы»
    void onExecuteMatrixOp();  // «ВЫЧИСЛИТЬ» на «Матрицах»

    void onResizeSLE();        // смена n на «СЛАУ»
    void onExecuteSLE();       // «РЕШИТЬ» на «СЛАУ»

    void onExecuteVectorOp();  // «ВЫЧИСЛИТЬ» на «Векторах»

    void onNumpadKey(const QString& key);              // клик по кнопке numpad
    void onFocusChanged(QWidget* old, QWidget* now);   // запоминаем последнее поле/таблицу

private:
    /* Создание вкладок и numpad */
    QWidget* createMatrixTab();
    QWidget* createSLETab();
    QWidget* createVectorTab();
    QWidget* createNumpad();

    /* Чтение данных из UI в массивы.
     * Возвращают false, если введено нечисловое значение. */
    bool    readMatrixFrom(QTableWidget* t, int rows, int cols, double M[MAX_N][MAX_N]);
    bool    readVectorFrom(QLineEdit* e, int n, double v[]);

    /* Красивый вывод матрицы и вектора в QTextEdit */
    QString matrixToString(int rows, int cols, double M[MAX_N][MAX_N]);
    QString vectorToString(int n, double v[]);

    /* --- Вкладка «Матрицы» --- */
    QSpinBox     *matRowsA, *matColsA;   // размер A
    QSpinBox     *matRowsB, *matColsB;   // размер B
    QTableWidget *tableA, *tableB;       // сами матрицы
    QLineEdit    *matScalar;             // k для A·k
    QComboBox    *matOpCombo;            // выбор операции
    QTextEdit    *matAnswer;             // поле «Ответ»
    QTextEdit    *matSolution;           // поле «Пошаговое решение»

    /* --- Вкладка «СЛАУ» --- */
    QSpinBox     *sleN;                  // n — размер системы
    QTableWidget *sleA;                  // матрица A (n×n)
    QLineEdit    *sleB;                  // вектор b (числа через пробел)
    QComboBox    *sleOpCombo;            // Гаусс / Крамер / матричный
    QTextEdit    *sleAnswer;
    QTextEdit    *sleSolution;

    /* --- Вкладка «Векторы» --- */
    QLineEdit    *vecA, *vecB, *vecC;    // три вектора через пробел
    QLineEdit    *vecK;                  // k для a·k
    QComboBox    *vecOpCombo;
    QTextEdit    *vecAnswer;
    QTextEdit    *vecSolution;

    /* Экранная цифровая панель */
    QPointer<QWidget> lastInput;   // последнее поле QLineEdit или QTableWidget
};

#endif