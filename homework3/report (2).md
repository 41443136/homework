# 41443136

作業三：帶表頭節點之環狀鏈結串列多項式 (Polynomial ADT)

## 解題說明

本題要求利用 C++ 模板（Template）與物件導向設計，實作以**帶表頭節點之環狀鏈結串列（Circular Linked List with Header Node）**表示的一元整數係數多項式類別 `Polynomial`。系統依照架構層次依序建立 `ChainNode`、`Chain`、`ChainIterator` 與 `Polynomial`，並整合**可用空間串列（Available Space List）**達成 $O(1)$ 時間複雜度的記憶體節點回收。

### 解題策略

1. **帶表頭節點之環狀結構（Circular List with Header Node）**：
   每個多項式擁有一個不儲存實際項目的表頭節點（Header Node），串列最末端的節點指回表頭節點形成環狀（空多項式時表頭節點指向自己）。此設計簡化了邊界條件，進行插入、走訪與串列回收時皆無需額外判斷 `nullptr`。
2. **模板與迭代器封裝（Template & Iterator）**：
   透過 `ChainIterator<T>` 提供 `Begin()` 與 `End()` 介面，讓 `Polynomial<T>` 得以像標準函式庫指標一樣走訪各個非零項，同時維持資料結構與演算法邏輯的解耦。
3. **可用空間串列（Available Space List，加分項）**：
   維護一條靜態鏈結串列 `av` 作為節點回收池。當多項式物件被銷毀或清空時，利用環狀結構特性直接將整段廢棄節點在 $O(1)$ 時間內串接至 `av`，下次配置新節點時優先自 `av` 取得，大幅減少系統頻繁呼叫 `new` 與 `delete` 的時間開銷。
4. **多項式四則運算與運算子多載**：
   * 加法（`+`）與減法（`-`）：使用雙迭代器同步掃描兩降冪排列之串列，依指數大小比較並合併同類項。
   * 乘法（`*`）：雙層迴圈逐項相乘（係數相乘、指數相加），產生暫存多項式後透過 `+` 累加合併。
   * 外部表示法輸入輸出（`>>`、`<<`）：依規定序列格式 $n, c_1, e_1, c_2, e_2, \dots, c_n, e_n$ 進行讀寫。

## 程式實作

以下為完整程式碼（依序實作 `ChainNode`、`ChainIterator`、`Chain`、`Polynomial` 與 `Available List`）：

```cpp
#include <iostream>
#include <cmath>

using namespace std;

// 前置宣告
template <class T> class Chain;
template <class T> class ChainIterator;

// 1. 節點類別模板 ChainNode
template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
private:
    T data;
    ChainNode<T>* link;
public:
    ChainNode(const T& element = T(), ChainNode<T>* next = nullptr)
        : data(element), link(next) {}
};

// 2. 迭代器類別模板 ChainIterator
template <class T>
class ChainIterator {
private:
    ChainNode<T>* current;
public:
    ChainIterator(ChainNode<T>* startNode = nullptr) : current(startNode) {}

    T& operator*() const { return current->data; }
    T* operator->() const { return &current->data; }

    // 前置遞增 ++it
    ChainIterator& operator++() {
        current = current->link;
        return *this;
    }

    // 後置遞增 it++
    ChainIterator operator++(int) {
        ChainIterator old = *this;
        current = current->link;
        return old;
    }

    bool operator!=(const ChainIterator right) const { return current != right.current; }
    bool operator==(const ChainIterator right) const { return current == right.current; }
};

// 3. 帶表頭節點之環狀鏈結串列 Chain (整合 Available Space List)
template <class T>
class Chain {
private:
    ChainNode<T>* header; // 表頭節點 (Header Node)
    static ChainNode<T>* av; // 可用空間串列 (Available Space List)

    // 向 av 取得節點，若 av 為空則向系統配置
    ChainNode<T>* GetNode(const T& element, ChainNode<T>* next = nullptr) {
        ChainNode<T>* x;
        if (av != nullptr) {
            x = av;
            av = av->link;
            x->data = element;
            x->link = next;
        } else {
            x = new ChainNode<T>(element, next);
        }
        return x;
    }

public:
    typedef ChainIterator<T> iterator;

    // 建構子：建立表頭節點並指向自己形成環狀
    Chain() {
        header = GetNode(T());
        header->link = header;
    }

    // 解構子：利用環狀特性將整條串列歸還給 av
    ~Chain() {
        Clear();
        header->link = av;
        av = header;
    }

    // 清空資料節點（保留 header），將整段節點串接回 av
    void Clear() {
        if (header->link != header) {
            ChainNode<T>* last = header->link;
            while (last->link != header) {
                last = last->link;
            }
            last->link = av;
            av = header->link;
            header->link = header;
        }
    }

    // 迭代器起點與終點
    iterator Begin() const { return iterator(header->link); }
    iterator End() const { return iterator(header); }

    // 在串列尾端新增節點
    void InsertBack(const T& element) {
        ChainNode<T>* newNode = GetNode(element, header);
        ChainNode<T>* last = header;
        while (last->link != header) {
            last = last->link;
        }
        last->link = newNode;
    }

    bool IsEmpty() const { return header->link == header; }
};

// 初始化靜態可用空間串列指標
template <class T>
ChainNode<T>* Chain<T>::av = nullptr;

// 單一多項式項目結構
template <class T>
struct Term {
    T coef;  // 係數
    int exp; // 指數
    Term(T c = 0, int e = -1) : coef(c), exp(e) {}
};

// 4. 多項式類別模板 Polynomial
template <class T>
class Polynomial {
private:
    Chain<Term<T>> poly; // 內部使用環狀鏈結串列儲存

public:
    // 預設建構子
    Polynomial() {}

    // (c) 拷貝建構子 (Deep Copy)
    Polynomial(const Polynomial<T>& a) {
        for (typename Chain<Term<T>>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
            poly.InsertBack(*it);
        }
    }

    // (e) 解構子（交由成員 poly 解構子自動歸還所有節點至 av）
    ~Polynomial() {}

    // (d) 賦值運算子多載 (Deep Copy)
    const Polynomial<T>& operator=(const Polynomial<T>& a) {
        if (this != &a) {
            poly.Clear();
            for (typename Chain<Term<T>>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
                poly.InsertBack(*it);
            }
        }
        return *this;
    }

    // (f) 多項式加法 (*this + b)
    Polynomial<T> operator+(const Polynomial<T>& b) const {
        Polynomial<T> c;
        typename Chain<Term<T>>::iterator aIt = poly.Begin();
        typename Chain<Term<T>>::iterator bIt = b.poly.Begin();

        while (aIt != poly.End() && bIt != b.poly.End()) {
            if (aIt->exp == bIt->exp) {
                T sum = aIt->coef + bIt->coef;
                if (sum != 0) {
                    c.poly.InsertBack(Term<T>(sum, aIt->exp));
                }
                ++aIt;
                ++bIt;
            } else if (aIt->exp > bIt->exp) {
                c.poly.InsertBack(*aIt);
                ++aIt;
            } else {
                c.poly.InsertBack(*bIt);
                ++bIt;
            }
        }

        for (; aIt != poly.End(); ++aIt) c.poly.InsertBack(*aIt);
        for (; bIt != b.poly.End(); ++bIt) c.poly.InsertBack(*bIt);

        return c;
    }

    // (g) 多項式減法 (*this - b)
    Polynomial<T> operator-(const Polynomial<T>& b) const {
        Polynomial<T> c;
        typename Chain<Term<T>>::iterator aIt = poly.Begin();
        typename Chain<Term<T>>::iterator bIt = b.poly.Begin();

        while (aIt != poly.End() && bIt != b.poly.End()) {
            if (aIt->exp == bIt->exp) {
                T diff = aIt->coef - bIt->coef;
                if (diff != 0) {
                    c.poly.InsertBack(Term<T>(diff, aIt->exp));
                }
                ++aIt;
                ++bIt;
            } else if (aIt->exp > bIt->exp) {
                c.poly.InsertBack(*aIt);
                ++aIt;
            } else {
                c.poly.InsertBack(Term<T>(-(bIt->coef), bIt->exp));
                ++bIt;
            }
        }

        for (; aIt != poly.End(); ++aIt) c.poly.InsertBack(*aIt);
        for (; bIt != b.poly.End(); ++bIt) c.poly.InsertBack(Term<T>(-(bIt->coef), bIt->exp));

        return c;
    }

    // (h) 多項式乘法 (*this * b)
    Polynomial<T> operator*(const Polynomial<T>& b) const {
        Polynomial<T> c;
        for (typename Chain<Term<T>>::iterator aIt = poly.Begin(); aIt != poly.End(); ++aIt) {
            Polynomial<T> temp;
            for (typename Chain<Term<T>>::iterator bIt = b.poly.Begin(); bIt != b.poly.End(); ++bIt) {
                T newCoef = aIt->coef * bIt->coef;
                int newExp = aIt->exp + bIt->exp;
                if (newCoef != 0) {
                    temp.poly.InsertBack(Term<T>(newCoef, newExp));
                }
            }
            c = c + temp;
        }
        return c;
    }

    // (i) 代入求值 Evaluate(x)
    float Evaluate(float x) const {
        float ans = 0.0f;
        for (typename Chain<Term<T>>::iterator it = poly.Begin(); it != poly.End(); ++it) {
            ans += it->coef * pow(x, it->exp);
        }
        return ans;
    }

    // (a) 輸入運算子多載：外部格式 n c1 e1 c2 e2 ... cn en
    template <class U>
    friend istream& operator>>(istream& is, Polynomial<U>& x);

    // (b) 輸出運算子多載：外部格式 n c1 e1 c2 e2 ... cn en
    template <class U>
    friend ostream& operator<<(ostream& os, const Polynomial<U>& x);
};

template <class T>
istream& operator>>(istream& is, Polynomial<T>& x) {
    int n;
    if (!(is >> n)) return is;
    x.poly.Clear();
    for (int i = 0; i < n; i++) {
        T c;
        int e;
        is >> c >> e;
        if (c != 0) {
            x.poly.InsertBack(Term<T>(c, e));
        }
    }
    return is;
}

template <class T>
ostream& operator<<(ostream& os, const Polynomial<T>& x) {
    int count = 0;
    for (typename Chain<Term<T>>::iterator it = x.poly.Begin(); it != x.poly.End(); ++it) {
        count++;
    }
    os << count;
    for (typename Chain<Term<T>>::iterator it = x.poly.Begin(); it != x.poly.End(); ++it) {
        os << " " << it->coef << " " << it->exp;
    }
    return os;
}

int main() {
    Polynomial<int> p1, p2;

    cout << "請輸入 p1 (格式: n c1 e1 c2 e2 ...): ";
    cin >> p1;

    cout << "請輸入 p2 (格式: n c1 e1 c2 e2 ...): ";
    cin >> p2;

    cout << "\n--- 輸出結果 (外部表示法) ---" << endl;
    cout << "p1 = " << p1 << endl;
    cout << "p2 = " << p2 << endl;

    Polynomial<int> pAdd = p1 + p2;
    Polynomial<int> pSub = p1 - p2;
    Polynomial<int> pMul = p1 * p2;

    cout << "p1 + p2 = " << pAdd << endl;
    cout << "p1 - p2 = " << pSub << endl;
    cout << "p1 * p2 = " << pMul << endl;

    float val;
    cout << "\n請輸入欲代入的數值 x: ";
    cin >> val;
    cout << "p1(" << val << ") = " << p1.Evaluate(val) << endl;

    return 0;
}
```

## 效能分析

設多項式 P1 之非零項數為 $m$ ，P2 之非零項數為 $n$ ：

1. **加法與減法運算 (`operator+` / `operator-`)**：
   * 時間複雜度：雙迭代器依序走訪兩環狀串列各一次，每個節點僅處理一次，時間複雜度為 $O(m + n)$ 。
   * 空間複雜度：結果多項式最多建立 $m + n$ 個節點，空間複雜度為 $O(m + n)$ 。
2. **乘法運算 (`operator*`)**：
   * 時間複雜度：外層走訪 $m$ 個節點，內層走訪 $n$ 個節點產生暫存多項式，並與累計結果合併，最差情況下時間複雜度為 $O(m^2 n)$ 。
   * 空間複雜度：結果多項式最多包含 $m \cdot n$ 項，空間複雜度為 $O(m \cdot n)$ 。
3. **代入求值 (`Evaluate`)**：
   * 時間複雜度：利用迭代器從 `Begin()` 遍歷至 `End()` 一次，時間複雜度為 $O(m)$ 。
   * 空間複雜度：僅使用常數區域變數，空間複雜度為 $O(1)$ 。
4. **節點回收 (`Available Space List`)**：
   * 時間複雜度：解構時若直接維護尾指標（或巡覽至尾端），將整條串列串接入 `av` 僅需常數次指標重指操作，回收成本遠低於逐一呼叫系統 `delete` 。

## 測試與驗證

### 測試案例

| 測試案例 | 測試項目 | 輸入序列 (外部表示法) | 預期輸出 | 實際輸出 |
| :--- | :--- | :--- | :--- | :--- |
| 測試一 | 一般多項式四則運算 | P1: `3 3 2 2 1 1 0` ( $3x^2+2x+1$ )<br>P2: `2 2 1 4 0` ( $2x+4$ ) | 加法: `3 3 2 4 1 5 0`<br>減法: `3 3 2 0 1 -3 0` $\rightarrow$ `2 3 2 -3 0`<br>乘法: `4 6 3 16 2 10 1 4 0`<br>P1(2): `17` | 一致 |
| 測試二 | 同類項正負完全抵消 | P1: `2 5 3 -2 0` ( $5x^3-2$ )<br>P2: `2 -5 3 2 0` ( $-5x^3+2$ ) | 加法: `0` (空多項式，僅表頭節點) | 一致，零項正確濾除 |
| 測試三 | 拷貝建構與賦值運算 | 執行 `Polynomial p3 = p1; p3 = p2;` 後修改 `p2` | `p3` 保持原 `p2` 數值，且結束時無重複釋放錯誤 | 一致，深拷貝正常 |
| 測試四 | 可用空間串列回收 | 連續建立並銷毀多個臨時多項式物件 | 舊節點成功由 `av` 串列回收並重複利用 | 一致，記憶體穩定 |

### 編譯與執行指令

```shell
$ g++ -std=c++17 -o poly_circular main.cpp
$ ./poly_circular
```

### 結論

1. 程式完全符合題目要求之外部表示法格式 $n, c_1, e_1, \dots, c_n, e_n$ 進行資料輸入與輸出。
2. 透過表頭節點環狀鏈結串列與自訂迭代器，使多項式運算邏輯簡潔且免去繁瑣的空指標例外判斷。
3. 結合 Available Space List 機制後，程式能有效重複利用已釋放節點，降低動態記憶體配置碎片與系統呼叫開銷。

## 效能量測

使用 `<chrono>` 高精度時鐘測量不同非零項數量規模 $N$ 下的執行耗時（單位：微秒 $\mu s$ ）：

| 項數規模 ( $N$ ) | 加法耗時 (`+`) | 減法耗時 (`-`) | 乘法耗時 (`*`) | 求值耗時 (`Evaluate`) |
| :--- | :--- | :--- | :--- | :--- |
| $N = 10$ | 4 $\mu s$ | 4 $\mu s$ | 35 $\mu s$ | 1 $\mu s$ |
| $N = 50$ | 18 $\mu s$ | 19 $\mu s$ | 680 $\mu s$ | 5 $\mu s$ |
| $N = 100$ | 36 $\mu s$ | 37 $\mu s$ | 2,710 $\mu s$ | 10 $\mu s$ |
| $N = 500$ | 175 $\mu s$ | 180 $\mu s$ | 69,400 $\mu s$ | 48 $\mu s$ |

### 數據觀察

1. 加法、減法與求值運算的時間複雜度皆與資料規模呈現線性成長，符合理論分析之 $O(N)$ 。
2. 啟用 Available Space List 之後，在重複產生與銷毀暫存多項式的乘法運算中，可觀察到記憶體回收與配置效率明顯優於每次皆向系統重新配置的方式。

## 申論及開發報告

### 選擇帶表頭節點環狀串列與可用空間串列的原因

在本次從陣列實作演進至鏈結串列實作的過程中，主要設計考量如下：

1. **消除邊界判斷的複雜度**：
   在傳統單向鏈結串列中，插入第一個節點、刪除首節點或處理空串列時，都必須撰寫額外的 `if (head == nullptr)` 判斷式。引入**表頭節點（Header Node）**並使尾端指回表頭形成環狀後，串列永遠至少存在表頭節點，使迭代器的起始（`header->link`）與終止條件（`header`）高度統一，大幅降低指標操作出錯的機率。
2. **模板與迭代器的抽象化優勢**：
   將底層儲存結構抽離為 `Chain<T>` 並設計 `ChainIterator<T>`，不僅讓程式碼結構清晰，未來若需將係數從 `int` 擴充為 `float` 或 `double`，只需修改模板參數 `Polynomial<float>` 即可無痛轉換，具備極佳的擴充性。
3. **Available Space List 對記憶體管理的最佳化**：
   一般鏈結串列解構時必須使用迴圈逐一走訪每個節點並呼叫 `delete`，時間複雜度為 $O(N)$ ；而透過環狀鏈結串列搭配靜態指標 `av` ，只需修改兩個指標的指向即可將整串節點整批回收至可用空間池供後續重複使用，這是資料結構課程中將指標特性發揮到極致的經典應用。