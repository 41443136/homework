#include <iostream>
#include <cmath>

using namespace std;

template <class T> class Chain;
template <class T> class ChainIterator;

template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
private:
    T data;
    ChainNode<T>* link;
public:
    ChainNode(const T& element = T(), ChainNode<T>* next = nullptr)
        : data(element), link(next) {
    }
};

template <class T>
class ChainIterator {
private:
    ChainNode<T>* current;
public:
    ChainIterator(ChainNode<T>* startNode = nullptr) : current(startNode) {}

    T& operator*() const { return current->data; }
    T* operator->() const { return &current->data; }

    ChainIterator& operator++() {
        current = current->link;
        return *this;
    }

    ChainIterator operator++(int) {
        ChainIterator old = *this;
        current = current->link;
        return old;
    }

    bool operator!=(const ChainIterator right) const { return current != right.current; }
    bool operator==(const ChainIterator right) const { return current == right.current; }
};

template <class T>
class Chain {
private:
    ChainNode<T>* header; 
    static ChainNode<T>* av;

    ChainNode<T>* GetNode(const T& element, ChainNode<T>* next = nullptr) {
        ChainNode<T>* x;
        if (av != nullptr) {
            x = av;
            av = av->link;
            x->data = element;
            x->link = next;
        }
        else {
            x = new ChainNode<T>(element, next);
        }
        return x;
    }

public:
    typedef ChainIterator<T> iterator;

    // 建構
    Chain() {
        header = GetNode(T());
        header->link = header;
    }

    ~Chain() {
        Clear();
        header->link = av;
        av = header;
    }

 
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

    iterator Begin() const { return iterator(header->link); }
    iterator End() const { return iterator(header); }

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

template <class T>
ChainNode<T>* Chain<T>::av = nullptr;

// 單一多項式項目結構
template <class T>
struct Term {
    T coef;  // 係數
    int exp; // 指數
    Term(T c = 0, int e = -1) : coef(c), exp(e) {}
};


template <class T>
class Polynomial {
private:
    Chain<Term<T>> poly; 

public:

    Polynomial() {}

    Polynomial(const Polynomial<T>& a) {
        for (typename Chain<Term<T>>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
            poly.InsertBack(*it);
        }
    }

    ~Polynomial() {}

    const Polynomial<T>& operator=(const Polynomial<T>& a) {
        if (this != &a) {
            poly.Clear();
            for (typename Chain<Term<T>>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
                poly.InsertBack(*it);
            }
        }
        return *this;
    }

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
            }
            else if (aIt->exp > bIt->exp) {
                c.poly.InsertBack(*aIt);
                ++aIt;
            }
            else {
                c.poly.InsertBack(*bIt);
                ++bIt;
            }
        }

        for (; aIt != poly.End(); ++aIt) c.poly.InsertBack(*aIt);
        for (; bIt != b.poly.End(); ++bIt) c.poly.InsertBack(*bIt);

        return c;
    }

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
            }
            else if (aIt->exp > bIt->exp) {
                c.poly.InsertBack(*aIt);
                ++aIt;
            }
            else {
                c.poly.InsertBack(Term<T>(-(bIt->coef), bIt->exp));
                ++bIt;
            }
        }

        for (; aIt != poly.End(); ++aIt) c.poly.InsertBack(*aIt);
        for (; bIt != b.poly.End(); ++bIt) c.poly.InsertBack(Term<T>(-(bIt->coef), bIt->exp));

        return c;
    }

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

    float Evaluate(float x) const {
        float ans = 0.0f;
        for (typename Chain<Term<T>>::iterator it = poly.Begin(); it != poly.End(); ++it) {
            ans += it->coef * pow(x, it->exp);
        }
        return ans;
    }

    template <class U>
    friend istream& operator>>(istream& is, Polynomial<U>& x);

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

    cout << "請輸入 p1 (格式如: n c1 e1 c2 e2 ...): ";
    cin >> p1;

    cout << "請輸入 p2 (格式如: n c1 e1 c2 e2 ...): ";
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
