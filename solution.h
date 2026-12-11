#ifndef SOLUTION_H
#define SOLUTION_H

#ifdef __cplusplus
extern "C" {
#endif

#include "formulas.h"

/* Глобальный лог (для «пошагового решения»).
 * Размер 256 КБ — с запасом на матрицу 55×55, но при n ≈ 20 в Крамере
 * может быть обрезан — это нормально, ответ всё равно верный. */
extern char gLog[262144];
void clearLog(void);

/* ---------- МАТРИЦЫ ----------
 * solveXxx — обёртки над формулами из formulas.c.
 * Они вызывают matXxx и пишут в gLog подробный лог.
 */
void   solveMatAdd        (int rows, int cols, double A[MAX_N][MAX_N], double B[MAX_N][MAX_N], double C[MAX_N][MAX_N]);
void   solveMatSub        (int rows, int cols, double A[MAX_N][MAX_N], double B[MAX_N][MAX_N], double C[MAX_N][MAX_N]);
void   solveMatMulScalar  (int rows, int cols, double A[MAX_N][MAX_N], double k, double C[MAX_N][MAX_N]);
int    solveMatMul        (int rA, int cA, double A[MAX_N][MAX_N], int rB, int cB, double B[MAX_N][MAX_N], double C[MAX_N][MAX_N]);
void   solveMatTranspose  (int rows, int cols, double A[MAX_N][MAX_N], double T[MAX_N][MAX_N]);
double solveMatDet        (int n, double A[MAX_N][MAX_N]);             // возвращает det
int    solveMatRank       (int rows, int cols, double A[MAX_N][MAX_N]); // возвращает ранг
int    solveMatInverse    (int n, double A[MAX_N][MAX_N], double Inv[MAX_N][MAX_N]); // 0 = вырождена

/* ---------- ВЕКТОРЫ ---------- */
void   solveVecAdd        (int n, double a[], double b[], double c[]);
void   solveVecSub        (int n, double a[], double b[], double c[]);
void   solveVecMulScalar  (int n, double a[], double k, double c[]);
double solveVecDot        (int n, double a[], double b[]);
void   solveVecCross      (double a[3], double b[3], double c[3]);
double solveVecMixed      (double a[3], double b[3], double c[3]);

/* ---------- СЛАУ ----------
 * Возвращают 1 при успехе, 0 при невозможности (вырождена / несовместна).
 * Решение пишется в x[0..n-1].
 */
int solveGauss            (int n, double A[MAX_N][MAX_N], double b[], double x[]);
int solveCramer           (int n, double A[MAX_N][MAX_N], double b[], double x[]);
int solveMatrixMethod     (int n, double A[MAX_N][MAX_N], double b[], double x[]);

#ifdef __cplusplus
}
#endif
#endif