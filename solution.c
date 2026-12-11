#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include "solution.h"

/* ============================================================
 *   ЛОГИРОВАНИЕ
 *   gLog — один на всю программу. clearLog() обнуляет его перед каждой командой,
 *   appLog() дописывает строку (как printf, только в буфер).
 * ============================================================ */

char gLog[262144] = "";
void clearLog(void) { gLog[0] = '\0'; }

static void appLog(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int len = (int)strlen(gLog);
    vsnprintf(gLog + len, sizeof(gLog) - len, fmt, args);
    va_end(args);
}

/* Печать матрицы rows×cols с именем */
static void logMatrix(const char* name, int rows, int cols, double M[MAX_N][MAX_N]) {
    appLog("%s (%dx%d):\n", name, rows, cols);
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) appLog("%10.4f", M[i][j]);
        appLog("\n");
    }
}

/* Печать вектора длины n */
static void logVector(const char* name, int n, double v[]) {
    appLog("%s = (", name);
    for (int i = 0; i < n; i++) {
        if (i) appLog(", ");
        appLog("%.4f", v[i]);
    }
    appLog(")\n");
}

/* ============================================================
 *   МАТРИЦЫ: обёртки с логом «поэлементно» для небольших размеров
 *   (≤ 36 элементов — чтобы лог не распухал на 50×50)
 * ============================================================ */

void solveMatAdd(int rows, int cols,
                 double A[MAX_N][MAX_N], double B[MAX_N][MAX_N], double C[MAX_N][MAX_N]) {
    appLog("=== Сложение матриц: C[i][j] = A[i][j] + B[i][j] ===\n");
    logMatrix("A", rows, cols, A);
    logMatrix("B", rows, cols, B);
    matAdd(rows, cols, A, B, C);
    int small = (rows * cols <= 36);
    if (small) appLog("Поэлементно:\n");
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            if (small)
                appLog("  C[%d][%d] = %.4f + %.4f = %.4f\n",
                       i+1, j+1, A[i][j], B[i][j], C[i][j]);
    logMatrix("C = A + B", rows, cols, C);
}

void solveMatSub(int rows, int cols,
                 double A[MAX_N][MAX_N], double B[MAX_N][MAX_N], double C[MAX_N][MAX_N]) {
    appLog("=== Вычитание матриц: C[i][j] = A[i][j] - B[i][j] ===\n");
    logMatrix("A", rows, cols, A);
    logMatrix("B", rows, cols, B);
    matSub(rows, cols, A, B, C);
    int small = (rows * cols <= 36);
    if (small) appLog("Поэлементно:\n");
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            if (small)
                appLog("  C[%d][%d] = %.4f - %.4f = %.4f\n",
                       i+1, j+1, A[i][j], B[i][j], C[i][j]);
    logMatrix("C = A - B", rows, cols, C);
}

void solveMatMulScalar(int rows, int cols,
                       double A[MAX_N][MAX_N], double k, double C[MAX_N][MAX_N]) {
    appLog("=== Умножение на число: C[i][j] = A[i][j] * k, k = %.4f ===\n", k);
    logMatrix("A", rows, cols, A);
    matMulScalar(rows, cols, A, k, C);
    int small = (rows * cols <= 36);
    if (small) appLog("Поэлементно:\n");
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            if (small)
                appLog("  C[%d][%d] = %.4f * %.4f = %.4f\n",
                       i+1, j+1, A[i][j], k, C[i][j]);
    logMatrix("C = A * k", rows, cols, C);
}

/* Умножение матриц с полной раскладкой сумм для маленьких размеров */
int solveMatMul(int rA, int cA, double A[MAX_N][MAX_N],
                int rB, int cB, double B[MAX_N][MAX_N], double C[MAX_N][MAX_N]) {
    if (cA != rB) return 0;
    appLog("=== Умножение: C[i][j] = сумма по t A[i][t]*B[t][j], t=1..%d ===\n", cA);
    logMatrix("A", rA, cA, A);
    logMatrix("B", rB, cB, B);
    matMul(rA, cA, A, rB, cB, B, C);
    int small = (rA * cB <= 36);
    if (small) appLog("Поэлементно:\n");
    for (int i = 0; i < rA; i++)
        for (int j = 0; j < cB; j++) {
            if (!small) continue;
            appLog("  C[%d][%d] = ", i+1, j+1);
            for (int t = 0; t < cA; t++) {
                if (t > 0) appLog(" + ");
                appLog("%.4f*%.4f", A[i][t], B[t][j]);
            }
            appLog(" = %.4f\n", C[i][j]);
        }
    logMatrix("C = A * B", rA, cB, C);
    return 1;
}

void solveMatTranspose(int rows, int cols,
                       double A[MAX_N][MAX_N], double T[MAX_N][MAX_N]) {
    appLog("=== Транспонирование: T[j][i] = A[i][j] ===\n");
    logMatrix("A", rows, cols, A);
    matTranspose(rows, cols, A, T);
    int small = (rows * cols <= 36);
    if (small) appLog("Поэлементно:\n");
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            if (small)
                appLog("  T[%d][%d] = A[%d][%d] = %.4f\n",
                       j+1, i+1, i+1, j+1, A[i][j]);
    logMatrix("T = A^T", cols, rows, T);
}

/* det через метод Гаусса + подробный лог.
 * ВАЖНО: используется и в solveCramer. Поэтому "Исходная A" — обобщённое имя. */
double solveMatDet(int n, double A[MAX_N][MAX_N]) {
    static double M[MAX_N][MAX_N];
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            M[i][j] = A[i][j];
    appLog("=== Определитель, метод Гаусса (треугольный вид) ===\n");
    logMatrix("Исходная A", n, n, M);
    double det = 1.0;
    for (int col = 0; col < n; col++) {
        int pivot = col;
        for (int i = col; i < n; i++)
            if (fabs(M[i][col]) > fabs(M[pivot][col])) pivot = i;
        if (fabs(M[pivot][col]) < 1e-12) {
            appLog("Столбец %d нулевой -> det = 0\n", col+1);
            return 0.0;
        }
        if (pivot != col) {
            for (int j = 0; j < n; j++) {
                double tmp = M[col][j];
                M[col][j] = M[pivot][j];
                M[pivot][j] = tmp;
            }
            det = -det;                                 // перестановка строк — минус
            appLog("R%d <-> R%d (знак det меняется)\n", col+1, pivot+1);
        }
        det *= M[col][col];                             // домножаем на текущий диагональный
        appLog("det *= M[%d][%d] = %.4f  ->  det = %.6f\n",
               col+1, col+1, M[col][col], det);
        for (int i = col + 1; i < n; i++) {
            double f = M[i][col] / M[col][col];
            if (fabs(f) < 1e-15) continue;
            for (int j = col; j < n; j++) M[i][j] -= f * M[col][j];
        }
    }
    logMatrix("Треугольный вид", n, n, M);
    appLog("det = произведение диагонали = %.6f\n", det);
    return det;
}

/* Ранг + подробный лог преобразований */
int solveMatRank(int rows, int cols, double A[MAX_N][MAX_N]) {
    static double M[MAX_N][MAX_N];
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            M[i][j] = A[i][j];
    appLog("=== Ранг: приведение к ступенчатому виду ===\n");
    logMatrix("Исходная A", rows, cols, M);
    int rank = 0;
    for (int col = 0; col < cols && rank < rows; col++) {
        int pivot = rank;
        for (int i = rank; i < rows; i++)
            if (fabs(M[i][col]) > fabs(M[pivot][col])) pivot = i;
        if (fabs(M[pivot][col]) < 1e-12) {
            appLog("Столбец %d нулевой ниже диагонали — пропуск\n", col+1);
            continue;
        }
        if (pivot != rank) {
            for (int j = 0; j < cols; j++) {
                double tmp = M[rank][j];
                M[rank][j] = M[pivot][j];
                M[pivot][j] = tmp;
            }
            appLog("R%d <-> R%d\n", rank+1, pivot+1);
        }
        for (int i = rank + 1; i < rows; i++) {
            double f = M[i][col] / M[rank][col];
            if (fabs(f) < 1e-15) continue;
            for (int j = col; j < cols; j++) M[i][j] -= f * M[rank][j];
            appLog("R%d -= %.4f * R%d\n", i+1, f, rank+1);
        }
        rank++;
        appLog("Опорная строка %d найдена, rank = %d\n", rank, rank);
    }
    logMatrix("Ступенчатый вид", rows, cols, M);
    appLog("rank A = %d\n", rank);
    return rank;
}

/* Обратная + полный лог Гаусса-Жордана */
int solveMatInverse(int n, double A[MAX_N][MAX_N], double Inv[MAX_N][MAX_N]) {
    static double M[MAX_N][2 * MAX_N];
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++)  M[i][j] = A[i][j];
        for (int j = 0; j < n; j++)  M[i][n + j] = (i == j) ? 1 : 0;
    }
    appLog("=== Обратная, метод Гаусса-Жордана [A|E] -> [E|A^-1] ===\n");
    logMatrix("Исходная A", n, n, A);
    for (int col = 0; col < n; col++) {
        int pivot = col;
        for (int i = col; i < n; i++)
            if (fabs(M[i][col]) > fabs(M[pivot][col])) pivot = i;
        if (fabs(M[pivot][col]) < 1e-12) {
            appLog("Столбец %d нулевой -> матрица вырождена\n", col+1);
            return 0;
        }
        if (pivot != col) {
            for (int j = 0; j < 2 * n; j++) {
                double tmp = M[col][j];
                M[col][j] = M[pivot][j];
                M[pivot][j] = tmp;
            }
            appLog("R%d <-> R%d\n", col+1, pivot+1);
        }
        double d = M[col][col];
        for (int j = 0; j < 2 * n; j++) M[col][j] /= d;
        appLog("R%d /= %.4f (единица на диагонали)\n", col+1, d);
        for (int i = 0; i < n; i++) {
            if (i == col) continue;
            double f = M[i][col];
            if (fabs(f) < 1e-15) continue;
            for (int j = 0; j < 2 * n; j++) M[i][j] -= f * M[col][j];
            appLog("R%d -= %.4f * R%d\n", i+1, f, col+1);
        }
    }
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            Inv[i][j] = M[i][n + j];
    logMatrix("A^(-1)", n, n, Inv);
    return 1;
}

/* ============================================================
 *   ВЕКТОРЫ: обёртки с поэлементным логом (до 10 компонент)
 * ============================================================ */

void solveVecAdd(int n, double a[], double b[], double c[]) {
    appLog("=== Сложение: c[i] = a[i] + b[i] ===\n");
    logVector("a", n, a);
    logVector("b", n, b);
    vecAdd(n, a, b, c);
    if (n <= 10) appLog("Поэлементно:\n");
    for (int i = 0; i < n; i++)
        if (n <= 10)
            appLog("  c[%d] = %.4f + %.4f = %.4f\n",
                   i+1, a[i], b[i], c[i]);
    logVector("c = a + b", n, c);
}

void solveVecSub(int n, double a[], double b[], double c[]) {
    appLog("=== Вычитание: c[i] = a[i] - b[i] ===\n");
    logVector("a", n, a);
    logVector("b", n, b);
    vecSub(n, a, b, c);
    if (n <= 10) appLog("Поэлементно:\n");
    for (int i = 0; i < n; i++)
        if (n <= 10)
            appLog("  c[%d] = %.4f - %.4f = %.4f\n",
                   i+1, a[i], b[i], c[i]);
    logVector("c = a - b", n, c);
}

void solveVecMulScalar(int n, double a[], double k, double c[]) {
    appLog("=== Умножение на число: c[i] = a[i] * k, k = %.4f ===\n", k);
    logVector("a", n, a);
    vecMulScalar(n, a, k, c);
    if (n <= 10) appLog("Поэлементно:\n");
    for (int i = 0; i < n; i++)
        if (n <= 10)
            appLog("  c[%d] = %.4f * %.4f = %.4f\n",
                   i+1, a[i], k, c[i]);
    logVector("c = a * k", n, c);
}

double solveVecDot(int n, double a[], double b[]) {
    appLog("=== Скалярное: a · b = сумма a[i]*b[i] ===\n");
    logVector("a", n, a);
    logVector("b", n, b);
    double s = vecDot(n, a, b);
    if (n <= 10) {
        appLog("Поэлементно:\n  a · b = ");
        for (int i = 0; i < n; i++) {
            if (i > 0) appLog(" + ");
            appLog("%.4f*%.4f", a[i], b[i]);
        }
        appLog(" = %.6f\n", s);
    }
    appLog("a · b = %.6f\n", s);
    return s;
}

void solveVecCross(double a[3], double b[3], double c[3]) {
    appLog("=== Векторное: a × b ===\n");
    logVector("a", 3, a);
    logVector("b", 3, b);
    vecCross(a, b, c);
    // Показываем формулу по каждой компоненте — удобно для защиты
    appLog("  c1 = a2*b3 - a3*b2 = %.4f*%.4f - %.4f*%.4f = %.4f\n",
           a[1], b[2], a[2], b[1], c[0]);
    appLog("  c2 = a3*b1 - a1*b3 = %.4f*%.4f - %.4f*%.4f = %.4f\n",
           a[2], b[0], a[0], b[2], c[1]);
    appLog("  c3 = a1*b2 - a2*b1 = %.4f*%.4f - %.4f*%.4f = %.4f\n",
           a[0], b[1], a[1], b[0], c[2]);
    logVector("c = a × b", 3, c);
}

double solveVecMixed(double a[3], double b[3], double c[3]) {
    appLog("=== Смешанное: (a, b, c) = a · (b × c) ===\n");
    logVector("a", 3, a);
    logVector("b", 3, b);
    logVector("c", 3, c);
    double tmp[3];
    appLog("Шаг 1: b × c\n");
    vecCross(b, c, tmp);
    logVector("b × c", 3, tmp);
    appLog("Шаг 2: a · (b × c)\n");
    double s = vecDot(3, a, tmp);
    appLog("  = %.4f*%.4f + %.4f*%.4f + %.4f*%.4f = %.6f\n",
           a[0], tmp[0], a[1], tmp[1], a[2], tmp[2], s);
    appLog("(a, b, c) = %.6f\n", s);
    return s;
}

/* ============================================================
 *   СЛАУ: три метода, все через матрицы A и вектор b
 *   Возврат: 1 — есть единственное решение (в x),
 *            0 — вырождена / несовместна / решение не единственно
 * ============================================================ */

/* Метод Гаусса: приводим [A|b] к треугольному виду, затем обратный ход.
 * Проверки в конце: 0 = не 0 — несовместна; rank < n — решений бесконечно много. */
int solveGauss(int n, double A[MAX_N][MAX_N], double b[], double x[]) {
    static double M[MAX_N][MAX_N + 1];   // расширенная матрица [A | b]
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) M[i][j] = A[i][j];
        M[i][n] = b[i];
    }
    appLog("=== СЛАУ: метод Гаусса ===\n");
    appLog("Расширенная матрица [A | b]:\n");
    for (int i = 0; i < n; i++) {
        for (int j = 0; j <= n; j++) appLog("%10.4f", M[i][j]);
        appLog("\n");
    }
    int row = 0;
    // Прямой ход
    for (int col = 0; col < n && row < n; col++) {
        int pivot = row;
        for (int i = row; i < n; i++)
            if (fabs(M[i][col]) > fabs(M[pivot][col])) pivot = i;
        if (fabs(M[pivot][col]) < 1e-12) continue;
        if (pivot != row) {
            for (int j = 0; j <= n; j++) {
                double tmp = M[row][j];
                M[row][j] = M[pivot][j];
                M[pivot][j] = tmp;
            }
            appLog("R%d <-> R%d\n", row+1, pivot+1);
        }
        for (int i = row + 1; i < n; i++) {
            double f = M[i][col] / M[row][col];
            if (fabs(f) < 1e-15) continue;
            for (int j = col; j <= n; j++) M[i][j] -= f * M[row][j];
            appLog("R%d -= %.4f * R%d\n", i+1, f, row+1);
        }
        row++;
    }
    appLog("Треугольный вид:\n");
    for (int i = 0; i < n; i++) {
        for (int j = 0; j <= n; j++) appLog("%10.4f", M[i][j]);
        appLog("\n");
    }
    // Проверка на несовместность: строка 0 0 ... 0 | ≠0
    for (int i = 0; i < n; i++) {
        int allZero = 1;
        for (int j = 0; j < n; j++) if (fabs(M[i][j]) > 1e-9) allZero = 0;
        if (allZero && fabs(M[i][n]) > 1e-9) {
            appLog("Строка %d: 0 = не 0 -> система несовместна\n", i+1);
            return 0;
        }
    }
    // Не хватило опорных строк ⇒ решений бесконечно много
    if (row < n) {
        appLog("Опорных строк %d < n=%d -> решение не единственно\n", row, n);
        return 0;
    }
    // Обратный ход: выражаем x[i] снизу вверх
    appLog("Обратный ход:\n");
    for (int i = n - 1; i >= 0; i--) {
        double s = M[i][n];
        for (int j = i + 1; j < n; j++) s -= M[i][j] * x[j];
        if (fabs(M[i][i]) < 1e-12) return 0;
        x[i] = s / M[i][i];
        appLog("  x%d = %.6f\n", i+1, x[i]);
    }
    return 1;
}

/* Метод Крамера: x[k] = det(A_k) / det(A).
 * A_k — копия A, где k-й столбец заменён вектором b. */
int solveCramer(int n, double A[MAX_N][MAX_N], double b[], double x[]) {
    appLog("=== СЛАУ: метод Крамера ===\n");
    logMatrix("A", n, n, A);
    logVector("b", n, b);
    double detA = solveMatDet(n, A);
    appLog("det(A) = %.6f (используется как знаменатель)\n", detA);
    if (fabs(detA) < 1e-12) {
        appLog("det(A) = 0 -> метод Крамера неприменим\n");
        return 0;
    }
    for (int k = 0; k < n; k++) {
        static double Ak[MAX_N][MAX_N];
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                Ak[i][j] = (j == k) ? b[i] : A[i][j];
        appLog("Замена столбца %d на вектор b:\n", k+1);
        logMatrix("A_k", n, n, Ak);
        double dk = solveMatDet(n, Ak);
        x[k] = dk / detA;
        appLog("delta%d = det(A_%d) = %.6f  ->  x%d = %.6f\n",
               k+1, k+1, dk, k+1, x[k]);
    }
    return 1;
}

/* Матричный метод: x = A^-1 · b. Работает только при det A != 0. */
int solveMatrixMethod(int n, double A[MAX_N][MAX_N], double b[], double x[]) {
    appLog("=== СЛАУ: матричный метод (x = A^-1 * b) ===\n");
    logMatrix("A", n, n, A);
    logVector("b", n, b);
    static double Inv[MAX_N][MAX_N];
    if (!solveMatInverse(n, A, Inv)) {
        appLog("Матрица вырождена -> обратной нет\n");
        return 0;
    }
    for (int i = 0; i < n; i++) {
        x[i] = 0;
        appLog("x%d = ", i+1);
        for (int j = 0; j < n; j++) {
            x[i] += Inv[i][j] * b[j];
            if (j > 0) appLog(" + ");
            appLog("%.4f*%.4f", Inv[i][j], b[j]);
        }
        appLog(" = %.6f\n", x[i]);
    }
    return 1;
}