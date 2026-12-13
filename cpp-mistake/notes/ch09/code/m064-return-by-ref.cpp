// 正確寫法：對應原書 Listing 9.12 與 Listing 9.13（operator= 與 operator+= 皆回傳 Complex&）
#include <iostream>

class Complex {
private:
    double real;
    double imag;
public:
    static int ctorCount;
    static int copyCtorCount;
    static int dtorCount;

    Complex(double r = 0.0, double i = 0.0) : real(r), imag(i) {
        ++ctorCount;
        std::cout << "  [ctor #" << ctorCount << "] (" << real << ", " << imag << ")\n";
    }
    Complex(const Complex& o) : real(o.real), imag(o.imag) {
        ++copyCtorCount;
        std::cout << "  [copy ctor #" << copyCtorCount << "] (" << real << ", " << imag << ")\n";
    }
    ~Complex() {
        ++dtorCount;
    }

    // 直接修改目前物件狀態，並回傳 *this 的參考（不建立任何暫時物件）
    Complex& operator=(const Complex& cpx) {
        real = cpx.real;
        imag = cpx.imag;
        return *this;
    }

    // 複合指派運算子亦採相同模式，回傳 *this 的參考
    Complex& operator+=(const Complex& cpx) {
        real += cpx.real;
        imag += cpx.imag;
        return *this;
    }

    friend std::ostream& operator<<(std::ostream& out, const Complex& c) {
        return out << '(' << c.real << ", " << c.imag << ')';
    }
};

int Complex::ctorCount = 0;
int Complex::copyCtorCount = 0;
int Complex::dtorCount = 0;

int main() {
    std::cout << "=== 1. 建立 c1, c2, c3(1, 1) ===\n";
    Complex c1, c2, c3(1, 1);

    std::cout << "=== 2. 執行連鎖指派 c1 = c2 = c3 ===\n";
    c1 = c2 = c3;
    std::cout << "c1=" << c1 << ", c2=" << c2 << ", c3=" << c3 << '\n';
    std::cout << "累計 ctor=" << Complex::ctorCount
              << ", copyCtor=" << Complex::copyCtorCount
              << ", dtor=" << Complex::dtorCount << "\n\n";

    std::cout << "=== 3. 複合指派 c2 += c3; c1 += c2; 與連鎖 c1 += (c2 += c3) ===\n";
    c2 += c3;
    c1 += c2;
    std::cout << "c2 += c3; c1 += c2; 後：c1=" << c1 << ", c2=" << c2 << ", c3=" << c3 << '\n';
    c1 += c2 += c3;
    std::cout << "c1 += c2 += c3; 後：    c1=" << c1 << ", c2=" << c2 << ", c3=" << c3 << "\n\n";

    std::cout << "=== 4. 符合內建型別左值語意：(c1 = c2) = Complex(9, 9) ===\n";
    // 回傳 c1 的參考，第二次指派正確寫入 c1 本身
    (c1 = c2) = Complex(9, 9);
    std::cout << "執行 (c1 = c2) = Complex(9, 9) 後：c1=" << c1 << '\n';
    Complex& ref = (c1 = c3);
    std::cout << "Complex& ref = (c1 = c3) 後：c1=" << c1
              << ", &ref == &c1 ? " << std::boolalpha << (&ref == &c1) << '\n';
    return 0;
}
