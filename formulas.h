#ifndef FORMULAS_H
#define FORMULAS_H

/*
 * Максимальный размер матриц (и векторов).
 * 55 — с запасом, чтобы 55×55 Гаусс (O(n^3) ≈ 166k операций) укладывался
 * в требование «не более 10 секунд».
 */
#ifdef __cplusplus
extern "C" {   // extern "C" — чтобы C++ (mainwindow.cpp) мог линковаться с C-кодом
#endif

#define MAX_N 55

/* ---------- МАТРИЦЫ ----------
 * Все размеры передаются явно (rows, cols), массивы фиксированного размера
 * MAX_N × MAX_N. Передача через double A[MAX_N][MAX_N] — это на самом деле
 * указатель на массив MAX_N double, тип обязателен для корректной индексации.
 */

void   matAdd        (int rows, int cols, double A[MAX_N][MAX_N], double B[MAX_N][MAX_N], double C[MAX_N][MAX_N]); // C = A + B
void   matSub        (int rows, int cols, double A[MAX_N][MAX_N], double B[MAX_N][MAX_N], double C[MAX_N][MAX_N]); // C = A − B
void   matMulScalar  (int rows, int cols, double A[MAX_N][MAX_N], double k, double C[MAX_N][MAX_N]);               // C = A·k
int    matMul        (int rA, int cA, double A[MAX_N][MAX_N], int rB, int cB, double B[MAX_N][MAX_N], double C[MAX_N][MAX_N]); // C = A·B, 0 если размеры несовместимы
void   matTranspose  (int rows, int cols, double A[MAX_N][MAX_N], double T[MAX_N][MAX_N]);                          // T = A^T
double matDet        (int n, double A[MAX_N][MAX_N]);                                                               // det A (метод Гаусса)
int    matRank       (int rows, int cols, double A[MAX_N][MAX_N]);                                                  // rank A (ступенчатый вид)
int    matInverse    (int n, double A[MAX_N][MAX_N], double Inv[MAX_N][MAX_N]);                                     // Inv = A^-1, 0 если вырождена

/* ---------- ВЕКТОРЫ ----------
 * Векторы — обычные double[] длины n.
 */

void   vecAdd        (int n, double a[], double b[], double c[]);           // c = a + b
void   vecSub        (int n, double a[], double b[], double c[]);           // c = a − b
void   vecMulScalar  (int n, double a[], double k, double c[]);             // c = a·k
double vecDot        (int n, double a[], double b[]);                       // скалярное a·b
void   vecCross      (double a[3], double b[3], double c[3]);               // векторное a × b (только 3D)
double vecMixed      (double a[3], double b[3], double c[3]);               // смешанное (a, b, c) = a·(b×c)

#ifdef __cplusplus
}
#endif
#endif