#ifndef MATRIX_OP_H
#define MATRIX_OP_H

#define SIZE 3

/* ==========================================
 * Basic Operations (基礎運算)
 * ========================================== */

/**
 * [任務 1] 矩陣加法: out = A + B
 */
void mat_add(const double A[SIZE][SIZE], const double B[SIZE][SIZE], double out[SIZE][SIZE]);

/**
 * [任務 2] 元素乘法 (Hadamard / Element-wise): out = A o B
 */
void mat_elem_mul(const double A[SIZE][SIZE], const double B[SIZE][SIZE], double out[SIZE][SIZE]);

/**
 * [任務 3] 矩陣轉置: out = A^T
 */
void mat_transpose(const double A[SIZE][SIZE], double out[SIZE][SIZE]);

/* ==========================================
 * Linear Operations (線性運算)
 * ========================================== */

/**
 * [任務 4] 矩陣乘法: out = A * B
 */
void mat_mul(const double A[SIZE][SIZE], const double B[SIZE][SIZE], double out[SIZE][SIZE]);

/* ==========================================
 * Advanced Operations (進階運算)
 * ========================================== */

/**
 * [任務 5] 2x2 行列式: Det(M) = m00*m11 - m01*m10
 */
double mat_det2x2(const double M[2][2]);

/**
 * [任務 6] 3x3 行列式: Det(A)
 * 建議可依公式展開或呼叫 mat_det2x2 計算
 */
double mat_det3x3(const double A[SIZE][SIZE]);

/**
 * [任務 7] 3x3 伴隨矩陣: out = adj(A) = (Cofactor(A))^T
 * 建議搭配 mat_det2x2 計算各餘因子並完成轉置
 */
void mat_adj(const double A[SIZE][SIZE], double out[SIZE][SIZE]);

/* ==========================================
 * Inverse Operations (反矩陣與偽反矩陣)
 * ========================================== */

/**
 * [任務 8] 3x3 反矩陣: out = (1 / Det(A)) * adj(A)
 * @return 若 |Det(A)| < 1e-9 (不可逆) 回傳 0；成功計算回傳 1
 */
int mat_inv(const double A[SIZE][SIZE], double out[SIZE][SIZE]);

/**
 * [任務 9] 3x3 偽反矩陣 (Pseudo Inverse): out = (A^T * A)^(-1) * A^T
 * 需待 Transpose、Matrix Mult、Inv(3x3) 合併後整合實作
 * @return 若 A^T * A 不可逆回傳 0；成功計算回傳 1
 */
int mat_pinv(const double A[SIZE][SIZE], double out[SIZE][SIZE]);

/* ==========================================
 * Utility (輔助輸出)
 * ========================================== */

/**
 * 印出 3x3 矩陣內容 (已實作，供除錯與測試使用)
 */
void mat_print(const char *label, const double A[SIZE][SIZE]);

#endif /* MATRIX_OP_H */
