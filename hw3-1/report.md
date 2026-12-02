# 多項式抽象資料型態 (Polynomial ADT) 實作與效能分析報告

> 本報告依照指定的循環鏈結串列版本 Programming Project 撰寫，使用 C++
> `Polynomial` 類別、Circular Linked List、Header Node 與
> Available-space List。報告保留參考檔案的第 1～6
> 節架構，六個部分均完整列出。

------------------------------------------------------------------------

## 1. 解題說明 (10%)

### 1.1 解題想法 (How to do?)

本題要求實作一個多項式抽象資料型態（Polynomial
ADT），用來表示及操作係數為整數的一元多項式。多項式可表示為：

\[ P(x)=c_1x^{e_1}+c_2x^{e_2}+`\cdots`{=tex}+c_nx\^{e_n} \]

其中：

-   (c_i) 為整數係數（`int`）。
-   (e_i) 為非負整數指數（`int`）。
-   \(n\) 為多項式的項數。
-   各項依照指數由大到小排列，即 (e_1\>e_2\>`\cdots`{=tex}\>e_n)。

本題指定使用**帶有表頭節點的循環鏈結串列（Circular Linked List with
Header Node）**表示多項式。每個節點包含三個資料成員：

  成員     說明
  -------- ----------------------
  `coef`   該項的係數
  `exp`    該項的指數
  `link`   指向下一個節點的指標

Header Node
不代表多項式中的實際項目，而是作為鏈結串列的起點及結束判斷依據。空多項式的
`head->link` 指向 `head`；非空多項式的最後一個節點也會指回 `head`。

本程式採用以下設計策略：

1.  **循環鏈結串列**：每個多項式各自擁有一個 Header
    Node，最後一個項目節點指回 Header Node。
2.  **Available-space List**：使用靜態指標 `avail`
    管理已回收的節點。建立節點時優先從可用空間串列取出；沒有可用節點時才使用
    `new` 配置。
3.  **節點回收**：刪除多項式項目時，不立即使用 `delete`，而是呼叫
    `RetNode()` 將節點放回 Available List。
4.  **指數降冪排列**：使用 `InsertTerm()`
    將新項目插入正確位置，維持指數由大到小的順序。
5.  **同指數合併**：若插入的指數已存在，就將係數相加；若合併後係數為
    0，則移除該節點並回收。
6.  **運算子多載**：依照題目要求實作輸入 `>>`、輸出
    `<<`、複製建構子、指定運算子、解構子、加法 `+`、減法 `-`、乘法 `*`
    及求值 `Evaluate()`。

### 1.2 輸入與輸出格式

題目規定多項式的外部表示方式為：

``` text
n c1 e1 c2 e2 ... cn en
```

第一個整數 `n` 表示項數，接下來依序輸入每一項的係數與指數。

例如：

``` text
3 5 3 2 1 1 0
```

代表：

\[ P(x)=5x\^3+2x+1 \]

輸出時也採用相同格式，因此上例會輸出：

``` text
3 5 3 2 1 1 0
```

### 1.3 範例說明

假設：

\[ A(x)=3x^4+2x^2+5 \]

\[ B(x)=4x^3+2x^2+1 \]

其鏈結串列中的節點依序為：

``` text
A: Header -> (3,4) -> (2,2) -> (5,0) -> Header
B: Header -> (4,3) -> (2,2) -> (1,0) -> Header
```

其中每個括號代表 `(coef, exp)`。

#### 加法運算 (C(x)=A(x)+B(x))

1.  比較指數 4 與 3，因為 4 較大，先加入 (3x\^4)。
2.  接著加入 (4x\^3)。
3.  兩者指數都是 2，係數相加：(2+2=4)，得到 (4x\^2)。
4.  兩者指數都是 0，係數相加：(5+1=6)，得到常數 6。
5.  最後結果為：

\[ C(x)=3x^4+4x^3+4x\^2+6 \]

輸出格式為：

``` text
4 3 4 4 3 4 2 6 0
```

------------------------------------------------------------------------

## 2. Algorithm Design & Programming (40%)

### 2.1 完整程式碼 (Source Code with Comments)

以下程式包含題目要求的 (a)～(i)，並額外提供
`ClearAvailableList()`，讓程式結束前能釋放可用空間串列中保留的節點。

``` cpp
#include <iostream>
#include <cmath>
using namespace std;

class Polynomial {
private:
    // Node structure: one node represents one polynomial term
    struct Node {
        int coef;
        int exp;
        Node* link;
    };

    Node* head;          // Header node of this polynomial
    static Node* avail;  // Available-space list

    // Get a node from available list, or allocate a new one
    static Node* GetNode(int c = 0, int e = 0) {
        Node* p;

        if (avail != nullptr) {
            p = avail;
            avail = avail->link;
        }
        else {
            p = new Node;
        }

        p->coef = c;
        p->exp = e;
        p->link = nullptr;

        return p;
    }

    // Return a node to the available-space list
    static void RetNode(Node* p) {
        p->link = avail;
        avail = p;
    }

    // Return all term nodes to the available list
    // The header node is kept.
    void ClearTerms() {
        Node* p = head->link;

        while (p != head) {
            Node* temp = p;
            p = p->link;
            RetNode(temp);
        }

        head->link = head;
    }

    // Insert a term in decreasing exponent order.
    // Terms with the same exponent are combined.
    void InsertTerm(int c, int e) {
        if (c == 0)
            return;

        Node* prev = head;
        Node* curr = head->link;

        while (curr != head && curr->exp > e) {
            prev = curr;
            curr = curr->link;
        }

        // If the exponent already exists, combine coefficients.
        if (curr != head && curr->exp == e) {
            curr->coef += c;

            // Remove the node if its coefficient becomes zero.
            if (curr->coef == 0) {
                prev->link = curr->link;
                RetNode(curr);
            }
            return;
        }

        // Insert a new node before curr.
        Node* p = GetNode(c, e);
        p->link = curr;
        prev->link = p;
    }

public:
    // Default constructor
    Polynomial() {
        head = GetNode();
        head->link = head;
    }

    // (a) Input operator
    // Input format: n coef1 exp1 coef2 exp2 ...
    friend istream& operator>>(istream& is, Polynomial& x) {
        int n, c, e;

        if (!(is >> n))
            return is;

        if (n < 0) {
            is.setstate(ios::failbit);
            return is;
        }

        x.ClearTerms();

        for (int i = 0; i < n; i++) {
            if (!(is >> c >> e))
                return is;

            x.InsertTerm(c, e);
        }

        return is;
    }

    // (b) Output operator
    // Output format: n coef1 exp1 coef2 exp2 ...
    friend ostream& operator<<(ostream& os,
                               const Polynomial& x) {
        int count = 0;
        Node* p = x.head->link;

        while (p != x.head) {
            count++;
            p = p->link;
        }

        os << count;

        p = x.head->link;
        while (p != x.head) {
            os << " " << p->coef << " " << p->exp;
            p = p->link;
        }

        return os;
    }

    // (c) Copy constructor: deep copy
    Polynomial(const Polynomial& a) {
        head = GetNode();
        head->link = head;

        Node* p = a.head->link;
        while (p != a.head) {
            InsertTerm(p->coef, p->exp);
            p = p->link;
        }
    }

    // (d) Assignment operator
    const Polynomial& operator=(const Polynomial& a) {
        if (this == &a)
            return *this;

        ClearTerms();

        Node* p = a.head->link;
        while (p != a.head) {
            InsertTerm(p->coef, p->exp);
            p = p->link;
        }

        return *this;
    }

    // (e) Destructor
    ~Polynomial() {
        ClearTerms();
        RetNode(head);
        head = nullptr;
    }

    // (f) Addition
    Polynomial operator+(const Polynomial& b) const {
        Polynomial result;

        Node* p = head->link;
        while (p != head) {
            result.InsertTerm(p->coef, p->exp);
            p = p->link;
        }

        p = b.head->link;
        while (p != b.head) {
            result.InsertTerm(p->coef, p->exp);
            p = p->link;
        }

        return result;
    }

    // (g) Subtraction
    Polynomial operator-(const Polynomial& b) const {
        Polynomial result;

        Node* p = head->link;
        while (p != head) {
            result.InsertTerm(p->coef, p->exp);
            p = p->link;
        }

        p = b.head->link;
        while (p != b.head) {
            result.InsertTerm(-p->coef, p->exp);
            p = p->link;
        }

        return result;
    }

    // (h) Multiplication
    Polynomial operator*(const Polynomial& b) const {
        Polynomial result;

        Node* p = head->link;
        while (p != head) {
            Node* q = b.head->link;

            while (q != b.head) {
                int newCoef = p->coef * q->coef;
                int newExp = p->exp + q->exp;

                result.InsertTerm(newCoef, newExp);
                q = q->link;
            }

            p = p->link;
        }

        return result;
    }

    // (i) Evaluate the polynomial at x
    float Evaluate(float x) const {
        float result = 0.0f;
        Node* p = head->link;

        while (p != head) {
            result += p->coef * pow(x, p->exp);
            p = p->link;
        }

        return result;
    }

    // Release nodes remaining in the available-space list
    static void ClearAvailableList() {
        while (avail != nullptr) {
            Node* temp = avail;
            avail = avail->link;
            delete temp;
        }
    }
};

// Initialize the static available-space list
Polynomial::Node* Polynomial::avail = nullptr;

int main() {
    {
        Polynomial P, Q;

        cout << "Enter polynomial P:" << endl;
        cin >> P;

        cout << "Enter polynomial Q:" << endl;
        cin >> Q;

        cout << "\nP = " << P << endl;
        cout << "Q = " << Q << endl;

        cout << "\nP + Q = " << P + Q << endl;
        cout << "P - Q = " << P - Q << endl;
        cout << "P * Q = " << P * Q << endl;

        float x;
        cout << "\nEnter x: ";
        cin >> x;

        cout << "P(" << x << ") = " << P.Evaluate(x) << endl;
        cout << "Q(" << x << ") = " << Q.Evaluate(x) << endl;
    }

    // All Polynomial objects have been destroyed at this point.
    Polynomial::ClearAvailableList();

    return 0;
}
```

### 2.2 各函式設計說明

#### (a) `operator>>`：輸入多項式

讀取項數 `n`，再逐一讀取每項的係數 `c` 與指數 `e`。每讀取一項就呼叫
`InsertTerm(c, e)`，因此輸入資料即使有相同指數，也會自動合併並維持指數降冪排列。

#### (b) `operator<<`：輸出多項式

先走訪鏈結串列計算實際項數，再輸出項數、係數與指數。由於是循環鏈結串列，走訪結束條件必須使用
`p != x.head`，不能使用 `p != nullptr`。

#### (c) Copy Constructor：複製建構子

建立新的 Header Node，再逐一複製來源多項式的項目。這是深層複製（Deep
Copy），兩個物件各自擁有自己的節點，不會共用同一條鏈結串列。

#### (d) Assignment Operator：指定運算子

先檢查是否為自我指定（`this == &a`）。若不是，先將原有項目節點放回
Available List，再逐一複製來源多項式的項目。

#### (e) Destructor：解構子

物件結束生命週期時，將所有項目節點及 Header Node 放回 Available
List，而不是逐一直接釋放。最後由 `ClearAvailableList()`
統一釋放可用空間串列保留的記憶體。

#### (f) Addition：加法

將兩個多項式的所有項目加入結果多項式。`InsertTerm()`
會自動合併相同指數，因此相同次方的係數會相加。

#### (g) Subtraction：減法

先加入第一個多項式，再將第二個多項式的係數取負後加入。相同指數的項目會由
`InsertTerm()` 合併，因此可以完成減法。

#### (h) Multiplication：乘法

使用雙層迴圈，讓第一個多項式的每一項分別乘上第二個多項式的每一項。係數相乘、指數相加，再將結果插入新多項式；若產生相同指數，會自動合併。

#### (i) `Evaluate(float x)`：多項式求值

走訪所有項目，逐項計算：

\[ c_i `\times `{=tex}x\^{e_i} \]

並將結果累加，最後回傳多項式在指定 (x) 值的數值。

### 2.3 輔助函式說明

-   **`GetNode()`**：優先從 Available List 取得節點；若 Available List
    為空，才使用 `new Node` 配置新節點。
-   **`RetNode()`**：將不再使用的節點放回 Available List。
-   **`ClearTerms()`**：回收目前多項式的所有項目節點，但保留 Header
    Node。
-   **`InsertTerm()`**：依照指數降冪插入節點、合併相同指數，並移除係數為
    0 的項目。
-   **`ClearAvailableList()`**：在所有 Polynomial 物件解構後，釋放
    Available List 中保留的節點。

------------------------------------------------------------------------

## 3. 效能分析 (Analysis) (15%)

設第一個多項式有 (m) 個非零項，第二個多項式有 (n)
個非零項。以下分析以本程式的有序循環鏈結串列與 `InsertTerm()` 實作為準。

### 3.1 時間複雜度 (Time Complexity)

`InsertTerm()` 必須從 Header Node
開始搜尋適當插入位置，因此單次插入在最壞情況下需要 (O(k)) 時間，其中 (k)
是目前結果串列的項數。

1.  **建構子 `Polynomial()`**
    -   建立一個 Header Node，並讓其指向自己。
    -   時間複雜度：(O(1))。
2.  **輸入 `operator>>`**
    -   讀取 (n) 個項目，每個項目都呼叫一次 `InsertTerm()`。
    -   最壞情況下，插入第 (i) 個項目需要搜尋 (O(i)) 個節點。
    -   時間複雜度：(O(n\^2))。
3.  **輸出 `operator<<`**
    -   第一次走訪計算項數，第二次走訪輸出項目。
    -   時間複雜度：(O(n))。
4.  **複製建構子**
    -   逐一複製來源多項式的 (n) 個項目，每次插入可能搜尋目前結果串列。
    -   時間複雜度：(O(n\^2))。
5.  **指定運算子**
    -   清除原有項目需要 (O(m))，再逐一插入來源的 (n) 個項目，最壞情況為
        (O(n\^2))。
    -   時間複雜度：(O(m+n\^2))。
6.  **解構子**
    -   每個項目只需走訪一次並放回 Available List。
    -   時間複雜度：(O(n))。
7.  **加法 `operator+`**
    -   將兩個多項式的項目依序插入結果，最多處理 (m+n) 個項目。
    -   每次插入可能搜尋目前結果串列。
    -   時間複雜度：(O((m+n)\^2))。
8.  **減法 `operator-`**
    -   與加法相同，只是第二個多項式的係數取負。
    -   時間複雜度：(O((m+n)\^2))。
9.  **乘法 `operator*`**
    -   雙層迴圈會產生 (m `\times `{=tex}n) 個乘積。
    -   每個乘積都呼叫 `InsertTerm()`，結果最多有 (mn) 個不同指數。
    -   最壞情況下，插入成本為 (O(mn))。
    -   時間複雜度：(O(m^2n^2))。
10. **求值 `Evaluate(float x)`**
    -   走訪所有 (n) 個項目，每個項目計算一次次方。
    -   若將 `pow` 視為單次常數時間操作，時間複雜度為 (O(n))。

### 3.2 空間複雜度 (Space Complexity)

1.  **多項式本身**
    -   每個非零項使用一個節點，另外有一個 Header Node。
    -   空間複雜度：(O(n))。
2.  **Available-space List**
    -   保存已回收、等待重複使用的節點。
    -   若累積回收 (r) 個節點，額外空間為 (O(r))。
3.  **加法與減法**
    -   結果最多包含 (m+n) 個不同指數的項目。
    -   空間複雜度：(O(m+n))。
4.  **乘法**
    -   最多產生 (m `\times `{=tex}n)
        個乘積項目；合併相同指數後，實際項數可能較少。
    -   空間複雜度上限：(O(mn))。
5.  **求值**
    -   只使用固定數量的指標與浮點數變數。
    -   額外空間複雜度：(O(1))。

------------------------------------------------------------------------

## 4. 測試與驗證 (Testing and Proving) (15%)

以下測試涵蓋輸入、輸出、複製建構子、指定運算子、加法、減法、乘法、求值，以及相同指數合併與零係數移除等情況。

### 4.1 基本運算測試

測試多項式：

\[ P(x)=5x\^3+2x+1 \]

\[ Q(x)=4x\^2+3 \]

輸入資料：

``` text
3 5 3 2 1 1 0
2 4 2 3 0
```

預期結果：

\[ P(x)+Q(x)=5x^3+4x^2+2x+4 \]

\[ P(x)-Q(x)=5x^3-4x^2+2x-2 \]

\[ P(x)Q(x)=20x^5+23x^3+4x\^2+6x+3 \]

當 (x=2)：

\[ P(2)=5(2\^3)+2(2)+1=45 \]

\[ Q(2)=4(2\^2)+3=19 \]

### 4.2 單元測試程式

以下測試函式可加入同一個 `.cpp` 檔案中，並在 `main()`
中呼叫。測試程式使用題目指定的輸入與輸出格式，並以輸出字串及求值結果進行驗證。

``` cpp
#include <cassert>
#include <sstream>

void RunTests() {
    cout << "=== 開始測試與驗證 ===" << endl;

    // Test 1: Input and output
    Polynomial p1, p2;

    stringstream inputP("3 5 3 2 1 1 0");
    stringstream inputQ("2 4 2 3 0");

    inputP >> p1;
    inputQ >> p2;

    stringstream outputP, outputQ;
    outputP << p1;
    outputQ << p2;

    assert(outputP.str() == "3 5 3 2 1 1 0");
    assert(outputQ.str() == "2 4 2 3 0");

    cout << "Test 1: Input and output passed." << endl;

    // Test 2: Addition
    Polynomial sum = p1 + p2;

    stringstream outputSum;
    outputSum << sum;

    assert(outputSum.str() == "4 5 3 4 2 2 1 4 0");

    cout << "Test 2: Addition passed." << endl;

    // Test 3: Subtraction
    Polynomial diff = p1 - p2;

    stringstream outputDiff;
    outputDiff << diff;

    assert(outputDiff.str() == "4 5 3 -4 2 2 1 -2 0");

    cout << "Test 3: Subtraction passed." << endl;

    // Test 4: Multiplication
    Polynomial product = p1 * p2;

    stringstream outputProduct;
    outputProduct << product;

    assert(outputProduct.str() ==
           "5 20 5 23 3 4 2 6 1 3 0");

    cout << "Test 4: Multiplication passed." << endl;

    // Test 5: Evaluation
    assert(p1.Evaluate(2.0f) == 45.0f);
    assert(p2.Evaluate(2.0f) == 19.0f);

    cout << "Test 5: Evaluation passed." << endl;

    // Test 6: Copy constructor
    Polynomial copied(p1);

    stringstream outputCopy;
    outputCopy << copied;

    assert(outputCopy.str() == "3 5 3 2 1 1 0");

    cout << "Test 6: Copy constructor passed." << endl;

    // Test 7: Assignment operator
    Polynomial assigned;
    assigned = p2;

    stringstream outputAssigned;
    outputAssigned << assigned;

    assert(outputAssigned.str() == "2 4 2 3 0");

    cout << "Test 7: Assignment operator passed." << endl;

    // Test 8: Same exponent combination and zero removal
    Polynomial test;
    stringstream inputTest("4 3 2 5 2 -8 2 6 0");

    inputTest >> test;

    stringstream outputTest;
    outputTest << test;

    // 3x^2 + 5x^2 - 8x^2 = 0, so x^2 is removed.
    assert(outputTest.str() == "1 6 0");

    cout << "Test 8: Term combination and zero removal passed." << endl;

    cout << "=== 所有單元測試通過！ ===" << endl;
}
```

> 注意：上面的測試程式需要與前述 `Polynomial`
> 類別放在同一個程式檔案中。若要使用這個 `RunTests()`
> 作為主測試入口，請將原本的 `main()` 改為呼叫
> `RunTests()`，並確保所有測試物件離開作用範圍後再呼叫
> `Polynomial::ClearAvailableList()`。

------------------------------------------------------------------------

## 5. 效能量測 (Measuring) (10%)

本節使用 C++ `<chrono>`
函式庫量測多項式加法、乘法與求值的執行時間。由於本題使用循環鏈結串列，而且
`InsertTerm()`
每次都可能走訪目前的結果串列，因此加法與乘法的實際執行時間會受到項數及插入位置影響。

### 5.1 效能量測程式

將以下函式加入程式中，並在 `main()`
中呼叫。量測乘法時使用較小的項數，避免大量節點插入造成測試時間過長。

``` cpp
#include <chrono>

void MeasurePerformance() {
    using namespace chrono;

    cout << "=== 開始效能量測 ===" << endl;

    const int numTerms = 1000;
    Polynomial polyA, polyB;

    // Build two polynomials with 1000 terms each.
    // Their exponents are inserted in decreasing order.
    for (int i = numTerms; i > 0; i--) {
        stringstream termA, termB;
        // The input values are generated directly below
        // through the input operator.
    }

    // Generate input data for the two polynomials.
    stringstream inputA, inputB;

    inputA << numTerms;
    inputB << numTerms;

    for (int i = numTerms; i > 0; i--) {
        inputA << " " << 1 << " " << i * 2;
        inputB << " " << 2 << " " << i * 2 - 1;
    }

    inputA >> polyA;
    inputB >> polyB;

    // 1. Measure addition
    auto startAdd = high_resolution_clock::now();
    Polynomial sumPoly = polyA + polyB;
    auto endAdd = high_resolution_clock::now();

    duration<double, milli> addTime = endAdd - startAdd;

    cout << "Addition time (1000 + 1000 terms): "
         << addTime.count() << " ms" << endl;

    // 2. Measure evaluation
    auto startEval = high_resolution_clock::now();
    volatile float evalResult = sumPoly.Evaluate(1.001f);
    auto endEval = high_resolution_clock::now();

    duration<double, milli> evalTime = endEval - startEval;

    cout << "Evaluation time: "
         << evalTime.count() << " ms" << endl;

    // 3. Measure multiplication with smaller polynomials
    Polynomial smallA, smallB;

    stringstream smallInputA, smallInputB;

    const int smallTerms = 100;

    smallInputA << smallTerms;
    smallInputB << smallTerms;

    for (int i = smallTerms; i > 0; i--) {
        smallInputA << " " << 1 << " " << i;
        smallInputB << " " << 1 << " " << i;
    }

    smallInputA >> smallA;
    smallInputB >> smallB;

    auto startMult = high_resolution_clock::now();
    Polynomial multPoly = smallA * smallB;
    auto endMult = high_resolution_clock::now();

    duration<double, milli> multTime = endMult - startMult;

    cout << "Multiplication time (100 * 100 terms): "
         << multTime.count() << " ms" << endl;

    cout << "=== 效能量測完成 ===" << endl;
}
```

### 5.2 量測方式與結果紀錄

使用 `high_resolution_clock::now()` 記錄運算開始與結束的時間，再以
`duration<double, milli>` 計算毫秒數。

  量測項目   測試資料            記錄內容
  ---------- ------------------- --------------------
  加法       1000 項 + 1000 項   實際執行時間（ms）
  求值       加法結果多項式      實際執行時間（ms）
  乘法       100 項 × 100 項     實際執行時間（ms）

實際量測結果會因電腦
CPU、編譯器、最佳化設定及系統負載而有所不同，因此應以實際執行程式所顯示的數值填寫，不預先假設固定的毫秒數。

------------------------------------------------------------------------

## 6. 心得討論 (10%)

1.  **資料結構選擇的優缺點**：
    -   本次作業使用帶有 Header Node
        的循環鏈結串列表示多項式。每個非零項只需要一個節點，因此適合儲存項數較少、指數間隔較大的稀疏多項式。
    -   循環鏈結串列的最後一個節點會指回 Header Node，因此不需要使用
        `nullptr` 作為多項式走訪的結束條件。Header Node
        也能讓空串列與一般串列使用一致的操作方式。
    -   缺點是每個節點都需要額外的指標空間，而且無法像陣列一樣直接透過索引存取指定項目。若要尋找或插入某個指數，通常需要從頭走訪串列。
2.  **Available-space List 與記憶體管理**：
    -   本題要求使用 Available-space List 管理已刪除的節點。透過
        `GetNode()` 與 `RetNode()`，節點可以被重複利用，減少頻繁呼叫
        `new` 和 `delete` 的次數。
    -   解構子會將多項式的項目節點及 Header Node
        放回可用空間串列，而不是直接釋放。程式最後再使用
        `ClearAvailableList()`
        釋放整個可用空間串列，避免保留的記憶體一直無法回收。
    -   複製建構子與指定運算子也必須正確處理節點所有權。使用深層複製可避免不同
        Polynomial
        物件共用同一組節點，降低重複回收或資料互相影響的問題。
3.  **多項式運算與效能改善方向**：
    -   加法與減法透過 `InsertTerm()`
        合併相同指數，乘法則使用雙層迴圈產生所有項目的乘積，再將相同指數的項目合併。這種設計容易理解，也能維持結果的指數降冪順序。
    -   由於每次 `InsertTerm()`
        都可能走訪整條結果串列，因此當項數增加時，加法、減法及乘法的執行時間會明顯上升。
    -   未來可以改用雙指標同步走訪兩個已排序的鏈結串列，改善加法與減法的效率；乘法也可以考慮使用暫存表或其他索引結構先累計相同指數的係數，再建立最後的結果串列。

------------------------------------------------------------------------

## 結論

本次完成了以 C++ 類別實作的 Polynomial ADT，並依照題目要求使用 Circular
Linked List、Header Node 與 Available-space
List。程式實作了輸入、輸出、複製建構子、指定運算子、解構子、多項式加法、減法、乘法及求值等功能。

透過這次實作，可以了解循環鏈結串列的節點連結方式、可用空間串列的節點回收概念，以及運算子多載與動態記憶體管理在抽象資料型態中的應用。
