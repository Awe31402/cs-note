// 對照實驗：命名區域變數回傳（NRVO，原書 Listing 9.7）vs 直接回傳暫時物件（RVO / C++17 強制複製省略，原書 Listing 9.10）
// 請分別以以下指令測試 g++ 11.4.0 的實際建構子呼叫次數：
//   1. g++ -std=c++14 -Wall -Wextra -O0 -g -fno-elide-constructors m063-rvo-compare.cpp
//   2. g++ -std=c++20 -Wall -Wextra -O0 -g -fno-elide-constructors m063-rvo-compare.cpp
//   3. g++ -std=c++20 -Wall -Wextra -O0 -g m063-rvo-compare.cpp
#include <iostream>

class Complex {
private:
    double real;
    double imag;
public:
    // 一般建構子印出 x
    Complex(double r, double i) : real(r), imag(i) {
        std::cout << "x (ctor: " << real << ", " << imag << ")\n";
    }
    // 複製建構子印出 y
    Complex(const Complex& o) : real(o.real), imag(o.imag) {
        std::cout << "y (copy ctor: " << real << ", " << imag << ")\n";
    }

    // Listing 9.7 寫法：先建立具名區域變數 sum 再 return（屬於 NRVO 範疇）
    friend Complex addNamed(const Complex& lhs, const Complex& rhs) {
        Complex sum(lhs.real + rhs.real, lhs.imag + rhs.imag);
        return sum;
    }

    // Listing 9.10 寫法：直接回傳建構子產生的純右值（URVO；C++17 起為強制複製省略）
    friend Complex addUnnamed(const Complex& lhs, const Complex& rhs) {
        return Complex(lhs.real + rhs.real, lhs.imag + rhs.imag);
    }

    double getReal() const { return real; }
    double getImag() const { return imag; }
};

int main() {
    std::cout << "=== 1. Listing 9.7 風格：具名區域變數 return sum (NRVO) ===\n";
    {
        Complex c1(-2, 3.3);
        Complex c2(3, -1);
        Complex c3 = addNamed(c1, c2);
        std::cout << "c3 = (" << c3.getReal() << ", " << c3.getImag() << ")\n";
    }

    std::cout << "\n=== 2. Listing 9.10 風格：直接回傳建構子 return Complex(...) (RVO / C++17 強制省略) ===\n";
    {
        Complex c1(-2, 3.3);
        Complex c2(3, -1);
        Complex c3 = addUnnamed(c1, c2);
        std::cout << "c3 = (" << c3.getReal() << ", " << c3.getImag() << ")\n";
    }
    return 0;
}
