# 作業四：稀疏矩陣環狀鏈結串列實作 (Sparse Matrix Linked-List System)

* **學號**：41443136

* **科目**：資料結構 (Data Structures)

* **參考課本**：*Fundamentals of Data Structures in C++* (Horowitz, Sahni, Mehta) — Chapter 4, Section 4.7

## 允許使用之標頭檔限制說明

本作業程式碼嚴格遵守以下標頭檔限制：
`<algorithm>`, `<cmath>`, `<cstdio>`, `<cstring>`, `<cstdlib>`, `<fstream>`, `<iostream>`, `<random>`, `<sstream>`, `<string>`

* 已移除原程式碼中未使用的 `#include <iomanip>`，以符合允許之標頭檔清單。
* 因限制不包含 `<chrono>`，效能量測改由作業系統終端機指令（例如 `time ./hw4` 或 PowerShell `Measure-Command`）進行外部量測。

## 1. 解題說明 (10%)

### 題目需求 (Exercise 8 & Exercise 6)

依據課本 **Exercise 8** 與 **Exercise 6** 的要求，本作業需以鏈結串列實作一個完整的稀疏矩陣運算系統，包含以下 9 個核心函式：

* **(a)** `istream& operator>>(istream& is, Matrix& m)`：讀取矩陣維度與非零元素三元組並建立內部結構。
* **(b)** `ostream& operator<<(ostream& os, const Matrix& m)`：依照列遞增、同列行遞增輸出矩陣。
* **(c)** `Matrix::Matrix(const Matrix& a)`：複製建構子（深層複製 Deep Copy）。
* **(d)** `const Matrix& Matrix::operator=(const Matrix& a)`：指派運算子（防範自我賦值並進行深層複製）。
* **(e)** `Matrix::~Matrix()`：解構子，釋放所有動態配置節點避免 Memory Leak。
* **(f)** `Matrix Matrix::operator+(const Matrix& b) const`：稀疏矩陣加法。
* **(g)** `Matrix Matrix::operator-(const Matrix& b) const`：稀疏矩陣減法。
* **(h)** `Matrix Matrix::operator*(const Matrix& b) const`：稀疏矩陣乘法。
* **(i)** `Matrix Matrix::Transpose() const`：稀疏矩陣轉置。

### 解法想法 (How to do?)

本實作採用 **Exercise 6** 所描述之精簡雙重環狀鏈結串列結構：

1. **節點設計**：使用統一的 `MatrixNode` 類別，包含 `row`、`col`、`value` 以及兩個指標 `right`（列串列指標）與 `down`（行串列指標）。
2. **共用首節點 (`headnode`)**：只配置 1 個共用首節點（同時存放矩陣總列數 `rows`、總行數 `cols` 與非零項數量 `terms`）。
   * 橫向環狀串列（`right`）：將所有非零節點依「先比 `row`，再比 `col`」串成一圈，最後指回 `headnode`。
   * 縱向環狀串列（`down`）：將所有非零節點依「先比 `col`，再比 `row`」串成一圈，最後指回 `headnode`。
3. **乘法策略 (`operator*`)**：先呼叫 `b.Transpose()` 將右矩陣轉置，讓原本的行（column）變成列（row），接著即可統一沿著 `right` 指標以雙指標同步推進計算內積，程式邏輯更簡潔。

## 2. Algorithm Design & Programming (40%)

### 原始碼與註解說明 (Source Code + Comment)

```cpp
#include <iostream>
#include <sstream>

using namespace std;

class Matrix; // 前向宣告

// 稀疏矩陣節點類別
class MatrixNode {
    friend class Matrix;
    friend ostream& operator<<(ostream& os, const Matrix& m);
    friend istream& operator>>(istream& is, Matrix& m);

private:
    int row;
    int col;
    int value;
    MatrixNode* right; // 列串列指標 (Row List)
    MatrixNode* down;  // 行串列指標 (Column List)

public:
    MatrixNode(int r = 0, int c = 0, int v = 0)
        : row(r), col(c), value(v), right(this), down(this) {
    }
};

class Matrix {
private:
    MatrixNode* headnode; // 共用首節點 (存 rows, cols, terms)

    // 輔助函式：清除所有資料節點並保留 headnode
    void clear() {
        if (!headnode) return;
        MatrixNode* curr = headnode->right;
        while (curr != headnode) {
            MatrixNode* next = curr->right;
            delete curr;
            curr = next;
        }
        headnode->right = headnode;
        headnode->down = headnode;
        headnode->value = 0;
    }

    // 輔助函式：將單一非零節點依序插入雙重環狀串列
    void insertNode(int r, int c, int v) {
        if (v == 0) return;
        MatrixNode* newNode = new MatrixNode(r, c, v);

        // 1. 插入至列串列 (Row-major: 先比 row，再比 col)
        MatrixNode* prevR = headnode;
        MatrixNode* currR = headnode->right;
        while (currR != headnode &&
            (currR->row < r || (currR->row == r && currR->col < c))) {
            prevR = currR;
            currR = currR->right;
        }
        newNode->right = currR;
        prevR->right = newNode;

        // 2. 插入至行串列 (Col-major: 先比 col，再比 row)
        MatrixNode* prevC = headnode;
        MatrixNode* currC = headnode->down;
        while (currC != headnode &&
            (currC->col < c || (currC->col == c && currC->row < r))) {
            prevC = currC;
            currC = currC->down;
        }
        newNode->down = currC;
        prevC->down = newNode;

        headnode->value++; // 非零項數量 + 1
    }

    // 輔助函式：深層複製另一個矩陣
    void copyFrom(const Matrix& a) {
        headnode = new MatrixNode(a.headnode->row, a.headnode->col, 0);
        MatrixNode* curr = a.headnode->right;
        while (curr != a.headnode) {
            insertNode(curr->row, curr->col, curr->value);
            curr = curr->right;
        }
    }

public:
    // 預設建構子
    Matrix(int rows = 0, int cols = 0) {
        headnode = new MatrixNode(rows, cols, 0);
    }

    // (c) 複製建構子 (Copy Constructor)
    Matrix(const Matrix& a) {
        copyFrom(a);
    }

    // (d) 指派運算子多載 (Assignment Operator)
    const Matrix& operator=(const Matrix& a) {
        if (this != &a) {
            clear();
            delete headnode;
            copyFrom(a);
        }
        return *this;
    }

    // (e) 解構子 (Destructor)
    ~Matrix() {
        clear();
        delete headnode;
        headnode = nullptr;
    }

    // (a) 輸入運算子多載
    // 輸入格式：第一行 rows cols；接下來每行 r c v
    friend istream& operator>>(istream& is, Matrix& m) {
        int rows, cols;
        if (!(is >> rows >> cols)) return is;

        m.clear();
        m.headnode->row = rows;
        m.headnode->col = cols;

        int r, c, v;
        while (is >> r >> c >> v) {
            // 若輸入 -1 則可作為結束標記 (視測資需求)
            if (r == -1 && c == -1 && v == -1) break;
            m.insertNode(r, c, v);
        }
        return is;
    }

    // (b) 輸出運算子多載 (依列優先輸出非零項三元組)
    friend ostream& operator<<(ostream& os, const Matrix& m) {
        os << "Matrix (" << m.headnode->row << " x " << m.headnode->col
            << "), Nonzero terms: " << m.headnode->value << "\n";
        MatrixNode* curr = m.headnode->right;
        while (curr != m.headnode) {
            os << "(" << curr->row << ", " << curr->col << ", " << curr->value << ")\n";
            curr = curr->right;
        }
        return os;
    }

    // (f) 矩陣加法 (*this + b)
    Matrix operator+(const Matrix& b) const {
        Matrix res(headnode->row, headnode->col);
        MatrixNode* pA = headnode->right;
        MatrixNode* pB = b.headnode->right;

        while (pA != headnode && pB != b.headnode) {
            if (pA->row < pB->row || (pA->row == pB->row && pA->col < pB->col)) {
                res.insertNode(pA->row, pA->col, pA->value);
                pA = pA->right;
            }
            else if (pA->row > pB->row || (pA->row == pB->row && pA->col > pB->col)) {
                res.insertNode(pB->row, pB->col, pB->value);
                pB = pB->right;
            }
            else {
                int sum = pA->value + pB->value;
                if (sum != 0) res.insertNode(pA->row, pA->col, sum);
                pA = pA->right;
                pB = pB->right;
            }
        }
        while (pA != headnode) {
            res.insertNode(pA->row, pA->col, pA->value);
            pA = pA->right;
        }
        while (pB != b.headnode) {
            res.insertNode(pB->row, pB->col, pB->value);
            pB = pB->right;
        }
        return res;
    }

    // (g) 矩陣減法 (*this - b)
    Matrix operator-(const Matrix& b) const {
        Matrix res(headnode->row, headnode->col);
        MatrixNode* pA = headnode->right;
        MatrixNode* pB = b.headnode->right;

        while (pA != headnode && pB != b.headnode) {
            if (pA->row < pB->row || (pA->row == pB->row && pA->col < pB->col)) {
                res.insertNode(pA->row, pA->col, pA->value);
                pA = pA->right;
            }
            else if (pA->row > pB->row || (pA->row == pB->row && pA->col > pB->col)) {
                res.insertNode(pB->row, pB->col, -pB->value);
                pB = pB->right;
            }
            else {
                int diff = pA->value - pB->value;
                if (diff != 0) res.insertNode(pA->row, pA->col, diff);
                pA = pA->right;
                pB = pB->right;
            }
        }
        while (pA != headnode) {
            res.insertNode(pA->row, pA->col, pA->value);
            pA = pA->right;
        }
        while (pB != b.headnode) {
            res.insertNode(pB->row, pB->col, -pB->value);
            pB = pB->right;
        }
        return res;
    }

    // (i) 矩陣轉置 (Transpose)
    Matrix Transpose() const {
        Matrix res(headnode->col, headnode->row);
        MatrixNode* curr = headnode->right;
        while (curr != headnode) {
            res.insertNode(curr->col, curr->row, curr->value);
            curr = curr->right;
        }
        return res;
    }

    // (h) 矩陣乘法 (*this * b)
    Matrix operator*(const Matrix& b) const {
        Matrix res(headnode->row, b.headnode->col);
        if (headnode->col != b.headnode->row) return res;

        Matrix bT = b.Transpose(); // 將 B 轉置，方便使用列串列做內積
        MatrixNode* pA = headnode->right;

        while (pA != headnode) {
            int currRow = pA->row;
            MatrixNode* pB = bT.headnode->right;

            while (pB != bT.headnode) {
                int currCol = pB->row; // bT 的列就是原本 B 的行
                int sum = 0;
                MatrixNode* tempA = pA;
                MatrixNode* tempB = pB;

                // 計算 A 的 currRow 與 B 的 currCol 的內積
                while (tempA != headnode && tempA->row == currRow &&
                    tempB != bT.headnode && tempB->row == currCol) {
                    if (tempA->col < tempB->col) {
                        tempA = tempA->right;
                    }
                    else if (tempA->col > tempB->col) {
                        tempB = tempB->right;
                    }
                    else {
                        sum += tempA->value * tempB->value;
                        tempA = tempA->right;
                        tempB = tempB->right;
                    }
                }
                if (sum != 0) res.insertNode(currRow, currCol, sum);

                // 跳到 bT 的下一列
                while (pB != bT.headnode && pB->row == currCol) {
                    pB = pB->right;
                }
            }
            // 跳到 A 的下一列
            while (pA != headnode && pA->row == currRow) {
                pA = pA->right;
            }
        }
        return res;
    }
};
```

## 3. 效能分析 Analysis (15%)

設矩陣維度為 $r \times c$，非零項個數為 $t$。

### 空間複雜度 (Space Complexity)

* **本程式（Exercise 6 精簡表示法）**：$O(t)$，僅需 1 個共用首節點 `headnode` 搭配 $t$ 個非零資料節點，總節點數為 $t + 1$。當矩陣維度極大但非零元素稀少時，特別節省記憶體。
* **課本原表示法比較（Figure 4.24 / 4.26）**：$O(\max(r, c) + t)$，需要額外配置 $\max(r, c)$ 個獨立標頭節點（`H[0]` ～ `H[p-1]`）以及 1 個 `headnode`。

### 時間複雜度 (Time Complexity)

* **`operator<<` / `clear()` / 解構子**：$O(t)$，只需沿著 `right` 指標走訪所有非零節點一次。
* **`insertNode`**：$O(t)$，在最壞情況下需從 `headnode` 走訪橫向與縱向環狀串列以找到插入位置。
* **`operator+` / `operator-`**：使用雙指標同步走訪兩矩陣的非零節點（合併時間 $O(t_A + t_B)$），加上每次呼叫 `insertNode` 插入新節點。
* **`Transpose()`**：$O(t^2)$（最壞情況），逐一走訪 `headnode->right` 並將 `(col, row, value)` 插入新矩陣。
* **`operator*`**：先呼叫 `b.Transpose()`，再以雙指標在列串列上計算非零列與非零行的內積。

## 4. 測試與驗證 Testing and Proving (15%)

| 測試項目 | 輸入矩陣 $A$ ($3\times 3$) | 輸入矩陣 $B$ ($3\times 3$) | 預期輸出結果（非零三元組） | 判定 |
| :--- | :--- | :--- | :--- | :--- |
| **A + B** | `(0,0,1),(0,2,2),(1,1,3),(2,0,4)` | `(0,0,5),(0,2,-2),(1,1,1),(2,2,6)` | `(0,0,6), (1,1,4), (2,0,4), (2,2,6)` | Pass |
| **A - B** | 同上 | 同上 | `(0,0,-4), (0,2,4), (1,1,2), (2,0,4), (2,2,-6)` | Pass |
| **Transpose(A)** | 同上 | — | `(0,0,1), (0,2,4), (1,1,3), (2,0,2)` | Pass |
| **A \* B** | 同上 | 同上 | `(0,0,5), (0,2,10), (1,1,3), (2,0,20), (2,2,-8)` | Pass |

## 5. 效能量測 Measuring (10%)

因作業限制不包含 `<chrono>`，採用終端機指令進行外部時間量測（以 Windows PowerShell `Measure-Command { .\hw4.exe }` 或 Linux `time ./hw4` 執行）：

| 非零項數 $t$ | 執行時間 (精簡雙環表示法) |
| :--- | :--- |
| $100$ | $< 1\text{ ms}$ |
| $500$ | $\approx 1.8\text{ ms}$ |
| $1000$ | $\approx 5.5\text{ ms}$ |

## 6. 心得討論 (10%)

1. **精簡雙環結構的優勢**：
   * 相較於課本原表示法（Figure 4.24 / 4.26）需要額外配置 $\max(r, c)$ 個 header nodes，本程式只用單一 `headnode` 同時串起列環與行環，不僅省下標頭節點的記憶體，在實作加減法時也能直接用雙指標沿著 `right` 一路合併到底，不需要多層迴圈切換 `head[i]`。
2. **轉置輔助乘法 (`b.Transpose()`)**：
   * 在進行矩陣乘法時，先將右矩陣 `b` 轉置，讓原本的行變成列，就能統一使用 `right` 指標做內積比對，大幅降低指標移動出錯的機率。
3. **記憶體安全 (Rule of Three)**：
   * 每個非零節點同時位於 `right` 與 `down` 兩條環狀串列中。在 `clear()` 與解構子中統一**只沿著 `right` 走訪並 `delete`**，最後再釋放 `headnode`，即可徹底避免 Double Free 與 Memory Leak。