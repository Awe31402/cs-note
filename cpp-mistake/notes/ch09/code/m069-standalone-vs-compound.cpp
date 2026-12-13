// 實測比較：對應原書 Ch9 §9.9 Mistake 69 / Listing 9.22, 9.23, 9.24，並驗證 NRVO 與 C++11 右值多載
#include <iostream>

struct Stats {
    int param_ctor = 0;
    int copy_ctor = 0;
    int move_ctor = 0;
    int copy_assign = 0;
    int plus_eq = 0;
    int dtor = 0;

    void reset() { *this = {}; }
    void print(const char* title) const {
        std::cout << title << "\n"
                  << "  param_ctor=" << param_ctor
                  << ", copy_ctor=" << copy_ctor
                  << ", move_ctor=" << move_ctor
                  << ", copy_assign=" << copy_assign
                  << ", operator+=" << plus_eq
                  << ", dtor=" << dtor
                  << " (總建構次數=" << (param_ctor + copy_ctor + move_ctor) << ")\n";
    }
};

static Stats g_stats;

class Complex {
private:
    double real;
    double imag;
public:
    Complex(double real = 0, double imag = 0) : real(real), imag(imag) {
        ++g_stats.param_ctor;
    }
    Complex(const Complex& o) : real(o.real), imag(o.imag) {
        ++g_stats.copy_ctor;
    }
    Complex(Complex&& o) noexcept : real(o.real), imag(o.imag) {
        ++g_stats.move_ctor;
    }
    Complex& operator=(const Complex& o) {
        real = o.real;
        imag = o.imag;
        ++g_stats.copy_assign;
        return *this;
    }
    ~Complex() {
        ++g_stats.dtor;
    }

    Complex& operator+=(const Complex& o) {
        real += o.real;
        imag += o.imag;
        ++g_stats.plus_eq;
        return *this;
    }
    double getReal() const { return real; }
    double getImag() const { return imag; }
};

// 版本 1：原書 Listing 9.22（獨立 operator+ 直接建構回傳物件）
const Complex add_listing922(const Complex& lhs, const Complex& rhs) {
    return Complex(lhs.getReal() + rhs.getReal(), lhs.getImag() + rhs.getImag());
}

// 版本 2：原書 Listing 9.23（return Complex(lhs) += rhs; —— 回傳 Complex& 反而阻礙 NRVO！）
const Complex add_listing923(const Complex& lhs, const Complex& rhs) {
    return Complex(lhs) += rhs;
}

// 版本 3：NRVO 友善版（先建立具名區域物件 result，再 += 後 return result）
Complex add_nrvo(const Complex& lhs, const Complex& rhs) {
    Complex result(lhs);
    result += rhs;
    return result;
}

// 版本 4：C++11 搭配左值/右值多載（讓鏈式 c1 + c2 + c3 能原地重用暫時物件）
Complex operator+(const Complex& lhs, const Complex& rhs) {
    Complex result(lhs);
    result += rhs;
    return result;
}
Complex operator+(Complex&& lhs, const Complex& rhs) {
    lhs += rhs;
    return std::move(lhs);
}

int main() {
    // 1. Listing 9.22：僅用獨立 operator+
    g_stats.reset();
    {
        Complex c1(2, 2);
        Complex c2(0, -1);
        Complex c3(-2.2, 4.2);
        Complex c4 = add_listing922(add_listing922(c1, c2), c3);
        (void)c4;
    }
    g_stats.print("=== 1. 原書 Listing 9.22（純獨立 operator+）===");

    // 2. Listing 9.23：原書寫法 return Complex(lhs) += rhs;
    g_stats.reset();
    {
        Complex c1(2, 2);
        Complex c2(0, -1);
        Complex c3(-2.2, 4.2);
        Complex c4 = add_listing923(add_listing923(c1, c2), c3);
        (void)c4;
    }
    g_stats.print("=== 2. 原書 Listing 9.23（return Complex(lhs) += rhs;）===");

    // 3. NRVO 友善版：以 operator+= 實作獨立 operator+
    g_stats.reset();
    {
        Complex c1(2, 2);
        Complex c2(0, -1);
        Complex c3(-2.2, 4.2);
        Complex c4 = add_nrvo(add_nrvo(c1, c2), c3);
        (void)c4;
    }
    g_stats.print("=== 3. NRVO 友善版（Complex result(lhs); result += rhs; return result;）===");

    // 4. Listing 9.24：直接原地複合指派（真正 0 暫時物件）
    g_stats.reset();
    {
        Complex c1(2, 2);
        Complex c2(0, -1);
        Complex c3(-2.2, 4.2);
        Complex c4(c1);
        c4 += c2;
        c4 += c3;
        (void)c4;
    }
    g_stats.print("=== 4. 原書 Listing 9.24（原地 operator+=：c4(c1); c4 += c2; c4 += c3;）===");

    // 5. 補充：C++11 右值多載（保留 c1 + c2 + c3 寫法，用 move 取代多餘複製）
    g_stats.reset();
    {
        Complex c1(2, 2);
        Complex c2(0, -1);
        Complex c3(-2.2, 4.2);
        Complex c4 = c1 + c2 + c3;
        (void)c4;
    }
    g_stats.print("=== 5. 筆者補充：C++11 左值/右值多載（c1 + c2 + c3）===");

    return 0;
}
