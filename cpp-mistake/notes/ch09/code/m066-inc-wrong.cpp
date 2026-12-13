// ⚠ 錯誤示範：對應原書 Listing 9.16（前置與後置 operator++ 皆以傳值寫成相同實作）
#include <iostream>

class Complex {
private:
    double real;
    double imag;
public:
    Complex(double real = 0.0, double imag = 0.0) : real(real), imag(imag) {}
    void increment() { real += 1; }
    Complex operator++();
    Complex operator++(int);
    friend std::ostream& operator<<(std::ostream&, const Complex&);
};

// ⚠ 錯誤 1：前置版傳值回傳副本而非參考，導致 ++++cpx 的第二次遞增改到暫時物件
Complex Complex::operator++() {
    real += 1;
    return *this;
}

// ⚠ 錯誤 2：後置版回傳修改後的副本（違反「先取值再遞增」），且非 const 讓 cpx++++ 編得過
Complex Complex::operator++(int) {
    real += 1;
    return *this;
}

std::ostream& operator<<(std::ostream& out, const Complex& c) {
    out << '(' << c.real << ", " << c.imag << ')';
    return out;
}

int main() {
    Complex cpx(2.2, -1);
    std::cout << "初始 cpx = " << cpx << '\n';

    // 觀察後置回傳值：應回傳舊值 (2.2, -1)，卻錯誤回傳新值 (3.2, -1)
    Complex afterPost = cpx++;
    std::cout << "cpx++ 回傳 = " << afterPost << "，cpx = " << cpx << '\n';

    // ⚠ 雙重後置遞增編得過，但第二次遞增改到的是暫時副本，cpx 只加 1（不是加 2）
    cpx++++;
    std::cout << "cpx++++ 後 cpx = " << cpx << "（原以為會加 2）\n";

    ++cpx;
    std::cout << "++cpx 後 cpx = " << cpx << '\n';

    // ⚠ 雙重前置遞增也因為回傳值而非參考，只加 1（不是加 2）
    ++++cpx;
    std::cout << "++++cpx 後 cpx = " << cpx << "（原以為會加 2，實際只加 1）\n";
    return 0;
}
