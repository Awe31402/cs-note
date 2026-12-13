// 正確寫法：對應原書 Listing 9.17（修正 Return 拼字，並依 Recommendations 讓後置呼叫前置）
#include <iostream>

class Complex {
private:
    double real;
    double imag;
public:
    static int copyCtorCount;
    static int dtorCount;

    Complex(double real = 0.0, double imag = 0.0) : real(real), imag(imag) {}
    Complex(const Complex& o) : real(o.real), imag(o.imag) { ++copyCtorCount; }
    ~Complex() { ++dtorCount; }

    Complex& operator++();
    const Complex operator++(int);
    Complex& operator+=(int);
    friend std::ostream& operator<<(std::ostream&, const Complex&);
};

int Complex::copyCtorCount = 0;
int Complex::dtorCount = 0;

// 前置遞增：以 operator+= 實作，回傳更新後的自身參考（零複製）
Complex& Complex::operator++() {
    return *this += 1;
}

// 後置遞增：先備份舊值，透過前置 ++(*this) 更新，再回傳 const 舊值副本（禁止 cpx++++）
const Complex Complex::operator++(int) {
    Complex temp(*this);
    ++(*this);
    return temp;
}

// 所有遞增邏輯集中在 operator+= 一處
Complex& Complex::operator+=(int n) {
    real += n;
    return *this;
}

std::ostream& operator<<(std::ostream& out, const Complex& c) {
    out << '(' << c.real << ", " << c.imag << ')';
    return out;
}

int main() {
    std::cout << "=== 1. 語意驗證（對應原書 Listing 9.17）===\n";
    Complex cpx(2.2, -1);
    Complex oldVal = cpx++;          // 先回傳舊值 (2.2, -1)，再把 cpx 變成 (3.2, -1)
    std::cout << "cpx++ 回傳舊值 = " << oldVal << "，目前 cpx = " << cpx << '\n';

    // cpx++++;                      // 編譯錯誤：const Complex 無法呼叫非 const operator++(int)

    ++cpx;                           // (4.2, -1)
    ++++cpx;                         // 兩次都作用於同一個參考，正確變成 (6.2, -1)
    std::cout << "++cpx 與 ++++cpx 後 cpx = " << cpx << '\n';

    std::cout << "\n=== 2. 效能比較：迴圈 5 次的前置 vs 後置暫時物件開銷 ===\n";
    Complex counter(0.0, 0.0);

    Complex::copyCtorCount = 0;
    Complex::dtorCount = 0;
    for (int i = 0; i < 5; ++i) {
        ++counter;
    }
    std::cout << "前置 ++counter（5 次）：copyCtor=" << Complex::copyCtorCount
              << ", dtor=" << Complex::dtorCount << '\n';

    Complex::copyCtorCount = 0;
    Complex::dtorCount = 0;
    for (int i = 0; i < 5; ++i) {
        counter++;
    }
    std::cout << "後置 counter++（5 次）：copyCtor=" << Complex::copyCtorCount
              << ", dtor=" << Complex::dtorCount << '\n';
    return 0;
}
