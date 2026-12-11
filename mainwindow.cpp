/*
 * ============================================================
 *  mainwindow.cpp — весь интерфейс.
 *  Идея: главное окно = QTabWidget с тремя вкладками.
 *  Справа — QDockWidget с цифровой панелью (numpad).
 *  Вся математика — в formulas.c/solution.c, здесь только UI и вызовы.
 * ============================================================
 */
#include "mainwindow.h"
#include <QtWidgets>            // всё сразу: QLabel, QTableWidget, QTextEdit и т.д.
#include <QRegularExpression>   // для split("\\s+") при вводе векторов
#include "solution.h"           // solveXxx и gLog

/* Стиль цветных рамок для QGroupBox. Вынесено, чтобы не дублировать 6 раз. */
static QString groupStyle(const QString& color, const QString& bg) {
    return QString::fromLatin1(
               "QGroupBox { border: 2px solid %1; border-radius: 8px; margin-top: 14px; padding-top: 12px; background-color: %2; font-weight: bold; }"
               "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 3px 10px; background-color: %1; color: white; border-radius: 4px; }"
               ).arg(color, bg);
}

/* ============================================================
 *   УТИЛИТЫ ЧТЕНИЯ/ВЫВОДА
 * ============================================================ */

/* Чтение матрицы из QTableWidget.
 * Пустая ячейка = 0.0. Нечисловое значение → false (UI покажет ошибку). */
bool MainWindow::readMatrixFrom(QTableWidget* t, int rows, int cols, double M[MAX_N][MAX_N]) {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            QTableWidgetItem* item = t->item(i, j);
            QString s = item ? item->text().trimmed() : QString();
            if (s.isEmpty()) {
                M[i][j] = 0.0;
                continue;
            }
            bool ok = false;
            double v = s.toDouble(&ok);
            if (!ok) return false;   // нечисловое значение → сообщаем ошибку
            M[i][j] = v;
        }
    }
    return true;
}

/* Чтение вектора из QLineEdit. Числа разделены пробелами.
 * Не хватает чисел — оставшиеся = 0. Нечисловое → false. */
bool MainWindow::readVectorFrom(QLineEdit* e, int n, double v[]) {
    QStringList parts = e->text().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    for (int i = 0; i < n; i++) {
        if (i >= parts.size()) { v[i] = 0.0; continue; }
        bool ok = false;
        double d = parts[i].toDouble(&ok);
        if (!ok) return false;       // нечисловое значение → сообщаем ошибку
        v[i] = d;
    }
    return true;
}

/* Сколько чисел введено в QLineEdit. Используется для проверки длины вектора. */
static int vecCount(QLineEdit* e) {
    return e->text().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts).size();
}

/* Матрица в QTextEdit: | 1.0000  2.0000 | */
QString MainWindow::matrixToString(int rows, int cols, double M[MAX_N][MAX_N]) {
    QString s;
    for (int i = 0; i < rows; i++) {
        s += "│ ";
        for (int j = 0; j < cols; j++) {
            s += QString::number(M[i][j], 'g', 6).rightJustified(10) + " ";
        }
        s += "│\n";
    }
    return s;
}

/* Вектор в виде "( 1, 2, 3 )" */
QString MainWindow::vectorToString(int n, double v[]) {
    QString s = "( ";
    for (int i = 0; i < n; i++) {
        s += QString::number(v[i], 'g', 6) + (i < n - 1 ? ", " : " ");
    }
    s += ")";
    return s;
}

/* ============================================================
 *   КОНСТРУКТОР: собираем всё окно
 * ============================================================ */
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    // Глобальный стиль (кнопки, поля, таблицы)
    this->setStyleSheet(QString::fromLatin1(
        "QPushButton { background-color: #4a90d9; color: white; border: none; border-radius: 5px; padding: 8px 14px; font-weight: bold; min-height: 24px; }"
        "QPushButton:hover { background-color: #357abd; }"
        "QPushButton:pressed { background-color: #2a5f99; }"
        "QLineEdit, QSpinBox, QComboBox { border: 1px solid #7cb0d8; border-radius: 4px; padding: 4px; background-color: white; font-size: 12pt; }"
        "QTextEdit { border: 2px solid #34495e; border-radius: 6px; background-color: #f8f9fa; font-family: Consolas, 'Courier New', monospace; font-size: 12pt; }"
        "QTableWidget { background-color: white; border: 1px solid #cfe3f3; gridline-color: #d0e4f0; }"
        "QHeaderView::section { background-color: #e4f0fa; padding: 4px; border: 1px solid #cfe3f3; font-weight: bold; }"
        ));

    // Три вкладки
    QTabWidget* tabs = new QTabWidget(this);
    tabs->addTab(createMatrixTab(), "Матрицы");
    tabs->addTab(createSLETab(),    "СЛАУ");
    tabs->addTab(createVectorTab(), "Векторы");
    setCentralWidget(tabs);

    // Запоминаем последнее поле/таблицу — numpad будет вставлять туда
    connect(qApp, &QApplication::focusChanged, this, &MainWindow::onFocusChanged);

    // Панель ввода мышью справа — видна на всех вкладках
    QDockWidget* dock = new QDockWidget("🔢 Ввод чисел мышью", this);
    dock->setObjectName("numpadDock");
    dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    dock->setWidget(createNumpad());
    addDockWidget(Qt::RightDockWidgetArea, dock);

    setWindowTitle("Калькулятор линейной и векторной алгебры");
    resize(1100, 850);
}

/* ============================================================
 *   ВКЛАДКА «МАТРИЦЫ»
 *   Состав: две таблицы (A и B), выбор операции, k, кнопка
 *   «Применить размеры», поля «Ответ» и «Пошаговое решение».
 * ============================================================ */
QWidget* MainWindow::createMatrixTab() {
    QWidget* w = new QWidget;
    QVBoxLayout* main = new QVBoxLayout(w);

    /* 1. ВЕРХ: две матрицы A и B */
    QHBoxLayout* matsL = new QHBoxLayout;

    // --- Матрица A ---
    QGroupBox* grpA = new QGroupBox("🔵 Матрица A");
    grpA->setStyleSheet(groupStyle("#4a90d9", "#f0f6fc"));
    QVBoxLayout* layA = new QVBoxLayout(grpA);
    QHBoxLayout* sizeA = new QHBoxLayout;
    matRowsA = new QSpinBox; matRowsA->setRange(1, MAX_N); matRowsA->setValue(2);
    matColsA = new QSpinBox; matColsA->setRange(1, MAX_N); matColsA->setValue(2);
    sizeA->addWidget(new QLabel("Размер:")); sizeA->addWidget(matRowsA);
    sizeA->addWidget(new QLabel("×")); sizeA->addWidget(matColsA); sizeA->addStretch();
    layA->addLayout(sizeA);
    tableA = new QTableWidget(2, 2);
    tableA->horizontalHeader()->setDefaultSectionSize(60);
    tableA->verticalHeader()->setDefaultSectionSize(28);
    layA->addWidget(tableA);

    // --- Матрица B ---
    QGroupBox* grpB = new QGroupBox("🟢 Матрица B");
    grpB->setStyleSheet(groupStyle("#5cb85c", "#f0faf0"));
    QVBoxLayout* layB = new QVBoxLayout(grpB);
    QHBoxLayout* sizeB = new QHBoxLayout;
    matRowsB = new QSpinBox; matRowsB->setRange(1, MAX_N); matRowsB->setValue(2);
    matColsB = new QSpinBox; matColsB->setRange(1, MAX_N); matColsB->setValue(2);
    sizeB->addWidget(new QLabel("Размер:")); sizeB->addWidget(matRowsB);
    sizeB->addWidget(new QLabel("×")); sizeB->addWidget(matColsB); sizeB->addStretch();
    layB->addLayout(sizeB);
    tableB = new QTableWidget(2, 2);
    tableB->horizontalHeader()->setDefaultSectionSize(60);
    tableB->verticalHeader()->setDefaultSectionSize(28);
    layB->addWidget(tableB);

    matsL->addWidget(grpA); matsL->addWidget(grpB);
    main->addLayout(matsL);

    /* 2. ПАНЕЛЬ УПРАВЛЕНИЯ */
    QGroupBox* grpCtrl = new QGroupBox("⚙ Выбор операции");
    grpCtrl->setStyleSheet(groupStyle("#e67e22", "#fdf6ec"));
    QHBoxLayout* layCtrl = new QHBoxLayout(grpCtrl);

    // Порядок пунктов ВАЖЕН: индексы используются в onExecuteMatrixOp()
    matOpCombo = new QComboBox;
    matOpCombo->addItems({
        "A + B (сложение)",       // 0
        "A − B (вычитание)",      // 1
        "A · k (умножить на число)", // 2
        "A · B (умножение матриц)", // 3
        "Aᵀ (транспонирование)",  // 4
        "det A (определитель)",   // 5
        "rank A (ранг)",          // 6
        "A⁻¹ (обратная)"          // 7
    });

    matScalar = new QLineEdit("2");
    matScalar->setFixedWidth(60);

    QPushButton* btnRun = new QPushButton("▶ ВЫЧИСЛИТЬ");
    btnRun->setStyleSheet("QPushButton { background-color: #27ae60; font-size: 14pt; } QPushButton:hover { background-color: #219150; }");

    layCtrl->addWidget(new QLabel("Операция:"));
    layCtrl->addWidget(matOpCombo, 1);
    layCtrl->addWidget(new QLabel("k ="));
    layCtrl->addWidget(matScalar);
    layCtrl->addWidget(btnRun);
    main->addWidget(grpCtrl);

    // Отдельная кнопка — применить размеры к таблицам
    QPushButton* btnResize = new QPushButton("📏 Применить размеры матриц");
    btnResize->setStyleSheet("QPushButton { background-color: #95a5a6; } QPushButton:hover { background-color: #7f8c8d; }");
    main->addWidget(btnResize);

    /* 3. НИЗ: Ответ и Решение — раздельно */
    QHBoxLayout* bottomL = new QHBoxLayout;

    QGroupBox* grpAns = new QGroupBox("✅ Ответ");
    grpAns->setStyleSheet(groupStyle("#2980b9", "#f0f6fc"));
    QVBoxLayout* layAns = new QVBoxLayout(grpAns);
    matAnswer = new QTextEdit; matAnswer->setReadOnly(true);
    layAns->addWidget(matAnswer);

    QGroupBox* grpSol = new QGroupBox("📋 Пошаговое решение");
    grpSol->setStyleSheet(groupStyle("#34495e", "#f8f9fa"));
    QVBoxLayout* laySol = new QVBoxLayout(grpSol);
    matSolution = new QTextEdit; matSolution->setReadOnly(true);
    laySol->addWidget(matSolution);

    bottomL->addWidget(grpAns, 1);   // Ответ — 1 часть ширины
    bottomL->addWidget(grpSol, 2);   // Решение — 2 части
    main->addLayout(bottomL);

    connect(btnResize, &QPushButton::clicked, this, &MainWindow::onResizeMatrices);
    connect(btnRun,    &QPushButton::clicked, this, &MainWindow::onExecuteMatrixOp);
    return w;
}

/* Синхронизировать количество строк/столбцов в таблицах с QSpinBox */
void MainWindow::onResizeMatrices() {
    tableA->setRowCount(matRowsA->value()); tableA->setColumnCount(matColsA->value());
    tableB->setRowCount(matRowsB->value()); tableB->setColumnCount(matColsB->value());
}

/* Основной обработчик всех матричных операций.
 * Схема:
 *   1) Читаем A (всегда) и B (только для A+B, A−B, A·B).
 *   2) Проверяем размеры/условия.
 *   3) Вызываем solveXxx, результат — в C.
 *   4) Лог в поле «Пошаговое решение», ответ — в поле «Ответ».
 */
void MainWindow::onExecuteMatrixOp() {
    onResizeMatrices();   // подтянуть размеры таблиц к значениям QSpinBox
    int op = matOpCombo->currentIndex();
    int rA = matRowsA->value(), cA = matColsA->value();
    int rB = matRowsB->value(), cB = matColsB->value();
    double A[MAX_N][MAX_N], B[MAX_N][MAX_N], C[MAX_N][MAX_N];

    // A нужна всегда
    if (!readMatrixFrom(tableA, rA, cA, A)) {
        matAnswer->setPlainText("Ошибка: в матрице A есть нечисловые значения.");
        matSolution->clear();
        return;
    }

    // B нужна только для A+B, A−B и A·B. Мусор в B при det/rank/транспонировании
    // не должен мешать — поэтому читаем её лениво.
    bool needB = (op == 0 || op == 1 || op == 3);
    if (needB && !readMatrixFrom(tableB, rB, cB, B)) {
        matAnswer->setPlainText("Ошибка: в матрице B есть нечисловые значения.");
        matSolution->clear();
        return;
    }

    clearLog();
    QString ans = "";

    // Проверки и вызовы
    if (op == 0 || op == 1) { // A+B, A-B
        if (rA != rB || cA != cB) {
            matAnswer->setPlainText("Ошибка: размеры не совпадают.");
            matSolution->clear(); return;
        }
        if (op == 0) { solveMatAdd(rA, cA, A, B, C); ans = "A + B =\n" + matrixToString(rA, cA, C); }
        else         { solveMatSub(rA, cA, A, B, C); ans = "A − B =\n" + matrixToString(rA, cA, C); }
    }
    else if (op == 2) { // A*k
        bool ok; double k = matScalar->text().toDouble(&ok);
        if (!ok) { matAnswer->setPlainText("Ошибка: k не число."); matSolution->clear(); return; }
        solveMatMulScalar(rA, cA, A, k, C);
        ans = "A · " + QString::number(k) + " =\n" + matrixToString(rA, cA, C);
    }
    else if (op == 3) { // A*B
        if (cA != rB) { matAnswer->setPlainText("Ошибка: столбцы A != строки B."); matSolution->clear(); return; }
        solveMatMul(rA, cA, A, rB, cB, B, C);
        ans = "A · B =\n" + matrixToString(rA, cB, C);
    }
    else if (op == 4) { // A^T
        solveMatTranspose(rA, cA, A, C);
        ans = "Aᵀ =\n" + matrixToString(cA, rA, C);
    }
    else if (op == 5) { // det A
        if (rA != cA) { matAnswer->setPlainText("Ошибка: только для квадратной."); matSolution->clear(); return; }
        double d = solveMatDet(rA, A);
        ans = "det A = " + QString::number(d);
    }
    else if (op == 6) { // rank A
        int rk = solveMatRank(rA, cA, A);
        ans = "rank A = " + QString::number(rk);
    }
    else if (op == 7) { // A^-1
        if (rA != cA) { matAnswer->setPlainText("Ошибка: только для квадратной."); matSolution->clear(); return; }
        if (!solveMatInverse(rA, A, C)) {
            matAnswer->setPlainText("Матрица вырождена.");
            matSolution->setPlainText(QString::fromUtf8(gLog));
            return;
        }
        ans = "A⁻¹ =\n" + matrixToString(rA, rA, C);
    }

    // Вывод результата
    matAnswer->setPlainText(ans);
    matSolution->setPlainText(QString::fromUtf8(gLog));
}

/* ============================================================
 *   ВКЛАДКА «СЛАУ»
 *   Состав: A (n×n), b (строка чисел), метод, «РЕШИТЬ».
 * ============================================================ */
QWidget* MainWindow::createSLETab() {
    QWidget* w = new QWidget;
    QVBoxLayout* main = new QVBoxLayout(w);

    // Матрица коэффициентов A (n×n)
    QGroupBox* grpA = new QGroupBox("🟢 Матрица коэффициентов A");
    grpA->setStyleSheet(groupStyle("#27ae60", "#f0faf0"));
    QVBoxLayout* layA = new QVBoxLayout(grpA);
    QHBoxLayout* topA = new QHBoxLayout;
    sleN = new QSpinBox; sleN->setRange(1, MAX_N); sleN->setValue(3);
    topA->addWidget(new QLabel("n =")); topA->addWidget(sleN); topA->addStretch();
    layA->addLayout(topA);
    sleA = new QTableWidget(3, 3);
    sleA->horizontalHeader()->setDefaultSectionSize(70);
    layA->addWidget(sleA);
    main->addWidget(grpA);

    QHBoxLayout* midL = new QHBoxLayout;

    // Вектор b — в одну строку через пробел
    QGroupBox* grpB = new QGroupBox("🟠 Вектор b");
    grpB->setStyleSheet(groupStyle("#e67e22", "#fdf6ec"));
    QHBoxLayout* layB = new QHBoxLayout(grpB);
    sleB = new QLineEdit("1 2 3");
    layB->addWidget(sleB);

    // Метод решения
    QGroupBox* grpCtrl = new QGroupBox("⚙ Выбор метода");
    grpCtrl->setStyleSheet(groupStyle("#8e44ad", "#f5f0fa"));
    QHBoxLayout* layCtrl = new QHBoxLayout(grpCtrl);
    sleOpCombo = new QComboBox;
    // Порядок ВАЖЕН: индексы используются в onExecuteSLE()
    sleOpCombo->addItems({"Метод Гаусса", "Метод Крамера", "Матричный метод"});
    QPushButton* btnRun = new QPushButton("▶ РЕШИТЬ");
    btnRun->setStyleSheet("QPushButton { background-color: #27ae60; } QPushButton:hover { background-color: #219150; }");
    layCtrl->addWidget(sleOpCombo); layCtrl->addWidget(btnRun);

    midL->addWidget(grpB, 1); midL->addWidget(grpCtrl, 1);
    main->addLayout(midL);

    // Ответ + пошаговое решение
    QHBoxLayout* bottomL = new QHBoxLayout;
    QGroupBox* grpAns = new QGroupBox("✅ Ответ");
    grpAns->setStyleSheet(groupStyle("#2980b9", "#f0f6fc"));
    QVBoxLayout* layAns = new QVBoxLayout(grpAns);
    sleAnswer = new QTextEdit; sleAnswer->setReadOnly(true);
    layAns->addWidget(sleAnswer);

    QGroupBox* grpSol = new QGroupBox("📋 Пошаговое решение");
    grpSol->setStyleSheet(groupStyle("#34495e", "#f8f9fa"));
    QVBoxLayout* laySol = new QVBoxLayout(grpSol);
    sleSolution = new QTextEdit; sleSolution->setReadOnly(true);
    laySol->addWidget(sleSolution);

    bottomL->addWidget(grpAns, 1); bottomL->addWidget(grpSol, 2);
    main->addLayout(bottomL);

    connect(btnRun, &QPushButton::clicked, this, &MainWindow::onExecuteSLE);
    connect(sleN, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::onResizeSLE);
    return w;
}

/* Подогнать таблицу A под n */
void MainWindow::onResizeSLE() {
    int n = sleN->value();
    sleA->setRowCount(n); sleA->setColumnCount(n);
}

/* Обработчик «РЕШИТЬ» на вкладке СЛАУ */
void MainWindow::onExecuteSLE() {
    onResizeSLE();
    int n = sleN->value(), op = sleOpCombo->currentIndex();

    // Длина b должна быть ровно n
    if (vecCount(sleB) != n) {
        sleAnswer->setPlainText("Ошибка: вектор b должен содержать ровно n компонент.");
        sleSolution->clear();
        return;
    }

    double A[MAX_N][MAX_N], b[MAX_N], x[MAX_N];
    if (!readMatrixFrom(sleA, n, n, A) || !readVectorFrom(sleB, n, b)) {
        sleAnswer->setPlainText("Ошибка: нечисловое значение во входных данных.");
        sleSolution->clear();
        return;
    }

    // Выбор метода: 0 — Гаусс, 1 — Крамер, 2 — матричный
    clearLog();
    bool ok = false;
    if (op == 0) ok = solveGauss(n, A, b, x);
    else if (op == 1) ok = solveCramer(n, A, b, x);
    else ok = solveMatrixMethod(n, A, b, x);

    if (ok) {
        QString ans = "Решение:\n";
        for (int i = 0; i < n; i++)
            ans += "x" + QString::number(i+1) + " = " + QString::number(x[i], 'g', 6) + "\n";
        sleAnswer->setPlainText(ans);
    } else {
        sleAnswer->setPlainText("Ошибка: система несовместна, не единственна или вырождена.");
    }
    sleSolution->setPlainText(QString::fromUtf8(gLog));
}

/* ============================================================
 *   ВКЛАДКА «ВЕКТОРЫ»
 * ============================================================ */
QWidget* MainWindow::createVectorTab() {
    QWidget* w = new QWidget;
    QVBoxLayout* main = new QVBoxLayout(w);

    // Три вектора через пробел
    QGroupBox* grpIn = new QGroupBox("🔵 Ввод векторов (через пробел)");
    grpIn->setStyleSheet(groupStyle("#4a90d9", "#f0f6fc"));
    QVBoxLayout* layIn = new QVBoxLayout(grpIn);

    QHBoxLayout* layA = new QHBoxLayout; vecA = new QLineEdit("1 2 3");
    layA->addWidget(new QLabel("a =")); layA->addWidget(vecA);

    QHBoxLayout* layB = new QHBoxLayout; vecB = new QLineEdit("4 5 6");
    layB->addWidget(new QLabel("b =")); layB->addWidget(vecB);

    QHBoxLayout* layC = new QHBoxLayout; vecC = new QLineEdit("7 8 9");
    layC->addWidget(new QLabel("c =")); layC->addWidget(vecC);

    layIn->addLayout(layA); layIn->addLayout(layB); layIn->addLayout(layC);
    main->addWidget(grpIn);

    // Выбор операции и k
    QGroupBox* grpCtrl = new QGroupBox("⚙ Операция");
    grpCtrl->setStyleSheet(groupStyle("#7f8c8d", "#f5f5f5"));
    QHBoxLayout* layCtrl = new QHBoxLayout(grpCtrl);

    vecOpCombo = new QComboBox;
    // Порядок ВАЖЕН: индексы используются в onExecuteVectorOp()
    vecOpCombo->addItems({
        "a + b",                       // 0
        "a − b",                       // 1
        "a · k",                       // 2
        "a · b (скалярное)",           // 3
        "a × b (векторное, 3D)",       // 4
        "(a, b, c) (смешанное, 3D)"    // 5
    });
    vecK = new QLineEdit("2"); vecK->setFixedWidth(60);
    QPushButton* btnRun = new QPushButton("▶ ВЫЧИСЛИТЬ");
    btnRun->setStyleSheet("QPushButton { background-color: #27ae60; } QPushButton:hover { background-color: #219150; }");

    layCtrl->addWidget(vecOpCombo, 1);
    layCtrl->addWidget(new QLabel("k =")); layCtrl->addWidget(vecK);
    layCtrl->addWidget(btnRun);
    main->addWidget(grpCtrl);

    // Ответ + пошаговое решение
    QHBoxLayout* bottomL = new QHBoxLayout;
    QGroupBox* grpAns = new QGroupBox("✅ Ответ");
    grpAns->setStyleSheet(groupStyle("#2980b9", "#f0f6fc"));
    QVBoxLayout* layAns = new QVBoxLayout(grpAns);
    vecAnswer = new QTextEdit; vecAnswer->setReadOnly(true);
    layAns->addWidget(vecAnswer);

    QGroupBox* grpSol = new QGroupBox("📋 Пошаговое решение");
    grpSol->setStyleSheet(groupStyle("#34495e", "#f8f9fa"));
    QVBoxLayout* laySol = new QVBoxLayout(grpSol);
    vecSolution = new QTextEdit; vecSolution->setReadOnly(true);
    laySol->addWidget(vecSolution);

    bottomL->addWidget(grpAns, 1); bottomL->addWidget(grpSol, 2);
    main->addLayout(bottomL);

    connect(btnRun, &QPushButton::clicked, this, &MainWindow::onExecuteVectorOp);
    return w;
}

/* Векторные операции.
 * Идея: читаем только те векторы, которые реально нужны:
 *   op == 2 (·k) не требует b,
 *   op != 5 не требует c.
 * Это защищает от мусора в «ненужном» поле. */
void MainWindow::onExecuteVectorOp() {
    int op = vecOpCombo->currentIndex();
    int nA = vecCount(vecA), nB = vecCount(vecB), nC = vecCount(vecC);

    bool needB = (op != 2);    // b не нужен только при a·k
    bool needC = (op == 5);    // c нужен только в смешанном

    // Защита от переполнения массивов a/b/c размера MAX_N
    if (nA > MAX_N || (needB && nB > MAX_N) || (needC && nC > MAX_N)) {
        vecAnswer->setPlainText("Ошибка: слишком много компонент вектора.");
        vecSolution->clear();
        return;
    }

    double a[MAX_N], b[MAX_N], c[MAX_N], res[MAX_N];
    clearLog();
    QString ans = "";

    if (op == 4 || op == 5) {
        // Векторное и смешанное — только 3D
        if (nA != 3 || nB != 3 || (op == 5 && nC != 3)) {
            vecAnswer->setPlainText("Ошибка: для этих операций нужно ровно 3 компоненты.");
            vecSolution->clear();
            return;
        }
        if (!readVectorFrom(vecA, 3, a) || !readVectorFrom(vecB, 3, b)) {
            vecAnswer->setPlainText("Ошибка: нечисловое значение в векторе.");
            vecSolution->clear();
            return;
        }
        if (op == 4) {
            solveVecCross(a, b, res);
            ans = "a × b = " + vectorToString(3, res);
        } else {
            if (!readVectorFrom(vecC, 3, c)) {
                vecAnswer->setPlainText("Ошибка: нечисловое значение в векторе c.");
                vecSolution->clear();
                return;
            }
            double m = solveVecMixed(a, b, c);
            ans = "(a, b, c) = " + QString::number(m);
        }
    } else {
        // Остальные операции: a и (кроме a·k) b одной длины
        if (nA == 0 || (op != 2 && nA != nB)) {
            vecAnswer->setPlainText("Ошибка: длины векторов не совпадают.");
            vecSolution->clear();
            return;
        }
        if (!readVectorFrom(vecA, nA, a)) {
            vecAnswer->setPlainText("Ошибка: нечисловое значение в векторе a.");
            vecSolution->clear();
            return;
        }
        if (op == 0) {
            if (!readVectorFrom(vecB, nA, b)) {
                vecAnswer->setPlainText("Ошибка: нечисловое значение в векторе b.");
                vecSolution->clear();
                return;
            }
            solveVecAdd(nA, a, b, res);
            ans = "a + b = " + vectorToString(nA, res);
        } else if (op == 1) {
            if (!readVectorFrom(vecB, nA, b)) {
                vecAnswer->setPlainText("Ошибка: нечисловое значение в векторе b.");
                vecSolution->clear();
                return;
            }
            solveVecSub(nA, a, b, res);
            ans = "a − b = " + vectorToString(nA, res);
        } else if (op == 2) {
            bool ok; double k = vecK->text().toDouble(&ok);
            if (!ok) {
                vecAnswer->setPlainText("Ошибка: k не число.");
                vecSolution->clear();
                return;
            }
            solveVecMulScalar(nA, a, k, res);
            ans = "a · " + QString::number(k) + " = " + vectorToString(nA, res);
        } else if (op == 3) {
            if (!readVectorFrom(vecB, nA, b)) {
                vecAnswer->setPlainText("Ошибка: нечисловое значение в векторе b.");
                vecSolution->clear();
                return;
            }
            double d = solveVecDot(nA, a, b);
            ans = "a · b = " + QString::number(d);
        }
    }

    vecAnswer->setPlainText(ans);
    vecSolution->setPlainText(QString::fromUtf8(gLog));
}

/* ============================================================
 *   ЭКРАННЫЙ БЛОК КНОПОК (numpad)
 *   Ключевой момент: setFocusPolicy(Qt::NoFocus), чтобы клик по
 *   кнопке не отбирал фокус у поля/таблицы.
 *   lastInput обновляется через QApplication::focusChanged.
 * ============================================================ */
QWidget* MainWindow::createNumpad() {
    QWidget* w = new QWidget;
    QGridLayout* g = new QGridLayout(w);
    g->setSpacing(4);

    // 4×4 сетка, последняя ячейка пустая. "␣" — пробел для векторов.
    const char* labels[] = {"7","8","9","⌫",
                            "4","5","6","C",
                            "1","2","3","-",
                            "0",".","␣"};
    for (int i = 0; i < 15; i++) {
        if (!*labels[i]) continue;
        QPushButton* b = new QPushButton(QString::fromUtf8(labels[i]));
        b->setFocusPolicy(Qt::NoFocus);   // ВАЖНО: не забирает фокус у поля ввода
        b->setMinimumSize(44, 36);
        QString t = QString::fromUtf8(labels[i]);
        connect(b, &QPushButton::clicked, this, [this, t]() { onNumpadKey(t); });
        g->addWidget(b, i / 4, i % 4);
    }
    return w;
}

/* Запоминаем последнее поле QLineEdit или QTableWidget, получившее фокус.
 * QPointer автоматически обнулится, если объект удалят. */
void MainWindow::onFocusChanged(QWidget*, QWidget* now) {
    if (qobject_cast<QLineEdit*>(now) || qobject_cast<QTableWidget*>(now))
        lastInput = now;
}

/* Вставка символа в lastInput.
 *  - QLineEdit: insert/backspace/clear — работает и для ячеек таблицы в режиме
 *    редактирования (там QLineEdit-редактор).
 *  - QTableWidget: пишем прямо в текущую ячейку.
 */
void MainWindow::onNumpadKey(const QString& key) {
    QWidget* target = lastInput.data();
    if (!target) return;

    if (QLineEdit* le = qobject_cast<QLineEdit*>(target)) {
        if (key == "⌫")      le->backspace();
        else if (key == "C") le->clear();
        else if (key == "␣") le->insert(" ");   // пробел для векторов
        else                 le->insert(key);
        return;
    }
    if (QTableWidget* t = qobject_cast<QTableWidget*>(target)) {
        if (key == "␣") return;                  // в ячейке пробел не нужен
        int r = t->currentRow(), c = t->currentColumn();
        if (r < 0 || c < 0) return;              // нет выделенной ячейки
        QTableWidgetItem* it = t->item(r, c);
        if (!it) { it = new QTableWidgetItem; t->setItem(r, c, it); }
        QString s = it->text();
        if (key == "⌫")      s.chop(1);
        else if (key == "C") s.clear();
        else                 s += key;
        it->setText(s);
    }
}