# 41443151
資料結構作業三：鏈結串列與多項式

### 解題說明

作業二用陣列存多項式，這次改成用節點串起來。每項還是分成係數和指數，例如 3x² 存成 `(3, 2)`。

1. **ChainNode** 存資料和指向下一個節點的 `link`。
2. **Chain** 用 `first` 和 `last` 記住首尾。先加入 10，再加入 20，串列就變成 `10 → 20 → nullptr`。
3. **ChainIterator** 從 `Begin()` 開始，先用 `*xHere` 印出 10，再用 `++xHere` 移到 20。下一次前進會走到 `nullptr`，這時就等於 `End()`。
4. **Polynomial** 依指數由大到小排列。以 3x² + 2x + 1 為例，節點順序是 `header → (3, 2) → (2, 1) → (1, 0) → header`。如果需要一般單向串列的表示，可以用 `ToChain()` 把這三項依序複製出來。

### 程式實作

```cpp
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
        // 從頭找插入位置。previous 要停在新項的前面。
        Node* previous = header;
        while (previous->link != header && previous->link->term.exp > exp) {
            previous = previous->link;
        }
        Node* current = previous->link;
        if (current == header || current->term.exp != exp) {
            previous->link = new Node{{coef, exp}, current};
            return;
        }
        // 同次方先相加，像 2x 加上 -2x 就把該節點刪掉。
        current->term.coef += coef;
        if (current->term.coef == T{}) {
            previous->link = current->link;
            if (current == tail) {
                tail = previous;
            }
            delete current;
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
        // 指數相同就加係數。某一邊走完後，接著取另一邊的項。
        while (a != header || b != other.header) {
            if (a != header && b != other.header && a->term.exp == b->term.exp) {
                T coef = a->term.coef;
                coef += b->term.coef;
                result.Append({coef, a->term.exp});
                a = a->link;
                b = b->link;
            } else if (b == other.header || (a != header && a->term.exp > b->term.exp)) {
                result.Append(a->term);
                a = a->link;
            } else {
                result.Append(b->term);
                b = b->link;
            }
        }
        return result;
    }
    Polynomial Mult(const Polynomial& other) const {
        Polynomial result;
        if (other.tail == other.header) {
            return result;
        }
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
        if (!(in >> count) || count < 0) {
            in.setstate(std::ios::failbit);
            return in;
        }
        // 先用暫存物件讀入完整資料，成功後才替換原本的多項式。
        Polynomial temporary;
        for (int i = 0; i < count; ++i) {
            T coef;
            int exp;
            if (!(in >> coef >> exp) || exp < 0) {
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
    Chain<int> x;
    x.InsertBack(10);
    x.InsertBack(20);
    Chain<int>::iterator xHere = x.Begin();
    Chain<int>::iterator xEnd = x.End();
    std::cout << "Chain:";
    while (xHere != xEnd) {
        std::cout << ' ' << *xHere;
        ++xHere;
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
```

以下用 A = 3x² + 2x + 1、B = x − 1 說明程式怎麼算。

**加法**先比較兩邊的指數。A 的第一項是二次項，B 的第一項是一次項，所以先放入 3x²。接著一次項是 `2 + 1 = 3`，常數項是 `1 + (−1) = 0`，最後留下 3x² + 3x。

**乘法**共有 3 × 2 = 6 組。每一組把係數相乘、指數相加，再交給 `NewTerm()` 插入或合併。

| A 的項 | 乘上 x | 乘上 −1 |
| --- | --- | --- |
| 3x² | 3x³ | −3x² |
| 2x | 2x² | −2x |
| 1 | x | −1 |

二次項的係數是 `−3 + 2 = −1`，一次項是 `−2 + 1 = −1`，所以結果是 3x³ − x² − x − 1。

**求值**就是把各項算完再加起來。代入 x = 2 時，A 是 `3 × 2 × 2 + 2 × 2 + 1 = 17`，B 是 `2 − 1 = 1`。常數項的指數是 0，直接把係數加進去。

### 效能分析

令 m、n 分別為 A、B 的非零項數，E 為求值時最大的指數。空間包含運算結果。

| 功能 | 時間複雜度 | 額外空間 |
| --- | --- | --- |
| `InsertBack()` | O(1)，尾指標直接接上新節點 | O(1) |
| `Add()` | O(m + n + 1)，兩邊各走一次 | O(m + n + 1) |
| `Mult()` | 最壞 O((mn + 1)²)，每次配對後可能要從頭找合併位置 | O(mn + 1) |
| `Eval()` | O(1 + m(E + 1))，每項依指數重複乘上 x | O(1) |

上面的範例有 6 組相乘，合併後是 4 項。求 A(2) 時實際乘了 `2 + 1 + 0 = 3` 次 x。指數越大，求值迴圈執行的次數就越多。

### 測試與驗證

第一行的 `3` 代表 A 有三項，後面依序輸入係數與指數。第二行同樣輸入 B，第三行輸入要代入的 x。項數和指數都要是非負整數，零多項式可以直接輸入 `0`。

```text
3 3 2 2 1 1 0
2 1 1 -1 0
2
```

實際輸出如下。

```text
Chain: 10 20
A(x) = 3x^2+2x+1
B(x) = 1x-1
A + B = 3x^2+3x
A * B = 3x^3-1x^2-1x-1
A(2) = 17
B(2) = 1
```

| 測試內容 | 預期結果 | 實際輸出 |
| --- | --- | --- |
| x 加上 −x | 0 | `0` |
| 0 乘上 3x² | 0 | `0` |
| 常數 5 代入 x = 0 | 5 | `5` |
| (x + 1)(x − 1) | x² − 1 | `1x^2-1` |
| A 輸入 `4 2 0 3 2 -2 0 4 2` | 7x²，常數項抵消 | `7x^2` |
| (−2x³ + 4x)(2x² − 3) | −4x⁵ + 14x³ − 12x | `-4x^5+14x^3-12x` |

輸出會把係數 1 也印出來，所以 `1x^2` 就是 x²。這幾組測試都用小整數。

#### 效能量測

用 MSVC 編譯後，讓 A 和 B 都等於 1 + x + … + xⁿ⁻¹，代入 x = 1。每種項數先跑一次，再用 PowerShell 的 `Measure-Command` 量 5 次，取中位數。

| 每個多項式的項數 n | 相乘配對數 n² | 完整執行時間中位數（ms） |
| --- | --- | --- |
| 10 | 100 | 15.90 |
| 50 | 2,500 | 17.69 |
| 100 | 10,000 | 18.80 |
| 200 | 40,000 | 32.13 |

量到的時間包含啟動程式、輸入、運算和輸出。10 項和 50 項相差約 1.8 ms，這段差距也包含啟動和輸入輸出的時間。

### 心得討論

環狀串列這裡最容易搞混的是什麼時候停。印出 10 和 20 時，走到空指標就結束。多項式的最後一項接回 `header`，所以走訪到 `header` 就要停，繼續走會從第一項再算一次。

乘法可以用 `(x + 1)(x − 1)` 檢查。先算到 −x，後面再加上 x，這時一次項的係數變成 0，要把那個節點接掉。如果刪的是尾項，也要一起更新尾指標，之後加入常數 −1 才能接在正確的位置。
