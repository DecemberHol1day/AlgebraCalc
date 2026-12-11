#include <math.h>
#include "formulas.h"

/* ============================================================
 *   СЛОЖЕНИЕ МАТРИЦ: C[i][j] = A[i][j] + B[i][j]
 * ============================================================ */
void matAdd(int rows, int cols,
            double A[MAX_N][MAX_N], double B[MAX_N][MAX_N], double C[MAX_N][MAX_N]) {
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            C[i][j] = A[i][j] + B[i][j];
}

/* ============================================================
 *   ВЫЧИТАНИЕ МАТРИЦ: C[i][j] = A[i][j] - B[i][j]
 * ============================================================ */
void matSub(int rows, int cols,
            double A[MAX_N][MAX_N], double B[MAX_N][MAX_N], double C[MAX_N][MAX_N]) {
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            C[i][j] = A[i][j] - B[i][j];
}

/* ============================================================
 *   УМНОЖЕНИЕ НА ЧИСЛО: C[i][j] = A[i][j] * k
 * ============================================================ */
void matMulScalar(int rows, int cols,
                  double A[MAX_N][MAX_N], double k, double C[MAX_N][MAX_N]) {
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            C[i][j] = A[i][j] * k;
}

/* ============================================================
 *   УМНОЖЕНИЕ МАТРИЦ: C[i][j] = сумма A[i][t] * B[t][j]
 * ============================================================ */
int matMul(int rA, int cA, double A[MAX_N][MAX_N],
           int rB, int cB, double B[MAX_N][MAX_N], double C[MAX_N][MAX_N]) {
    if (cA != rB) return 0;   // несогласованные размеры — умножать нельзя
    for (int i = 0; i < rA; i++) {
        for (int j = 0; j < cB; j++) {
            C[i][j] = 0;
            for (int t = 0; t < cA; t++)
                C[i][j] += A[i][t] * B[t][j];
        }
    }
    return 1;
}

/* ============================================================
 *   ТРАНСПОНИРОВАНИЕ: T[j][i] = A[i][j]
 * ============================================================ */
void matTranspose(int rows, int cols,
                  double A[MAX_N][MAX_N], double T[MAX_N][MAX_N]) {
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            T[j][i] = A[i][j];
}

/* ============================================================
 *   ОПРЕДЕЛИТЕЛЬ (ГАУСС)
 * ============================================================ */
double matDet(int n, double A[MAX_N][MAX_N]) {
    static double M[MAX_N][MAX_N];   // static: 55×55 double ≈ 24 КБ, на стеке рискованно
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            M[i][j] = A[i][j];

    double det = 1.0;
    for (int col = 0; col < n; col++) {
        int pivot = col;
        for (int i = col; i < n; i++)
            if (fabs(M[i][col]) > fabs(M[pivot][col])) pivot = i;
        // Выбор ведущего элемента по |.| — защита от деления на очень малое число
        if (fabs(M[pivot][col]) < 1e-12) return 0.0;
        if (pivot != col) {
            for (int j = 0; j < n; j++) {
                double tmp = M[col][j];
                M[col][j] = M[pivot][j];
                M[pivot][j] = tmp;
            }
            det = -det;   // перестановка двух строк меняет знак определителя
        }
        det *= M[col][col];
        for (int i = col + 1; i < n; i++) {
            double f = M[i][col] / M[col][col];
            for (int j = col; j < n; j++)
                M[i][j] -= f * M[col][j];
        }
    }
    return det;
}

/* ============================================================
 *   РАНГ (СТУПЕНЧАТЫЙ ВИД)
 * ============================================================ */
int matRank(int rows, int cols, double A[MAX_N][MAX_N]) {
    static double M[MAX_N][MAX_N];
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            M[i][j] = A[i][j];

    int rank = 0;
    for (int col = 0; col < cols && rank < rows; col++) {
        // rank < rows: ранг не может превышать число строк
        int pivot = rank;
        for (int i = rank; i < rows; i++)
            if (fabs(M[i][col]) > fabs(M[pivot][col])) pivot = i;
        if (fabs(M[pivot][col]) < 1e-12) continue;
        for (int j = 0; j < cols; j++) {
            double tmp = M[rank][j];
            M[rank][j] = M[pivot][j];
            M[pivot][j] = tmp;
        }
        for (int i = rank + 1; i < rows; i++) {
            double f = M[i][col] / M[rank][col];
            for (int j = col; j < cols; j++)
                M[i][j] -= f * M[rank][j];
        }
        rank++;
    }
    return rank;
}

/* ============================================================
 *   ОБРАТНАЯ (ГАУСС-ЖОРДАН)
 * ============================================================ */
int matInverse(int n, double A[MAX_N][MAX_N], double Inv[MAX_N][MAX_N]) {
    static double M[MAX_N][2 * MAX_N];
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++)  M[i][j] = A[i][j];
        for (int j = 0; j < n; j++)  M[i][n + j] = (i == j) ? 1 : 0;
    }
    for (int col = 0; col < n; col++) {
        int pivot = col;
        for (int i = col; i < n; i++)
            if (fabs(M[i][col]) > fabs(M[pivot][col])) pivot = i;
        if (fabs(M[pivot][col]) < 1e-12) return 0;
        for (int j = 0; j < 2 * n; j++) {
            double tmp = M[col][j];
            M[col][j] = M[pivot][j];
            M[pivot][j] = tmp;
        }
        double d = M[col][col];
        for (int j = 0; j < 2 * n; j++) M[col][j] /= d;
        // Метод Гаусса-Жордана: обнуляем столбец и ВЫШЕ диагонали тоже,
        // поэтому i от 0, а не от col+1
        for (int i = 0; i < n; i++) {
            if (i == col) continue;
            double f = M[i][col];
            for (int j = 0; j < 2 * n; j++) M[i][j] -= f * M[col][j];
        }
    }
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            Inv[i][j] = M[i][n + j];
    return 1;
}

/* ============================================================
 *   СЛОЖЕНИЕ ВЕКТОРОВ: c[i] = a[i] + b[i]
 * ============================================================ */
void vecAdd(int n, double a[], double b[], double c[]) {
    for (int i = 0; i < n; i++) c[i] = a[i] + b[i];
}

/* ============================================================
 *   ВЫЧИТАНИЕ ВЕКТОРОВ: c[i] = a[i] - b[i]
 * ============================================================ */
void vecSub(int n, double a[], double b[], double c[]) {
    for (int i = 0; i < n; i++) c[i] = a[i] - b[i];
}

/* ============================================================
 *   УМНОЖЕНИЕ ВЕКТОРА НА ЧИСЛО: c[i] = a[i] * k
 * ============================================================ */
void vecMulScalar(int n, double a[], double k, double c[]) {
    for (int i = 0; i < n; i++) c[i] = a[i] * k;
}

/* ============================================================
 *   СКАЛЯРНОЕ: a · b = сумма a[i] * b[i]
 * ============================================================ */
double vecDot(int n, double a[], double b[]) {
    double s = 0;
    for (int i = 0; i < n; i++) s += a[i] * b[i];
    return s;
}

/* ============================================================
 *   ВЕКТОРНОЕ: c = a × b (только 3D)
 * ============================================================ */
void vecCross(double a[3], double b[3], double c[3]) {
    c[0] = a[1]*b[2] - a[2]*b[1];
    c[1] = a[2]*b[0] - a[0]*b[2];
    c[2] = a[0]*b[1] - a[1]*b[0];
}

/* ============================================================
 *   СМЕШАННОЕ: (a, b, c) = a · (b × c) (только 3D)
 * ============================================================ */
double vecMixed(double a[3], double b[3], double c[3]) {
    double tmp[3];
    vecCross(b, c, tmp);
    return vecDot(3, a, tmp);
}