// ⚠ 錯誤示範：試圖以回傳指標（原書 Listing 9.8）或區域變數參考（原書 Listing 9.9）來避免複製
// 預設執行 Listing 9.8（回傳指標造成記憶體洩漏）；加 -DTEST_DANGLING_REF 執行 Listing 9.9（懸空參考 UB）
#include <iostream>

class Complex {
private:
    double real;
    double imag;
public:
    Complex(double r, double i) : real(r), imag(i) {
        std::cout << "x (ctor)\n";
    }
    Complex(const Complex& o) : real(o.real), imag(o.imag) {
        std::cout << "y (copy ctor)\n";
    }
    ~Complex() {
        std::cout << "~ (dtor)\n";
    }

    double getReal() const { return real; }
    double getImag() const { return imag; }

    friend const Complex* addByPtr(const Complex&, const Complex&);
    friend const Complex& addByRef(const Complex&, const Complex&);
};

// ⚠ Listing 9.8：在堆積上 new 出物件並回傳指標 -> 呼叫語法醜陋，且沒有人負責 delete（記憶體洩漏！）
const Complex* addByPtr(const Complex& lhs, const Complex& rhs) {
    Complex* cpx = new Complex(lhs.real + rhs.real, lhs.imag + rhs.imag);
    return cpx;
}

// ⚠ Listing 9.9：回傳函式區域變數的參考 -> 函式結束後 cpx 已銷毀，變成懸空參考（未定義行為 UB！）
const Complex& addByRef(const Complex& lhs, const Complex& rhs) {
    Complex cpx(lhs.real + rhs.real, lhs.imag + rhs.imag);
    return cpx;
}

int main() {
    Complex c1(-2, 3.3);
    Complex c2(3, -1);

#ifdef TEST_DANGLING_REF
    std::cout << "=== Listing 9.9：回傳區域變數參考（UB） ===\n";
    Complex c3 = addByRef(c1, c2);
    std::cout << "c3 = (" << c3.getReal() << ", " << c3.getImag() << ")\n";
#else
    std::cout << "=== Listing 9.8：回傳堆積指標（記憶體洩漏） ===\n";
    // 指標解除參考後遺失了原始位址，永遠沒有 delete！
    Complex c3 = *(addByPtr(c1, c2));
    std::cout << "c3 = (" << c3.getReal() << ", " << c3.getImag() << ")\n";
#endif
    return 0;
}
