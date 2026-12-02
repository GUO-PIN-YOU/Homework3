#include <iostream>
#include <stdexcept>
#include <cmath>

using namespace std;

// 前置宣告
template <class T> class Chain;
template <class T> class ChainIterator;
template <class T> class CircularPolynomial;
class AvailableList;

// ==========================================
// 5. Available Lists (加分項：節點回收可用串列)
// ==========================================
// 維護已釋放的節點串列（Available List），供重複取得與回收以降低動態配置開銷
class AvailableList {
public:
    struct RawNode {
        RawNode* link;
        RawNode() : link(nullptr) {}
        virtual ~RawNode() = default;
    };

    template <class T>
    struct TypedSlot : public RawNode {
        T data;
        TypedSlot(const T& val = T(), RawNode* next = nullptr)
            : RawNode(), data(val) {
            this->link = next;
        }
    };

private:
    RawNode* avail;
    size_t recycledCount;

    AvailableList() : avail(nullptr), recycledCount(0) {}

public:
    AvailableList(const AvailableList&) = delete;
    AvailableList& operator=(const AvailableList&) = delete;

    static AvailableList& instance() {
        static AvailableList inst;
        return inst;
    }

    ~AvailableList() {
        clear();
    }

    template <class T>
    TypedSlot<T>* acquire(const T& val, RawNode* next = nullptr) {
        if (avail != nullptr) {
            RawNode* node = avail;
            avail = avail->link;
            node->link = nullptr;
            TypedSlot<T>* typed = dynamic_cast<TypedSlot<T>*>(node);
            if (typed != nullptr) {
                typed->data = val;
                typed->link = next;
                return typed;
            }
            // 若型別不符，放回可用串列尾端/前端後重新配置
            node->link = avail;
            avail = node;
        }
        return new TypedSlot<T>(val, next);
    }

    void release(RawNode* node) {
        if (node == nullptr) return;
        node->link = avail;
        avail = node;
        ++recycledCount;
    }

    size_t size() const {
        size_t cnt = 0;
        RawNode* curr = avail;
        while (curr != nullptr) {
            ++cnt;
            curr = curr->link;
        }
        return cnt;
    }

    size_t totalRecycled() const {
        return recycledCount;
    }

    void clear() {
        while (avail != nullptr) {
            RawNode* nextNode = avail->link;
            delete avail;
            avail = nextNode;
        }
    }
};

// ==========================================
// 1. template <class T> class ChainNode
// ==========================================
template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
    friend class CircularPolynomial<T>;

private:
    T data;
    ChainNode<T>* link;

public:
    ChainNode() : data(T()), link(nullptr) {}
    explicit ChainNode(const T& element, ChainNode<T>* next = nullptr)
        : data(element), link(next) {}

    T getData() const { return data; }
    void setData(const T& element) { data = element; }
    ChainNode<T>* getLink() const { return link; }
    void setLink(ChainNode<T>* next) { link = next; }
};

// ==========================================
// 3. template <class T> class ChainIterator
// ==========================================
template <class T>
class ChainIterator {
private:
    ChainNode<T>* current;

public:
    explicit ChainIterator(ChainNode<T>* startNode = nullptr) : current(startNode) {}

    T& operator*() const {
        if (current == nullptr) {
            throw out_of_range("Dereferencing null ChainIterator");
        }
        return current->data;
    }

    T* operator->() const {
        if (current == nullptr) {
            throw out_of_range("Accessing member via null ChainIterator");
        }
        return &(current->data);
    }

    // 前置遞增 ++it
    ChainIterator<T>& operator++() {
        if (current != nullptr) {
            current = current->link;
        }
        return *this;
    }

    // 後置遞增 it++
    ChainIterator<T> operator++(int) {
        ChainIterator<T> old = *this;
        if (current != nullptr) {
            current = current->link;
        }
        return old;
    }

    bool operator==(const ChainIterator<T>& right) const {
        return current == right.current;
    }

    bool operator!=(const ChainIterator<T>& right) const {
        return current != right.current;
    }

    ChainNode<T>* getNode() const { return current; }
};

// ==========================================
// 2. template <class T> class Chain
// ==========================================
template <class T>
class Chain {
    friend class ChainIterator<T>;

protected:
    ChainNode<T>* first;
    int length;

public:
    using iterator = ChainIterator<T>;

    Chain() : first(nullptr), length(0) {}

    Chain(const Chain<T>& other) : first(nullptr), length(0) {
        if (other.first == nullptr) return;
        first = new ChainNode<T>(other.first->data, nullptr);
        ChainNode<T>* dst = first;
        ChainNode<T>* src = other.first->link;
        length = 1;
        while (src != nullptr) {
            dst->link = new ChainNode<T>(src->data, nullptr);
            dst = dst->link;
            src = src->link;
            ++length;
        }
    }

    Chain<T>& operator=(const Chain<T>& other) {
        if (this != &other) {
            clear();
            if (other.first != nullptr) {
                first = new ChainNode<T>(other.first->data, nullptr);
                ChainNode<T>* dst = first;
                ChainNode<T>* src = other.first->link;
                length = 1;
                while (src != nullptr) {
                    dst->link = new ChainNode<T>(src->data, nullptr);
                    dst = dst->link;
                    src = src->link;
                    ++length;
                }
            }
        }
        return *this;
    }

    virtual ~Chain() {
        clear();
    }

    bool IsEmpty() const { return first == nullptr; }
    int Length() const { return length; }

    iterator Begin() const { return iterator(first); }
    iterator End() const { return iterator(nullptr); }

    // 在索引 index (0-based) 處插入元素
    void Insert(int index, const T& element) {
        if (index < 0 || index > length) {
            throw out_of_range("Chain::Insert index out of range");
        }
        if (index == 0) {
            first = new ChainNode<T>(element, first);
        } else {
            ChainNode<T>* prev = first;
            for (int i = 0; i < index - 1; ++i) {
                prev = prev->link;
            }
            prev->link = new ChainNode<T>(element, prev->link);
        }
        ++length;
    }

    // 在尾端插入元素
    void PushBack(const T& element) {
        Insert(length, element);
    }

    // 刪除索引 index (0-based) 處的元素
    void Delete(int index) {
        if (index < 0 || index >= length || first == nullptr) {
            throw out_of_range("Chain::Delete index out of range");
        }
        ChainNode<T>* target = nullptr;
        if (index == 0) {
            target = first;
            first = first->link;
        } else {
            ChainNode<T>* prev = first;
            for (int i = 0; i < index - 1; ++i) {
                prev = prev->link;
            }
            target = prev->link;
            prev->link = target->link;
        }
        delete target;
        --length;
    }

    // 取得第 index 個元素的參考
    T& Get(int index) const {
        if (index < 0 || index >= length) {
            throw out_of_range("Chain::Get index out of range");
        }
        ChainNode<T>* curr = first;
        for (int i = 0; i < index; ++i) {
            curr = curr->link;
        }
        return curr->data;
    }

    void clear() {
        while (first != nullptr) {
            ChainNode<T>* temp = first;
            first = first->link;
            delete temp;
        }
        length = 0;
    }

    void Print(ostream& os = cout) const {
        os << "[";
        for (iterator it = Begin(); it != End(); ++it) {
            os << *it;
            ChainIterator<T> nextIt = it;
            ++nextIt;
            if (nextIt != End()) os << " -> ";
        }
        os << "]";
    }
};

// ==========================================
// 4. template <class T> class Polynomial
//    - Polynomial Representation (一般鏈結串列表示法)
//    - Circular List Representation of Polynomials (含標頭節點的環狀串列表示法)
// ==========================================
template <class T>
struct Term {
    T coef; // 係數
    int exp;  // 指數

    Term(T c = T(0), int e = 0) : coef(c), exp(e) {}

    bool operator==(const Term<T>& other) const {
        return coef == other.coef && exp == other.exp;
    }

    bool operator!=(const Term<T>& other) const {
        return !(*this == other);
    }
};

template <class T>
ostream& operator<<(ostream& os, const Term<T>& term) {
    os << term.coef << "x^" << term.exp;
    return os;
}

// 4A. Polynomial Representation (一般單向鏈結串列表示法，依指數降冪排列)
template <class T>
class Polynomial {
private:
    Chain<Term<T>> terms;

    // 將新項目插入並保持指數降冪，若指數相同則合併係數
    void insertTerm(const T& coef, int exp) {
        if (coef == T(0)) return;

        int idx = 0;
        for (auto it = terms.Begin(); it != terms.End(); ++it, ++idx) {
            if (it->exp == exp) {
                it->coef += coef;
                if (it->coef == T(0)) {
                    terms.Delete(idx);
                }
                return;
            }
            if (it->exp < exp) {
                terms.Insert(idx, Term<T>(coef, exp));
                return;
            }
        }
        terms.PushBack(Term<T>(coef, exp));
    }

public:
    Polynomial() = default;

    // 由陣列建構多項式（coefs 與 exps 長度皆為 n）
    Polynomial(const T coefs[], const int exps[], int n) {
        for (int i = 0; i < n; ++i) {
            insertTerm(coefs[i], exps[i]);
        }
    }

    void AddTerm(const T& coef, int exp) {
        insertTerm(coef, exp);
    }

    // 多項式加法
    Polynomial<T> Add(const Polynomial<T>& other) const {
        Polynomial<T> result = *this;
        for (auto it = other.terms.Begin(); it != other.terms.End(); ++it) {
            result.insertTerm(it->coef, it->exp);
        }
        return result;
    }

    Polynomial<T> operator+(const Polynomial<T>& other) const {
        return Add(other);
    }

    // 計算 x 代入多項式的值
    T Evaluate(const T& x) const {
        T sum = T(0);
        for (auto it = terms.Begin(); it != terms.End(); ++it) {
            sum += it->coef * static_cast<T>(pow(static_cast<double>(x), it->exp));
        }
        return sum;
    }

    void Print(ostream& os = cout) const {
        if (terms.IsEmpty()) {
            os << "0";
            return;
        }
        bool firstTerm = true;
        for (auto it = terms.Begin(); it != terms.End(); ++it) {
            if (!firstTerm && it->coef > T(0)) {
                os << " + ";
            } else if (it->coef < T(0)) {
                os << " - ";
            }
            T absCoef = (it->coef < T(0)) ? -it->coef : it->coef;
            if (it->exp == 0) {
                os << absCoef;
            } else if (it->exp == 1) {
                os << absCoef << "x";
            } else {
                os << absCoef << "x^" << it->exp;
            }
            firstTerm = false;
        }
    }
};

// 4B. Circular List Representation of Polynomials (含 Header 節點的環狀鏈結串列表示法)
// 標頭節點通常設定 exp = -1（假設多項式指數皆 >= 0），尾節點指回 header
template <class T>
class CircularPolynomial {
private:
    ChainNode<Term<T>>* header;

    void initHeader() {
        header = new ChainNode<Term<T>>(Term<T>(T(0), -1), nullptr);
        header->setLink(header);
    }

    void clearNodes() {
        if (!header) return;
        ChainNode<Term<T>>* curr = header->getLink();
        while (curr != header) {
            ChainNode<Term<T>>* nextNode = curr->getLink();
            delete curr;
            curr = nextNode;
        }
        delete header;
        header = nullptr;
    }

    void copyFrom(const CircularPolynomial<T>& other) {
        initHeader();
        if (!other.header) return;
        ChainNode<Term<T>>* tail = header;
        ChainNode<Term<T>>* curr = other.header->getLink();
        while (curr != other.header) {
            ChainNode<Term<T>>* newNode = new ChainNode<Term<T>>(curr->getData(), header);
            tail->setLink(newNode);
            tail = newNode;
            curr = curr->getLink();
        }
    }

public:
    CircularPolynomial() {
        initHeader();
    }

    CircularPolynomial(const T coefs[], const int exps[], int n) {
        initHeader();
        for (int i = 0; i < n; ++i) {
            AddTerm(coefs[i], exps[i]);
        }
    }

    CircularPolynomial(const CircularPolynomial<T>& other) {
        copyFrom(other);
    }

    CircularPolynomial<T>& operator=(const CircularPolynomial<T>& other) {
        if (this != &other) {
            clearNodes();
            copyFrom(other);
        }
        return *this;
    }

    ~CircularPolynomial() {
        clearNodes();
    }

    // 依指數降冪插入（exp >= 0），相同指數合併係數；若係數為 0 則移除該節點
    void AddTerm(const T& coef, int exp) {
        if (coef == T(0) || exp < 0) return;

        ChainNode<Term<T>>* prev = header;
        ChainNode<Term<T>>* curr = header->getLink();

        while (curr != header && curr->getData().exp > exp) {
            prev = curr;
            curr = curr->getLink();
        }

        if (curr != header && curr->getData().exp == exp) {
            Term<T> updated = curr->getData();
            updated.coef += coef;
            if (updated.coef == T(0)) {
                prev->setLink(curr->getLink());
                delete curr;
            } else {
                curr->setData(updated);
            }
            return;
        }

        ChainNode<Term<T>>* newNode = new ChainNode<Term<T>>(Term<T>(coef, exp), curr);
        prev->setLink(newNode);
    }

    // 利用環狀串列特性進行多項式加法
    CircularPolynomial<T> Add(const CircularPolynomial<T>& other) const {
        CircularPolynomial<T> result;
        ChainNode<Term<T>>* a = this->header->getLink();
        ChainNode<Term<T>>* b = other.header->getLink();
        ChainNode<Term<T>>* rTail = result.header;

        while (a != this->header && b != other.header) {
            Term<T> ta = a->getData();
            Term<T> tb = b->getData();

            if (ta.exp > tb.exp) {
                ChainNode<Term<T>>* node = new ChainNode<Term<T>>(ta, result.header);
                rTail->setLink(node);
                rTail = node;
                a = a->getLink();
            } else if (ta.exp < tb.exp) {
                ChainNode<Term<T>>* node = new ChainNode<Term<T>>(tb, result.header);
                rTail->setLink(node);
                rTail = node;
                b = b->getLink();
            } else {
                T sumCoef = ta.coef + tb.coef;
                if (sumCoef != T(0)) {
                    ChainNode<Term<T>>* node = new ChainNode<Term<T>>(Term<T>(sumCoef, ta.exp), result.header);
                    rTail->setLink(node);
                    rTail = node;
                }
                a = a->getLink();
                b = b->getLink();
            }
        }

        while (a != this->header) {
            ChainNode<Term<T>>* node = new ChainNode<Term<T>>(a->getData(), result.header);
            rTail->setLink(node);
            rTail = node;
            a = a->getLink();
        }

        while (b != other.header) {
            ChainNode<Term<T>>* node = new ChainNode<Term<T>>(b->getData(), result.header);
            rTail->setLink(node);
            rTail = node;
            b = b->getLink();
        }

        return result;
    }

    CircularPolynomial<T> operator+(const CircularPolynomial<T>& other) const {
        return Add(other);
    }

    void Print(ostream& os = cout) const {
        ChainNode<Term<T>>* curr = header->getLink();
        if (curr == header) {
            os << "0";
            return;
        }
        bool firstTerm = true;
        while (curr != header) {
            Term<T> t = curr->getData();
            if (!firstTerm && t.coef > T(0)) {
                os << " + ";
            } else if (t.coef < T(0)) {
                os << " - ";
            }
            T absCoef = (t.coef < T(0)) ? -t.coef : t.coef;
            if (t.exp == 0) {
                os << absCoef;
            } else if (t.exp == 1) {
                os << absCoef << "x";
            } else {
                os << absCoef << "x^" << t.exp;
            }
            firstTerm = false;
            curr = curr->getLink();
        }
    }
};

// ==========================================
// 測試主程式
// ==========================================
int main() {
    cout << "=== 1 & 2 & 3: ChainNode, Chain, ChainIterator ===" << endl;
    Chain<int> x;
    x.PushBack(10);
    x.PushBack(20);
    x.PushBack(30);
    x.Insert(1, 15); // [10 -> 15 -> 20 -> 30]

    Chain<int>::iterator xHere = x.Begin();
    Chain<int>::iterator xEnd = x.End();

    cout << "使用迭代器走訪 Chain<int>: ";
    for (; xHere != xEnd; ++xHere) {
        cout << *xHere << " ";
    }
    cout << endl;

    cout << "刪除索引 2 後的 Chain<int>: ";
    x.Delete(2);
    x.Print();
    cout << endl << endl;

    cout << "=== 4A: Polynomial Representation (一般串列多項式) ===" << endl;
    double c1[] = {3.0, 2.0, 5.0};
    int e1[]    = {3,   1,   0};
    double c2[] = {4.0, -2.0, 7.0};
    int e2[]    = {2,   1,    0};

    Polynomial<double> p1(c1, e1, 3); // 3x^3 + 2x + 5
    Polynomial<double> p2(c2, e2, 3); // 4x^2 - 2x + 7
    Polynomial<double> pSum = p1 + p2; // 3x^3 + 4x^2 + 12

    cout << "P1(x) = "; p1.Print(); cout << endl;
    cout << "P2(x) = "; p2.Print(); cout << endl;
    cout << "P1 + P2 = "; pSum.Print(); cout << endl;
    cout << "P1(2) = " << p1.Evaluate(2.0) << endl << endl;

    cout << "=== 4B: Circular List Representation of Polynomials (環狀串列多項式) ===" << endl;
    CircularPolynomial<int> cp1;
    cp1.AddTerm(5, 4);
    cp1.AddTerm(3, 2);
    cp1.AddTerm(1, 0); // 5x^4 + 3x^2 + 1

    CircularPolynomial<int> cp2;
    cp2.AddTerm(2, 4);
    cp2.AddTerm(-3, 2);
    cp2.AddTerm(6, 1); // 2x^4 - 3x^2 + 6x

    CircularPolynomial<int> cpSum = cp1 + cp2; // 7x^4 + 6x + 1
    cout << "CP1(x) = "; cp1.Print(); cout << endl;
    cout << "CP2(x) = "; cp2.Print(); cout << endl;
    cout << "CP1 + CP2 = "; cpSum.Print(); cout << endl << endl;

    cout << "=== 5: Available Lists (加分項：節點回收池示範) ===" << endl;
    AvailableList& pool = AvailableList::instance();
    auto* n1 = pool.acquire<int>(100);
    auto* n2 = pool.acquire<int>(200);
    cout << "取得兩個節點，目前 AvailableList 閒置數量: " << pool.size() << endl;
    pool.release(n1);
    pool.release(n2);
    cout << "釋放兩個節點至 AvailableList 後，目前閒置數量: " << pool.size()
         << "，累計回收次數: " << pool.totalRecycled() << endl;
    auto* reused = pool.acquire<int>(999);
    cout << "再次 acquire 取得回收節點，值為: " << reused->data
         << "，剩餘閒置數量: " << pool.size() << endl;
    pool.release(reused);
    pool.clear();

    return 0;
}
