// ⚠ 錯誤示範：對應原書 Ch9 §9.8 Mistake 68 / Listing 9.20（加入建構／解構計數器實測）
#include <iostream>

class Complex {
private:
    double real;
    double imag;
public:
    static inline int ctor_count = 0;
    static inline int dtor_count = 0;

    // 隱式轉換建構子：允許 double 靜默轉成 Complex(d, 0)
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

// 僅提供 Complex + Complex 版本，混型運算被迫觸發隱式轉換暫時物件
const Complex operator+(const Complex& lhs, const Complex& rhs) {
    return Complex(lhs.getReal() + rhs.getReal(), lhs.getImag() + rhs.getImag());
}

int main() {
    {
        std::cout << "1) Complex c1(2.2);\n";
        Complex c1(2.2);

        std::cout << "2) Complex c2 = c1 + 3.14159;  // ⚠ 3.14159 隱式轉換建構暫時物件\n";
        Complex c2 = c1 + 3.14159;

        std::cout << "3) Complex c3 = 2.71828 + c1;  // ⚠ 2.71828 隱式轉換建構暫時物件\n";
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
