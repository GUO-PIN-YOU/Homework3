#include <iostream>
#include <cmath>
using namespace std;

class Polynomial {
private:

    // Node structure
    struct Node {
        int coef;
        int exp;
        Node* link;
    };

    Node* head;
    static Node* avail;

    // Get a node from available-space list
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

    // Return a node to available-space list
    static void RetNode(Node* p) {
        p->link = avail;
        avail = p;
    }

    // Clear all terms
    void ClearTerms() {
        Node* p = head->link;

        while (p != head) {
            Node* temp = p;
            p = p->link;
            RetNode(temp);
        }

        head->link = head;
    }

    // Insert term in decreasing exponent order
    void InsertTerm(int c, int e) {
        if (c == 0)
            return;

        Node* prev = head;
        Node* curr = head->link;

        while (curr != head && curr->exp > e) {
            prev = curr;
            curr = curr->link;
        }

        // Combine terms with same exponent
        if (curr != head && curr->exp == e) {
            curr->coef += c;

            // Remove node if coefficient is zero
            if (curr->coef == 0) {
                prev->link = curr->link;
                RetNode(curr);
            }

            return;
        }

        // Create new node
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
            os << " " << p->coef
               << " " << p->exp;

            p = p->link;
        }

        return os;
    }

    // (c) Copy Constructor
    Polynomial(const Polynomial& a) {
        head = GetNode();
        head->link = head;

        Node* p = a.head->link;

        while (p != a.head) {
            InsertTerm(p->coef, p->exp);
            p = p->link;
        }
    }

    // (d) Assignment Operator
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

    // (i) Evaluate
    float Evaluate(float x) const {
        float result = 0.0f;

        Node* p = head->link;

        while (p != head) {
            result += p->coef * pow(x, p->exp);
            p = p->link;
        }

        return result;
    }

    // Release all unused nodes at program termination
    static void ClearAvailableList() {
        while (avail != nullptr) {
            Node* temp = avail;
            avail = avail->link;
            delete temp;
        }
    }
};

// Initialize available-space list
Polynomial::Node* Polynomial::avail = nullptr;


// Main function
int main() {

    {
        Polynomial P, Q;

        // Input
        cout << "Enter polynomial P:" << endl;
        cin >> P;

        cout << "Enter polynomial Q:" << endl;
        cin >> Q;

        // Output
        cout << "\nP = " << P << endl;
        cout << "Q = " << Q << endl;

        // Addition
        cout << "\nP + Q = " << P + Q << endl;

        // Subtraction
        cout << "P - Q = " << P - Q << endl;

        // Multiplication
        cout << "P * Q = " << P * Q << endl;

        // Evaluation
        float x;

        cout << "\nEnter x: ";
        cin >> x;

        cout << "P(" << x << ") = "
             << P.Evaluate(x) << endl;

        cout << "Q(" << x << ") = "
             << Q.Evaluate(x) << endl;
    }

    // Free unused nodes after all polynomial objects are destroyed
    Polynomial::ClearAvailableList();

    return 0;
}