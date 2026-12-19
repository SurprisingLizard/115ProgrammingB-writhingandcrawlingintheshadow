# MatrixOp-Lib（Week 9：3x3 靜態記憶體純 C 矩陣函式庫）

本資料夾對應 Week 9 模組化程式設計與 Git 協作練習，以純 C（Static Memory、`SIZE = 3`）實作 3x3 矩陣運算函式庫，並依模組相依順序進行分支開發與合併。

## 專案規格與限制

- **語言標準**：純 C（C11，不可使用 C++ 語法或 STL）
- **記憶體限制**：固定 3x3 維度（`#define SIZE 3`），使用靜態陣列（`double[SIZE][SIZE]`），不使用 `malloc`
- **介面鎖定**：共用宣告位於 `matrix_op.h`，實作位於 `matrix_op.c`，測試程式位於 `main.c`

## 模組相依流程（依課程投影片 Git Workflow）

```text
[基底分支 week9-matrix-op]
  ├── feat/matrix-add        ──> Addition (任務 1) ───────────────┐
  ├── feat/matrix-elem-mul   ──> Element-wise Mult (任務 2) ──────┤
  ├── feat/matrix-transpose  ──> Transpose (任務 3) ──────────────┤
  ├── feat/matrix-mul        ──> Matrix Mult (任務 4) ────────────┼──> 合併回 week9-matrix-op
  └── feat/matrix-inverse    ──> Det(2x2) -> Det(3x3)             │        │
                                  -> Adj(3x3) -> Inv(3x3) (任務 5~8)┘        v
                                                                  feat/matrix-pinv
                                                                  ──> PInv(3x3) (任務 9)
                                                                           │
                                                                           v
                                                                  合併回 week9-matrix-op
```

## 數學公式對照

1. **Addition**：(A + B)[i][j] = A[i][j] + B[i][j]
2. **Element-wise Multiplication**：(A o B)[i][j] = A[i][j] * B[i][j]
3. **Transpose**：(A^T)[i][j] = A[j][i]
4. **Matrix Multiplication**：(A * B)[i][j] = sum_k (A[i][k] * B[k][j])
5. **Det(2x2)**：|M| = m00 * m11 - m01 * m10
6. **Det(3x3)**：|A| = a11*a22*a33 + a12*a23*a31 + a13*a21*a32 - a13*a22*a31 - a11*a23*a32 - a12*a21*a33
7. **Adjoint(3x3)**：adj(A) = (Cofactor(A))^T，其中 C[i][j] = (-1)^(i+j) * M_ij
8. **Inverse(3x3)**：A^(-1) = (1 / Det(A)) * adj(A)（若 |Det(A)| < 1e-9 回傳 0）
9. **Pseudo Inverse(3x3)**：A^+ = (A^T * A)^(-1) * A^T（若 A^T * A 不可逆回傳 0）

## 本機編譯與測試

### 方式一：執行測試腳本（Windows）
於本資料夾雙擊或於專案根目錄終端機執行：
```powershell
.\MatrixOp-Lib\run_test.bat
```

### 方式二：手動使用 `gcc` 編譯（於專案根目錄）
```powershell
C:\Users\User\AppData\Local\C++\ucrt64\bin\gcc.exe -std=c11 -Wall -Wextra MatrixOp-Lib/main.c MatrixOp-Lib/matrix_op.c -o MatrixOp-Lib/matrix_test.exe -lm
.\MatrixOp-Lib\matrix_test.exe
```

## Git 協作規則

1. 請一律從 **`week9-matrix-op`** 分支切出個人功能分支（切勿直接提交至 `main`）。
2. 完成負責任務並確認 `main.c` 對應測項顯示 `[PASS]` 且編譯無警告後，再發送 Pull Request 合併回 `week9-matrix-op`。
3. 任務 9（`mat_pinv`）須待 `Transpose`、`Matrix Mult` 與 `Inv(3x3)` 均合併完成後，再從最新 `week9-matrix-op` 切出分支實作。
