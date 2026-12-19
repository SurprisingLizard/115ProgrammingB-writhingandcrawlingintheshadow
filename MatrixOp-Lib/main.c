#include "matrix_op.h"
#include <math.h>
#include <stdio.h>

#define EPS 1e-6

static int is_close(double a, double b) {
    return fabs(a - b) < EPS;
}

static int mat_equal(const double A[SIZE][SIZE], const double B[SIZE][SIZE]) {
    int i, j;
    for (i = 0; i < SIZE; ++i) {
        for (j = 0; j < SIZE; ++j) {
            if (!is_close(A[i][j], B[i][j])) {
                return 0;
            }
        }
    }
    return 1;
}

static void report_result(const char *name, int passed, int *pass_count, int *total_count) {
    (*total_count)++;
    if (passed) {
        (*pass_count)++;
        printf("[PASS] %s\n", name);
    } else {
        printf("[FAIL] %s\n", name);
    }
}

int main(void) {
    /* 非對稱且 Det(A) = -2 的 3x3 測試矩陣，可同時驗證轉置、負行列式與伴隨矩陣符號 */
    const double A[SIZE][SIZE] = {
        { 2.0, 1.0, 0.0 },
        { 1.0, 1.0, 2.0 },
        { 0.0, 1.0, 2.0 }
    };
    const double B[SIZE][SIZE] = {
        { 1.0, 3.0, 2.0 },
        { 0.0, 1.0, 4.0 },
        { 2.0, 0.0, 1.0 }
    };
    /* 奇異矩陣 (Det = 0)，用於測試不可逆防呆 */
    const double S[SIZE][SIZE] = {
        { 1.0, 2.0, 3.0 },
        { 4.0, 5.0, 6.0 },
        { 7.0, 8.0, 9.0 }
    };
    const double M2[2][2] = {
        { 4.0, 7.0 },
        { 2.0, 6.0 }
    };

    const double exp_add[SIZE][SIZE] = {
        { 3.0, 4.0, 2.0 },
        { 1.0, 2.0, 6.0 },
        { 2.0, 1.0, 3.0 }
    };
    const double exp_elem[SIZE][SIZE] = {
        { 2.0, 3.0, 0.0 },
        { 0.0, 1.0, 8.0 },
        { 0.0, 0.0, 2.0 }
    };
    const double exp_trans[SIZE][SIZE] = {
        { 2.0, 1.0, 0.0 },
        { 1.0, 1.0, 1.0 },
        { 0.0, 2.0, 2.0 }
    };
    const double exp_mul[SIZE][SIZE] = {
        { 2.0, 7.0, 8.0 },
        { 5.0, 4.0, 8.0 },
        { 4.0, 1.0, 6.0 }
    };
    const double exp_adj[SIZE][SIZE] = {
        {  0.0, -2.0,  2.0 },
        { -2.0,  4.0, -4.0 },
        {  1.0, -2.0,  1.0 }
    };
    const double exp_inv[SIZE][SIZE] = {
        {  0.0,  1.0, -1.0 },
        {  1.0, -2.0,  2.0 },
        { -0.5,  1.0, -0.5 }
    };

    double out[SIZE][SIZE];
    int pass_count = 0;
    int total_count = 0;
    int ok;

    printf("=== MatrixOp-Lib (3x3 Static C Library) Test Suite ===\n\n");

    /* 1. Addition */
    mat_add(A, B, out);
    report_result("Task 1: mat_add (A + B)", mat_equal(out, exp_add), &pass_count, &total_count);

    /* 2. Element-wise Multiplication */
    mat_elem_mul(A, B, out);
    report_result("Task 2: mat_elem_mul (A o B)", mat_equal(out, exp_elem), &pass_count, &total_count);

    /* 3. Transpose */
    mat_transpose(A, out);
    report_result("Task 3: mat_transpose (A^T)", mat_equal(out, exp_trans), &pass_count, &total_count);

    /* 4. Matrix Multiplication */
    mat_mul(A, B, out);
    report_result("Task 4: mat_mul (A * B)", mat_equal(out, exp_mul), &pass_count, &total_count);

    /* 5. Det(2x2) */
    report_result("Task 5: mat_det2x2 (expected 10.0)", is_close(mat_det2x2(M2), 10.0), &pass_count, &total_count);

    /* 6. Det(3x3) */
    report_result("Task 6: mat_det3x3 (expected -2.0)", is_close(mat_det3x3(A), -2.0), &pass_count, &total_count);

    /* 7. Adjoint(3x3) */
    mat_adj(A, out);
    report_result("Task 7: mat_adj (adj(A))", mat_equal(out, exp_adj), &pass_count, &total_count);

    /* 8. Inverse(3x3) */
    ok = mat_inv(A, out);
    report_result("Task 8: mat_inv (A^-1)", ok == 1 && mat_equal(out, exp_inv), &pass_count, &total_count);
    report_result("Task 8b: mat_inv singular matrix guard (return 0)", mat_inv(S, out) == 0, &pass_count, &total_count);

    /* 9. Pseudo Inverse(3x3) */
    ok = mat_pinv(A, out);
    report_result("Task 9: mat_pinv ((A^T * A)^-1 * A^T)", ok == 1 && mat_equal(out, exp_inv), &pass_count, &total_count);
    report_result("Task 9b: mat_pinv singular matrix guard (return 0)", mat_pinv(S, out) == 0, &pass_count, &total_count);

    printf("\nSummary: %d / %d tests passed.\n", pass_count, total_count);
    return (pass_count == total_count) ? 0 : 1;
}
