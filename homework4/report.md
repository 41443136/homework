# 41443136

作業四：稀疏矩陣環狀鏈結串列實作 (Sparse Matrix Linked-List System)

## 1. 解題說明 

## 題目需求 (Exercise 8 & Exercise 6)

依據課本 **Exercise 8** 與 **Exercise 6** 的要求，本作業需以鏈結串列實作一個完整的稀疏矩陣運算系統，包含以下 9 個核心函式：

* **(a)** `istream& operator>>(istream& is, Matrix& m)`：讀取矩陣維度與非零元素三元組並建立內部結構。
* **(b)** `ostream& operator<<(ostream& os, const Matrix& m)`：依照列遞增、同列行遞增輸出矩陣。
* **(c)** `Matrix::Matrix(const Matrix& a)`：複製建構子(深度複製)。
* **(d)** `const Matrix& Matrix::operator=(const Matrix& a)`：指派運算子（防範自我賦值並進行深層複製）。
* **(e)** `Matrix::~Matrix()`：解構子，釋放所有動態配置節點避免 Memory Leak。
* **(f)** `Matrix Matrix::operator+(const Matrix& b) const`：稀疏矩陣加法。
* **(g)** `Matrix Matrix::operator-(const Matrix& b) const`：稀疏矩陣減法。
* **(h)** `Matrix Matrix::operator*(const Matrix& b) const`：稀疏矩陣乘法。
* **(i)** `Matrix Matrix::Transpose() const`：稀疏矩陣轉置。

### 解題想法

本實作採用 **Exercise 6** 所描述之精簡雙重環狀鏈結串列結構：



```cpp
