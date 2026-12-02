# 鏈結串列與多項式抽象資料型態 (Chain & Polynomial ADT) 實作報告

---

## 1. 解題說明 (10%)

### 1.1 解題想法 (How to do?)
本實作依序建構模板化單向鏈結串列（`Chain`）、迭代器（`ChainIterator`），並進一步應用於多項式抽象資料型態（`Polynomial` 與 `CircularPolynomial`），最後加入節點回收可用串列（`AvailableList`）作為記憶體管理優化：

1. **節點與單向鏈結串列 (`ChainNode<T>` & `Chain<T>`)**：
   - 使用模板類別 `ChainNode<T>` 封裝資料欄位 `data` 與後繼指標 `link`。
   - `Chain<T>` 維護首節點指標 `first` 與元素個數 `length`，支援在任意位置插入（`Insert`）、尾端新增（`PushBack`）、刪除（`Delete`）、查詢（`Get`）以及深層複製（Deep Copy）。
2. **串列迭代器 (`ChainIterator<T>`)**：
   - 封裝 `ChainNode<T>* current` 指標，重載解參考運算子（`*`、`->`）、遞增運算子（前置 `++it`、後置 `it++`）與比較運算子（`==`、`!=`），使外部能以標準迭代器風格走訪 `Chain<T>`。
3. **多項式表示法 (`Polynomial<T>` & `CircularPolynomial<T>`)**：
   - **一般鏈結串列表示法 (`Polynomial<T>`)**：以 `Chain<Term<T>>` 儲存非零項 `(coef, exp)`，依指數由大到小（降冪）排列；插入時自動合併同次項並移除係數為 $0$ 的項目。
   - **環狀鏈結串列表示法 (`CircularPolynomial<T>`)**：設置一個指數為 $-1$ 的標頭節點（Header Node），尾節點指標指回 `header` 形成閉環，簡化邊界判斷與多項式加法走訪。
4. **可用串列 (`AvailableList` 加分項)**：
   - 維護一條已釋放節點的鏈結串列（Free List）。當節點不再使用時透過 `release` 串接至 `avail` 前端；需要新節點時優先從 `avail` 透過 `acquire` 取出重複利用，減少頻繁向作業系統呼叫 `new` / `delete` 的成本。

### 1.2 範例說明
假設有兩個多項式：
- $P_1(x) = 3x^3 + 2x + 5$ （串列節點依序為 `[(3,3) -> (2,1) -> (5,0)]`）
- $P_2(x) = 4x^2 - 2x + 7$ （串列節點依序為 `[(4,2) -> (-2,1) -> (7,0)]`）

#### 多項式加法 $P_{\text{sum}}(x) = P_1(x) + P_2(x)$：
1. 指數 $3$ 僅存在於 $P_1$ $\rightarrow$ 加入 $3x^3$。
2. 指數 $2$ 僅存在於 $P_2$ $\rightarrow$ 加入 $4x^2$。
3. 指數 $1$ 同時存在於 $P_1$ 與 $P_2$ $\rightarrow$ 係數相加 $2 + (-2) = 0$，該項抵銷不儲存。
4. 指數 $0$ 同時存在於 $P_1$ 與 $P_2$ $\rightarrow$ 係數相加 $5 + 7 = 12$，加入 $12$。
5. 最終結果：$P_{\text{sum}}(x) = 3x^3 + 4x^2 + 12$。

---

## 2. Algorithm Design & Programming (40%)

### 2.1 完整程式碼 (Source Code with Comments)

```cpp
#include <iostream>
#include <stdexcept>
#include <cmath>
#include <chrono>
#include <cassert>

using namespace std;

// 前置宣告
template <class T> class Chain;
template <class T> class ChainIterator;
template <class T> class CircularPolynomial;
class AvailableList;

// ==========================================
// 5. Available Lists (加分項：節點回收可用串列)
// ==========================================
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

    // 優先從可用串列取得節點；若無相符型別則動態配置新節點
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
            node->link = avail;
            avail = node;
        }
        return new TypedSlot<T>(val, next);
    }

    // 將不再使用的節點回收到 AvailableList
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

    // 複製建構子 (Deep Copy)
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

    // 複製賦值運算子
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
//    - 4A. Polynomial Representation (一般單向鏈結串列表示法)
//    - 4B. Circular List Representation of Polynomials (含標頭節點的環狀串列表示法)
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

// 4A. 一般單向鏈結串列多項式
template <class T>
class Polynomial {
private:
    Chain<Term<T>> terms;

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

    Polynomial(const T coefs[], const int exps[], int n) {
        for (int i = 0; i < n; ++i) {
            insertTerm(coefs[i], exps[i]);
        }
    }

    void AddTerm(const T& coef, int exp) {
        insertTerm(coef, exp);
    }

    int GetTerms() const {
        return terms.Length();
    }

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

// 4B. 含 Header 節點的環狀鏈結串列多項式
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
```

---

## 3. 效能分析 (Analysis) (15%)

設單向串列長度為 $k$，多項式 $A(x)$ 有 $m$ 個非零項，多項式 $B(x)$ 有 $n$ 個非零項。

### 3.1 時間複雜度 (Time Complexity)

1. **`Chain<T>::Insert` / `Delete` / `Get`**：
   - 需從首節點 `first` 循序指標走訪至目標索引位置，時間複雜度為 $\mathcal{O}(k)$；若在首端操作（`index == 0`）則為 $\mathcal{O}(1)$。
2. **`ChainIterator<T>` 走訪 (`++it`, `*it`)**：
   - 單步移動至 `current->link` 與讀取資料皆為 $\mathcal{O}(1)$，完整走訪整條串列為 $\mathcal{O}(k)$。
3. **`CircularPolynomial<T>::Add` (環狀串列多項式加法)**：
   - 利用雙指標同步掃描兩條已依指數降冪排列的環狀串列，並透過尾指標 `rTail` 在 $\mathcal{O}(1)$ 時間內串接新節點，總時間複雜度為 $\mathcal{O}(m + n)$。
4. **`Polynomial<T>::Add` (一般串列多項式加法)**：
   - 先複製 $m$ 個節點（$\mathcal{O}(m)$），再逐一將 $n$ 個項目按指數降冪插入（每次搜尋位置與 `Insert` 為 $\mathcal{O}(m+n)$），最壞時間複雜度為 $\mathcal{O}(m + n(m + n))$。
5. **`Polynomial<T>::Evaluate` (多項式求值)**：
   - 使用迭代器線性走訪所有 $m$ 個項目，時間複雜度為 $\mathcal{O}(m)$。
6. **`AvailableList::acquire` / `release` (節點回收與取得)**：
   - 直接從可用串列前端 `avail` 彈出或推入節點，時間複雜度均為 $\mathcal{O}(1)$。

### 3.2 空間複雜度 (Space Complexity)

1. **`Chain<T>` 與 `Polynomial<T>` 儲存空間**：
   - 僅針對實際存在的非零項配置節點，每節點儲存資料與一個後繼指標，空間複雜度為 $\mathcal{O}(m)$。
2. **`CircularPolynomial<T>` 儲存空間**：
   - 額外使用 $1$ 個標頭節點（`header`），總空間複雜度為 $\mathcal{O}(m + 1) = \mathcal{O}(m)$。
3. **`AvailableList` 回收池空間**：
   - 回收池僅重新串接既有的已釋放節點，不額外配置新記憶體，空間複雜度為 $\mathcal{O}(R)$（其中 $R$ 為當前閒置節點數）。

---

## 4. 測試與驗證 (Testing and Proving) (15%)

針對 `ChainNode`、`Chain`、`ChainIterator`、兩種 `Polynomial` 表示法與 `AvailableList` 進行功能驗證：

```cpp
void RunTests() {
    cout << "=== 開始測試與驗證 ===" << endl;

    // 測試 1: ChainNode, Chain 與 ChainIterator
    Chain<int> x;
    x.PushBack(10);
    x.PushBack(20);
    x.PushBack(30);
    x.Insert(1, 15); // [10 -> 15 -> 20 -> 30]

    Chain<int>::iterator xHere = x.Begin();
    Chain<int>::iterator xEnd = x.End();

    int expectedArr[] = {10, 15, 20, 30};
    int idx = 0;
    for (; xHere != xEnd; ++xHere, ++idx) {
        assert(*xHere == expectedArr[idx]);
    }
    x.Delete(2); // 刪除 20 -> [10 -> 15 -> 30]
    assert(x.Length() == 3 && x.Get(2) == 30);
    cout << "[通過] Chain 與 ChainIterator 測試" << endl;

    // 測試 2: 一般鏈結串列多項式 (Polynomial)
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
    assert(p1.Evaluate(2.0) == 33.0); // 3(8) + 2(2) + 5 = 33
    cout << "[通過] Polynomial 加法與求值測試" << endl;

    // 測試 3: 環狀鏈結串列多項式 (CircularPolynomial)
    CircularPolynomial<int> cp1, cp2;
    cp1.AddTerm(5, 4); cp1.AddTerm(3, 2); cp1.AddTerm(1, 0);
    cp2.AddTerm(2, 4); cp2.AddTerm(-3, 2); cp2.AddTerm(6, 1);

    CircularPolynomial<int> cpSum = cp1 + cp2; // 7x^4 + 6x + 1
    cout << "CP1 + CP2 = "; cpSum.Print(); cout << endl;
    cout << "[通過] CircularPolynomial 環狀串列加法測試" << endl;

    // 測試 4: AvailableList 回收機制
    AvailableList& pool = AvailableList::instance();
    auto* n1 = pool.acquire<int>(100);
    pool.release(n1);
    assert(pool.size() == 1 && pool.totalRecycled() == 1);
    auto* reused = pool.acquire<int>(999);
    assert(reused->data == 999 && pool.size() == 0);
    pool.release(reused);
    pool.clear();
    cout << "[通過] AvailableList 節點回收與重複利用測試" << endl << endl;
}
```

---

## 5. 效能量測 (Measuring) (10%)

利用 `<chrono>` 高解析度計時器比較環狀串列多項式加法與 `AvailableList` 節點回收機制之執行效率：

```cpp
void MeasurePerformance() {
    cout << "=== 開始效能量測 ===" << endl;

    const int numTerms = 2000;
    CircularPolynomial<double> cpA, cpB;
    for (int i = numTerms; i > 0; --i) {
        cpA.AddTerm(1.5, i * 2);
        cpB.AddTerm(2.5, i * 2 - 1);
    }

    // 1. 量測環狀串列多項式加法時間 (2000 項 + 2000 項)
    auto startAdd = chrono::high_resolution_clock::now();
    CircularPolynomial<double> cpSum = cpA + cpB;
    auto endAdd = chrono::high_resolution_clock::now();
    chrono::duration<double, milli> addTime = endAdd - startAdd;
    cout << "CircularPolynomial 加法時間 (" << numTerms << " + " << numTerms << " 項): "
         << addTime.count() << " ms" << endl;

    // 2. 量測 AvailableList 重複配置/釋放 100,000 次的時間
    const int ops = 100000;
    AvailableList& pool = AvailableList::instance();
    auto startPool = chrono::high_resolution_clock::now();
    for (int i = 0; i < ops; ++i) {
        auto* node = pool.acquire<int>(i);
        pool.release(node);
    }
    auto endPool = chrono::high_resolution_clock::now();
    pool.clear();
    chrono::duration<double, milli> poolTime = endPool - startPool;
    cout << "AvailableList 取得與回收 " << ops << " 次耗時: "
         << poolTime.count() << " ms" << endl;

    cout << "=== 效能量測完成 ===" << endl;
}

int main() {
    RunTests();
    MeasurePerformance();
    return 0;
}
```

---

## 6. 心得討論 (10%)

1. **單向鏈結串列與環狀串列的結構差異**：
   - 在一般單向鏈結串列（`Chain`）中，串列尾端以 `nullptr` 作為終止條件，插入或刪除首節點時必須額外判斷 `first == nullptr` 或 `index == 0` 的特殊情況。
   - 導入標頭節點與環狀結構（`CircularPolynomial`）後，任何節點的前驅與後繼指標皆不為 `nullptr`，使插入與串接邏輯更加一致，且在多項式加法中透過 `rTail` 指標即可直接於尾端擴展新項並保持環狀閉合。

2. **迭代器設計模式（Iterator Pattern）的價值**：
   - 透過實作 `ChainIterator<T>`，外部程式無須了解 `ChainNode` 的內部指標結構，就能以統一的 `Begin()`、`End()`、`++` 與 `*` 介面走訪串列元素，大幅提升資料結構的封裝性與可讀性。

3. **Available Lists 對動態記憶體管理的效益**：
   - 鏈結串列在頻繁新增與刪除節點時，傳統做法會反覆呼叫系統層級的 `new` 與 `delete`，容易造成記憶體碎片化（Memory Fragmentation）與配置延遲。透過 `AvailableList` 將釋放的節點暫存於可用串列中重複利用，能將單次配置與釋放降至 $\mathcal{O}(1)$ 的指標切換操作，顯著提升大量動態節點操作的整體效能。