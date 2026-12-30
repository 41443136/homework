#include <iostream>
#include<sstream>

using namespace std;

class Matrix;

class MatrixNode {
	friend class Matrix;
	friend ostream& operator<<(ostream& os, const Matrix& m);
	friend istream& operator>>(istream& is, Matrix& m);
	

public: // 建構子 指標都先指自己 形成單一環
	int row;
	int col;
	int value;
	MatrixNode* right;//列串列指標
	MatrixNode* down;//行串列指標
	MatrixNode(int r = 0, int c = 0, int v = 0)
		: row(r), col(c),value(v),right(this),down(this){ 
	}
};

class Matrix {
private:
	MatrixNode* headnode;

	void clear() {
		if (!headnode)return;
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

	void inNode(int r, int c, int v) {
		if (v == 0)return;
		MatrixNode* newNode = new MatrixNode(r, c, v);

		MatrixNode* prevR = headnode;
		MatrixNode* currR = headnode->right;
		while (currR != headnode && (currR->row < r || (currR->row == r && currR->col < c))) {
			prevR = currR;
			currR = currR->right;
		}
		newNode->right = currR;
		prevR->right = newNode;

		MatrixNode* prevC = headnode;
		MatrixNode* currC = headnode->down;
		while (currC != headnode && (currC->col < c || (currC->col == c && currC->row < r))) {
			prevC = currC;
			currC = currC->down;
		}
		newNode->down = currC;
		prevC->down = newNode;

		headnode->value++;
	}

	void copy(const Matrix& a) {
		headnode = new MatrixNode(a.headnode->row, a.headnode->col, 0);
		MatrixNode* curr = a.headnode->right;
		while (curr != a.headnode) {
			inNode(curr->row, curr->col, curr->value);
			curr = curr->right;
		}
	}

public:
	Matrix(int rows = 0, int cols = 0) {
		headnode = new MatrixNode(rows, cols, 0);
	}

	Matrix(const Matrix& a) {
		copy(a);
	}

	const Matrix& operator=(const Matrix& a) {
		if (this != &a) {
			clear();
			delete headnode;
			copy(a);
		}
		return *this;
	}
	~Matrix() {
		clear();
		delete headnode;
		headnode = nullptr;
	}


	friend istream& operator>>(istream& is, Matrix& m) {
		int rows, cols;
		if (!(is >> rows >> cols)) return is;

		m.clear();
		m.headnode->row = rows;
		m.headnode->col = cols;

		int r, c, v;
		while (is >> r >> c >> v) {
			if (r == -1 && c == -1 && v == -1)break;
			m.inNode(r, c, v);
		}
		return is; //這樣才能支援「連續串接」的寫法 cin >> A >> B;
	}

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

	Matrix operator+(const Matrix& b) const {
		Matrix res(headnode->row, headnode->col);
		MatrixNode* pA = headnode->right;
		MatrixNode* pB = b.headnode->right;

		while (pA != headnode && pB != b.headnode) {
			if (pA->row < pB->row || (pA->row == pB->row && pA->col < pB->col)) {
				res.inNode(pA->row, pA->col, pA->value);
				pA = pA->right;
			}
			else if (pA->row > pB->row || (pA->row == pB->row && pA->col > pB->col)) {
				res.inNode(pB->row, pB->col, pB->value);
				pB = pB->right;
			}
			else {
				int sum = pA->value + pB->value;
				if (sum != 0) res.inNode(pA->row, pA->col, sum);
				pA = pA->right;
				pB = pB->right;
			}
		}
		while (pA != headnode) {
			res.inNode(pA->row, pA->col, pA->value);
			pA = pA->right;
		}
		while (pB != b.headnode) {
			res.inNode(pB->row, pB->col, pB->value);
			pB = pB->right;
		}
		return res;
		
	}
	//g 減法
	Matrix operator-(const Matrix& b) const {
		Matrix res(headnode->row, headnode->col);
		MatrixNode* pA = headnode->right;
		MatrixNode* pB = b.headnode->right;

		while (pA != headnode && pB != b.headnode) {
			if (pA->row < pB->row || (pA->row == pB->row && pA->col < pB->col)) {
				res.inNode(pA->row, pA->col, pA->value);
				pA = pA->right;
			}
			else if (pA->row > pB->row || (pA->row == pB->row && pA->col > pB->col)) {
				res.inNode(pB->row, pB->col, -pB->value); 
				pB = pB->right;
			}
			else {
				int diff = pA->value - pB->value;
				if (diff != 0) res.inNode(pA->row, pA->col, diff);
				pA = pA->right;
				pB = pB->right;
			}
		}
		while (pA != headnode) {
			res.inNode(pA->row, pA->col, pA->value);
			pA = pA->right;
		}
		while (pB != b.headnode) {
			res.inNode(pB->row, pB->col, -pB->value); 
			pB = pB->right;
		}
		return res;
	}
	//  i 轉至矩陣
	Matrix Transpose() const {
		Matrix res(headnode->col, headnode->row); // 原本的 rows/cols 對調
		MatrixNode* curr = headnode->right;
		while (curr != headnode) {
			//已在inNode裡做會自動排好順序
			res.inNode(curr->col, curr->row, curr->value);
			curr = curr->right;
		}
		return res;
	}

	Matrix operator*(const Matrix& b) const {
		Matrix res(headnode->row, headnode->col);
		if (headnode->col != headnode->row) {
			cout << "Error: Matrix dimensions incompatible for multiplication!\n";
			return res;
		}

		Matrix bT = b.Transpose();

		MatrixNode* pA = headnode->right;
		while (pA != headnode) {
			int currRow = pA->row; // 算 A 的第 currRow 列

			MatrixNode* pB = bT.headnode->right;
			while (pB != bT.headnode) {
				int currCol = pB->row; // bT 的橫列，其實就是原本 B 的直行

				MatrixNode* tempA = pA;
				MatrixNode* tempB = pB;
				int sum = 0;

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

				if (sum != 0) {
					res.inNode(currRow, currCol, sum);
				}

				// 把 pB 跳到 bT 的下一個橫列 (等於原本 B 的下一個直行)
				while (pB != bT.headnode && pB->row == currCol) {
					pB = pB->right;
				}
			}

			while (pA != headnode && pA->row == currRow) {
				pA = pA->right;
			}
		}
		return res;
	}
};


int main() {
	Matrix A, B;

	cout << "=== 請輸入矩陣 A (格式: rows cols，接著每行 r c v，最後輸入 -1 -1 -1 結束) ===\n";
	cin >> A;

	cout << "=== 請輸入矩陣 B (格式: rows cols，接著每行 r c v，最後輸入 -1 -1 -1 結束) ===\n";
	cin >> B;

	cout << "\n--- 矩陣 A ---\n" << A;
	cout << "\n--- 矩陣 B ---\n" << B;

	cout << "\n--- A + B ---\n" << (A + B);
	cout << "\n--- A - B ---\n" << (A - B);
	cout << "\n--- A 的轉置 (Transpose) ---\n" << A.Transpose();
	cout << "\n--- A * B ---\n" << (A * B);

	return 0;
}