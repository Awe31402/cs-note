// ⚠ 錯誤示範：對應原書 Listing 9.11（加上計數與輸出以觀察暫時物件建立次數）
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

    // ⚠ 錯誤：回傳值（Complex）而非參考（Complex&），且函式內還額外建立暫時物件 cpx
    Complex operator=(const Complex& o) {
        Complex cpx(o.real, o.imag); // 多餘的建構子呼叫
        real = cpx.real;
        imag = cpx.imag;
        return cpx;                  // 傳值回傳暫時物件，而非 *this 的參考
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

    std::cout << "=== 3. 破壞內建型別語意：(c1 = c2) = Complex(9, 9) ===\n";
    // ⚠ 因為回傳的是暫時物件，第二次指派改到的是短命暫時物件，c1 完全沒變！
    (c1 = c2) = Complex(9, 9);
    std::cout << "期望 c1=(9, 9)，實際 c1=" << c1 << '\n';
    return 0;
}
