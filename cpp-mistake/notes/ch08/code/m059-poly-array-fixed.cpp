// 正確示範：以函式樣板保留精確型別（原書 Listing 8.20）＋ Modern C++ std::array 與智慧指標多型容器
#include <array>
#include <iostream>
#include <memory>
#include <vector>

const int SIZE = 4;

class B {
private:
    int n;
public:
    B(int n = 0) : n(n) {}
    ~B() { std::cout << "destroying B\n"; }
    int getN() const { return n; }
};

class D : public B {
    int m;
public:
    D() : B(1), m(2) {}
    ~D() { std::cout << "destroying D\n"; }
};

// 函式樣板：編譯期依實際元素型別 T 各自具現化，步幅永遠等於 sizeof(T)
template <typename T>
void printArray(const T a[]) {
    for (int i = 0; i < SIZE; ++i)
        std::cout << a[i].getN() << '\n';
}

template <typename T>
void deleteArray(const T a[]) {
    delete[] a;
}

// Modern C++ 方案 A：同質固定長度陣列使用 std::array（不同元素型別無法隱式轉換）
template <typename T, std::size_t N>
void printStdArray(const std::array<T, N>& arr) {
    for (const auto& elem : arr)
        std::cout << elem.getN() << ' ';
    std::cout << '\n';
}

// Modern C++ 方案 B：若真的需要異質多型容器，存基底智慧指標（搭配 virtual 解構子）
class PolyBase {
protected:
    int n;
public:
    explicit PolyBase(int n = 0) : n(n) {}
    virtual ~PolyBase() = default;
    virtual int value() const { return n; }
};

class PolyDerived : public PolyBase {
    int m;
public:
    PolyDerived(int n, int m) : PolyBase(n), m(m) {}
    int value() const override { return n * 10 + m; }
};

int main() {
    std::cout << "=== 1. 原書 Listing 8.20：函式樣板 ===\n";
    B* bs = new B[SIZE];
    printArray(bs);
    deleteArray(bs);

    D* ds = new D[SIZE];
    printArray(ds);
    deleteArray(ds);

    std::cout << "=== 2. Modern C++：std::array<D, SIZE> ===\n";
    std::array<D, SIZE> dArr{};
    printStdArray(dArr);

    std::cout << "=== 3. 真正異質多型容器：std::vector<std::unique_ptr<PolyBase>> ===\n";
    std::vector<std::unique_ptr<PolyBase>> poly;
    poly.push_back(std::make_unique<PolyBase>(7));
    poly.push_back(std::make_unique<PolyDerived>(3, 5));
    for (const auto& p : poly)
        std::cout << p->value() << ' ';
    std::cout << '\n';

    return 0;
}
