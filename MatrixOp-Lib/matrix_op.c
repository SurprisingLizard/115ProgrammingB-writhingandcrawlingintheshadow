#include "matrix_op.h"
#include <math.h>
#include <stdio.h>

static void mat_zero(double out[SIZE][SIZE]) {
    int i, j;
    for (i = 0; i < SIZE; ++i) {
        for (j = 0; j < SIZE; ++j) {
            out[i][j] = 0.0;
        }
    }
}

/* ==========================================
 * [任務 1] Addition: out[i][j] = A[i][j] + B[i][j]
 * 分支建議: feat/matrix-add
 * ========================================== */
void mat_add(const double A[SIZE][SIZE], const double B[SIZE][SIZE], double out[SIZE][SIZE]) {
    int i, j;
    for (i = 0; i < SIZE; ++i) {
        for (j = 0; j < SIZE; ++j) {
            out[i][j] = A[i][j] + B[i][j];
        }
    }
}

/* ==========================================
 * [任務 2] Element-wise Multiplication: out[i][j] = A[i][j] * B[i][j]
 * 分支建議: feat/matrix-elem-mul
 * ========================================== */
void mat_elem_mul(const double A[SIZE][SIZE], const double B[SIZE][SIZE], double out[SIZE][SIZE]) {
    int i, j;
    for (i = 0; i < SIZE; ++i) {
        for (j = 0; j < SIZE; ++j) {
            out[i][j] = A[i][j] * B[i][j];
        }
    }
}

/* ==========================================
 * [任務 3] Transpose: out[i][j] = A[j][i]
 * 分支建議: feat/matrix-transpose
 * 提示: 建議先寫入暫存陣列再複製到 out，避免 A 與 out 指向同一陣列時覆寫資料
 * ========================================== */
void mat_transpose(const double A[SIZE][SIZE], double out[SIZE][SIZE]) {
    int i, j;
    double temp[SIZE][SIZE];

    for (i = 0; i < SIZE; ++i) {
        for (j = 0; j < SIZE; ++j) {
            temp[i][j] = A[j][i];
        }
    }

    for (i = 0; i < SIZE; ++i) {
        for (j = 0; j < SIZE; ++j) {
            out[i][j] = temp[i][j];
        }
    }
}

/* ==========================================
 * [任務 4] Matrix Multiplication: out[i][j] = sum_k (A[i][k] * B[k][j])
 * 分支建議: feat/matrix-mul
 * 提示: 建議先寫入暫存陣列再複製到 out
 * ========================================== */
void mat_mul(const double A[SIZE][SIZE], const double B[SIZE][SIZE], double out[SIZE][SIZE]) {
    int i, j, k;
    double temp[SIZE][SIZE] = {0};

    for (i = 0; i < SIZE; ++i) {
        for (j = 0; j < SIZE; ++j) {
            for (k = 0; k < SIZE; ++k) {
                temp[i][j] += A[i][k] * B[k][j];
            }
        }
    }

    for (i = 0; i < SIZE; ++i) {
        for (j = 0; j < SIZE; ++j) {
            out[i][j] = temp[i][j];
        }
    }
}

/* ==========================================
 * [任務 5] Det(2x2): M[0][0] * M[1][1] - M[0][1] * M[1][0]
 * 分支建議: feat/matrix-inverse (依序實作任務 5 -> 6 -> 7 -> 8)
 * ========================================== */
double mat_det2x2(const double M[2][2]) {
    return M[0][0] * M[1][1]
         - M[0][1] * M[1][0];
}

/* ==========================================
 * [任務 6] Det(3x3)
 * 依賴: 任務 5 (Det 2x2)
 * 公式: a11*a22*a33 + a12*a23*a31 + a13*a21*a32
 *     - a13*a22*a31 - a11*a23*a32 - a12*a21*a33
 * ========================================== */
double mat_det3x3(const double A[SIZE][SIZE]) {
    double M1[2][2] = {
        {A[1][1], A[1][2]},
        {A[2][1], A[2][2]}
    };

    double M2[2][2] = {
        {A[1][0], A[1][2]},
        {A[2][0], A[2][2]}
    };

    double M3[2][2] = {
        {A[1][0], A[1][1]},
        {A[2][0], A[2][1]}
    };

    return A[0][0] * mat_det2x2(M1)
         - A[0][1] * mat_det2x2(M2)
         + A[0][2] * mat_det2x2(M3);
}

/* ==========================================
 * [任務 7] Adjoint Matrix (3x3): adj(A) = (Cofactor(A))^T
 * 依賴: 任務 5 (Det 2x2) -> 任務 6 (Det 3x3)
 * 注意: 餘因子矩陣 C[i][j] = (-1)^(i+j) * M_ij，最後務必轉置 (out[j][i] = C[i][j])
 * ========================================== */
void mat_adj(const double A[SIZE][SIZE], double out[SIZE][SIZE]) {
    int i, j, r, c;
    int x, y;
    double M[2][2];
    double temp[SIZE][SIZE];

    for (i = 0; i < SIZE; ++i) {
        for (j = 0; j < SIZE; ++j) {

            x = 0;

            for (r = 0; r < SIZE; ++r) {
                if (r == i) {
                    continue;
                }

                y = 0;

                for (c = 0; c < SIZE; ++c) {
                    if (c == j) {
                        continue;
                    }

                    M[x][y] = A[r][c];
                    ++y;
                }

                ++x;
            }

            if ((i + j) % 2 == 0) {
                temp[j][i] = mat_det2x2(M);
            } else {
                temp[j][i] = -mat_det2x2(M);
            }
        }
    }

    for (i = 0; i < SIZE; ++i) {
        for (j = 0; j < SIZE; ++j) {
            out[i][j] = temp[i][j];
        }
    }
}

/* ==========================================
 * [任務 8] Inverse Matrix (3x3): A^(-1) = (1 / Det(A)) * adj(A)
 * 依賴: 任務 6 (Det 3x3) 與 任務 7 (Adj 3x3)
 * 防呆: 若 fabs(det) < 1e-9，回傳 0 並清空 out；否則計算反矩陣並回傳 1
 * ========================================== */
int mat_inv(const double A[SIZE][SIZE], double out[SIZE][SIZE]) {
    int i, j;
    double det = mat_det3x3(A);
    double adj[SIZE][SIZE];

    if (fabs(det) < 1e-9) {
        mat_zero(out);
        return 0;
    }

    mat_adj(A, adj);

    for (i = 0; i < SIZE; ++i) {
        for (j = 0; j < SIZE; ++j) {
            out[i][j] = adj[i][j] / det;
        }
    }

    return 1;
}

/* ==========================================
 * [任務 9] Pseudo Inverse (3x3): A^+ = (A^T * A)^(-1) * A^T
 * 依賴: 任務 3 (Transpose)、任務 4 (Matrix Mult)、任務 8 (Inv 3x3) 均合併後開始
 * 分支建議: feat/matrix-pinv
 * 防呆: 若 (A^T * A) 不可逆，回傳 0 並清空 out；否則計算結果並回傳 1
 * ========================================== */
int mat_pinv(const double A[SIZE][SIZE], double out[SIZE][SIZE]) {
    double AT[SIZE][SIZE];
    double ATA[SIZE][SIZE];
    double ATA_inv[SIZE][SIZE];

    mat_transpose(A, AT);
    mat_mul(AT, A, ATA);

    if (!mat_inv(ATA, ATA_inv)) {
        mat_zero(out);
        return 0;
    }

    mat_mul(ATA_inv, AT, out);
    return 1;
}

void mat_print(const char *label, const double A[SIZE][SIZE]) {
    int i, j;
    if (label != NULL) {
        printf("%s:\n", label);
    }
    for (i = 0; i < SIZE; ++i) {
        printf("  [");
        for (j = 0; j < SIZE; ++j) {
            printf(" %8.4f", A[i][j]);
        }
        printf(" ]\n");
    }
}
