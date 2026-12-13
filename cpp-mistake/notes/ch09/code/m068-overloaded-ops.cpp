// 正確寫法：對應原書 Ch9 §9.8 Mistake 68 / Listing 9.21（補齊混型 operator+ 多載），並對照 explicit 建構子
#include <iostream>
#include <type_traits>

class Complex {
private:
    double real;
    double imag;
public:
    static inline int ctor_count = 0;
    static inline int dtor_count = 0;

    Complex(double real, double imag = 0) : real(real), imag(imag) {
        ++ctor_count;
        std::cout << "  [ctor #" << ctor_count << "] Complex(" << real << ", " << imag << ")\n";
    }
    ~Complex() {
        ++dtor_count;
        std::cout << "  [dtor #" << dtor_count << "] ~Complex(" << real << ", " << imag << ")\n";
    }
    double getReal() const { return real; }
    double getImag() const { return imag; }
};

// 完整提供三組合法多載（C++ 規定至少一個參數為使用者自訂型別）
const Complex operator+(const Complex& lhs, const Complex& rhs) {
    return Complex(lhs.getReal() + rhs.getReal(), lhs.getImag() + rhs.getImag());
}
const Complex operator+(const Complex& lhs, double rhs) {
    return Complex(lhs.getReal() + rhs, lhs.getImag());
}
const Complex operator+(double lhs, const Complex& rhs) {
    return Complex(lhs + rhs.getReal(), rhs.getImag());
}

// 補充對照：若型別根本不該允許隱式轉換，應於建構子標記 explicit
class ExplicitComplex {
private:
    double real;
    double imag;
public:
    explicit ExplicitComplex(double real, double imag = 0) : real(real), imag(imag) {}
    double getReal() const { return real; }
    double getImag() const { return imag; }
};

static_assert(std::is_convertible_v<double, Complex>);
static_assert(!std::is_convertible_v<double, ExplicitComplex>);

int main() {
    {
        std::cout << "1) Complex c1(2.2);\n";
        Complex c1(2.2);

        std::cout << "2) Complex c2 = c1 + 3.14159;  // 直接呼叫 operator+(const Complex&, double)\n";
        Complex c2 = c1 + 3.14159;

        std::cout << "3) Complex c3 = 2.71828 + c1;  // 直接呼叫 operator+(double, const Complex&)\n";
        Complex c3 = 2.71828 + c1;

        std::cout << "4) Complex c4 = 2.71828 + 3.14159;\n";
        Complex c4 = 2.71828 + 3.14159;

        std::cout << "結果："
                  << "c1=" << c1.getReal() << ", c2=" << c2.getReal()
                  << ", c3=" << c3.getReal() << ", c4=" << c4.getReal() << '\n';
        std::cout << "--- 離開作用域，解構具名物件 ---\n";
    }
    std::cout << "總計：ctor = " << Complex::ctor_count
              << ", dtor = " << Complex::dtor_count << '\n';
    return 0;
}
