#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>
template<class T> class Chain;
template<class T> class ChainIterator;
template<class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
    T data;
    ChainNode* link;
public:
    explicit ChainNode(const T& value, ChainNode* next = nullptr)
        : data(value), link(next) {}
};
template<class T>
class ChainIterator {
    friend class Chain<T>;
    const ChainNode<T>* current;
    explicit ChainIterator(const ChainNode<T>* node) : current(node) {}
public:
    const T& operator*() const { return current->data; }
    ChainIterator& operator++() {
        current = current->link;
        return *this;
    }
    bool operator!=(const ChainIterator& other) const {
        return current != other.current;
    }
};
template<class T>
class Chain {
    ChainNode<T>* first = nullptr;
    ChainNode<T>* last = nullptr;
public:
    using iterator = ChainIterator<T>;
    Chain() = default;
    Chain(const Chain& other) : Chain() {
        for (iterator it = other.Begin(); it != other.End(); ++it) {
            InsertBack(*it);
        }
    }
    Chain& operator=(const Chain&) = delete;
    ~Chain() {
        while (first != nullptr) {
            ChainNode<T>* old = first;
            first = first->link;
            delete old;
        }
    }
    iterator Begin() const { return iterator(first); }
    iterator End() const { return iterator(nullptr); }
    void InsertBack(const T& value) {
        ChainNode<T>* node = new ChainNode<T>(value);
        if (last == nullptr) {
            first = node;
        } else {
            last->link = node;
        }
        last = node;
    }
};
template<class T>
class Polynomial {
public:
    struct Term {
        T coef;
        int exp;
    };
private:
    struct Node {
        Term term;
        Node* link;
    };
    // header 不存有效項。走回 header 就代表走完一圈。
    Node* header = new Node{{T{}, -1}, nullptr};
    Node* tail = header;
    // 已知新項的指數小於尾項，可直接接在尾端。
    void Append(const Term& term) {
        if (term.coef != T{}) {
            Node* node = new Node{term, header};
            tail->link = node;
            tail = node;
        }
    }
public:
    Polynomial() { header->link = header; }
    Polynomial(const Polynomial& other) : Polynomial() {
        for (const Node* node = other.header->link; node != other.header;
             node = node->link) {
            Append(node->term);
        }
    }
    Polynomial& operator=(const Polynomial&) = delete;
    ~Polynomial() {
        Clear();
        delete header;
    }
    void Clear() {
        // 逐一刪除資料節點，保留 header 表示空多項式。
        while (header->link != header) {
            Node* old = header->link;
            header->link = old->link;
            delete old;
        }
        tail = header;
    }
    void NewTerm(const T& coef, int exp) {
        if (exp < 0 || coef == T{}) {
            return;
        }
        if (tail == header || exp < tail->term.exp) {
            Append({coef, exp});
            return;
        }
        // 停在第一個指數小於或等於 exp 的位置。
        Node* previous = header;
        Node* current = header->link;
        while (current != header && current->term.exp > exp) {
            previous = current;
            current = current->link;
        }
        if (current != header && current->term.exp == exp) {
            current->term.coef += coef;
            if (current->term.coef == T{}) {
                previous->link = current->link;
                if (current == tail) {
                    tail = previous;
                }
                delete current;
            }
        } else {
            previous->link = new Node{{coef, exp}, current};
        }
    }
    // 轉成一般單向鏈結的多項式表示，供 ChainIterator 走訪。
    Chain<Term> ToChain() const {
        Chain<Term> terms;
        for (const Node* node = header->link; node != header; node = node->link) {
            terms.InsertBack(node->term);
        }
        return terms;
    }
    Polynomial Add(const Polynomial& other) const {
        Polynomial result;
        const Node* a = header->link;
        const Node* b = other.header->link;
        // 像合併兩個已排序的串列，指數較大的項先放進結果。
        while (a != header && b != other.header) {
            if (a->term.exp > b->term.exp) {
                result.Append(a->term);
                a = a->link;
            } else if (a->term.exp < b->term.exp) {
                result.Append(b->term);
                b = b->link;
            } else {
                T coef = a->term.coef;
                coef += b->term.coef;
                result.Append({coef, a->term.exp});
                a = a->link;
                b = b->link;
            }
        }
        for (; a != header; a = a->link) {
            result.Append(a->term);
        }
        for (; b != other.header; b = b->link) {
            result.Append(b->term);
        }
        return result;
    }
    Polynomial Mult(const Polynomial& other) const {
        Polynomial result;
        if (other.tail == other.header) {
            return result;
        }
        // 係數相乘、指數相加，交給 NewTerm 合併相同次方。
        for (const Node* a = header->link; a != header; a = a->link) {
            for (const Node* b = other.header->link; b != other.header; b = b->link) {
                if (a->term.exp > std::numeric_limits<int>::max() - b->term.exp) {
                    throw std::overflow_error("Product exponent is too large");
                }
                result.NewTerm(a->term.coef * b->term.coef, a->term.exp + b->term.exp);
            }
        }
        return result;
    }
    T Eval(const T& x) const {
        T sum{};
        for (const Node* node = header->link; node != header; node = node->link) {
            // 一項的值等於係數乘上 exp 次 x。
            T value = node->term.coef;
            for (int i = 0; i < node->term.exp; ++i) {
                value *= x;
            }
            sum += value;
        }
        return sum;
    }
    friend std::istream& operator>>(std::istream& in, Polynomial& p) {
        int count;
        if (!(in >> count)) {
            return in;
        }
        if (count < 0) {
            in.setstate(std::ios::failbit);
            return in;
        }
        // 先用暫存物件讀入完整資料，成功後才替換原本的多項式。
        Polynomial temporary;
        for (int i = 0; i < count; ++i) {
            T coef;
            int exp;
            if (!(in >> coef >> exp)) {
                return in;
            }
            if (exp < 0) {
                in.setstate(std::ios::failbit);
                return in;
            }
            temporary.NewTerm(coef, exp);
        }
        std::swap(p.header, temporary.header);
        std::swap(p.tail, temporary.tail);
        return in;
    }
    friend std::ostream& operator<<(std::ostream& out, const Polynomial& p) {
        if (p.tail == p.header) {
            return out << 0;
        }
        for (const Node* node = p.header->link; node != p.header; node = node->link) {
            const Term& term = node->term;
            if (node != p.header->link && term.coef > T{}) {
                out << '+';
            }
            out << term.coef;
            if (term.exp > 0) {
                out << 'x';
                if (term.exp > 1) {
                    out << '^' << term.exp;
                }
            }
        }
        return out;
    }
};
int main() {
    // 題目指定的 iterator 宣告及走訪方式。
    Chain<int> x;
    x.InsertBack(10);
    x.InsertBack(20);
    Chain<int>::iterator xHere = x.Begin();
    Chain<int>::iterator xEnd = x.End();
    std::cout << "Chain:";
    for (; xHere != xEnd; ++xHere) {
        std::cout << ' ' << *xHere;
    }
    std::cout << '\n';
    Polynomial<double> a;
    Polynomial<double> b;
    double value;
    if (!(std::cin >> a >> b >> value)) {
        std::cerr << "Invalid input. Enter A, B, then the value of x.\n";
        return 1;
    }
    try {
        Polynomial<double> sum = a.Add(b);
        Polynomial<double> product = a.Mult(b);
        std::cout << "A(x) = " << a << '\n'
                  << "B(x) = " << b << '\n'
                  << "A + B = " << sum << '\n'
                  << "A * B = " << product << '\n'
                  << "A(" << value << ") = " << a.Eval(value) << '\n'
                  << "B(" << value << ") = " << b.Eval(value) << '\n';
    } catch (const std::overflow_error& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
