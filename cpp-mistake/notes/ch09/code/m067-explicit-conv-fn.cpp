// 正確寫法：對應原書 Ch9 §9.7 Mistake 67 / Listing 9.19，並補充 C++11 explicit operator double()
#include <cmath>
#include <iostream>
#include <type_traits>

// 做法 1（原書 Listing 9.19，C++98 通用）：用具名轉換函式 toDouble() 取代隱式轉換運算子
class Rational {
private:
    int num;
    int den;
public:
    Rational(int num, int den = 1) : num(num), den(den) {}
    // 加上 const 讓 const Rational 物件也能呼叫（原書 Listing 9.19 漏寫 const）
    double toDouble() const { return static_cast<double>(num) / den; }
    friend std::ostream& operator<<(std::ostream&, const Rational&);
};

std::ostream& operator<<(std::ostream& out, const Rational& r) {
    out << r.num << '/' << r.den;
    return out;
}

// 做法 2（C++11 起）：使用 explicit operator double() const，禁止隱式轉換但允許顯式 static_cast
class RationalExplicit {
private:
    int num;
    int den;
public:
    RationalExplicit(int num, int den = 1) : num(num), den(den) {}
    explicit operator double() const { return static_cast<double>(num) / den; }
    friend std::ostream& operator<<(std::ostream& out, const RationalExplicit& r) {
        return out << r.num << '/' << r.den;
    }
};

// 編譯期驗證：兩者皆不可隱式轉換成 double
static_assert(!std::is_convertible_v<Rational, double>);
static_assert(!std::is_convertible_v<RationalExplicit, double>);
// 但 RationalExplicit 仍允許顯式 static_cast<double>
static_assert(std::is_constructible_v<double, RationalExplicit>);

int main() {
    std::cout << "=== 1. 原書 Listing 9.19：具名函式 toDouble() ===\n";
    const Rational r1(3);
    std::cout << r1 << ' ' << r1.toDouble() << '\n';
    // 呼叫端必須明確寫出 toDouble()，讀者一眼看出正在做浮點比較
    if (r1.toDouble() == 3)
        std::cout << "equal\n";
    else
        std::cout << "not equal\n";

    std::cout << "=== 2. 浮點數比較應使用 delta-epsilon（參見 Mistake 98）===\n";
    const Rational r2(1, 3);
    constexpr double eps = 1e-3;
    if (std::abs(r2.toDouble() - 0.333) < eps)
        std::cout << r2 << " is within " << eps << " of 0.333\n";

    std::cout << "=== 3. C++11 explicit operator double() ===\n";
    const RationalExplicit r3(3, 2);
    // 以下兩行若取消註解皆會在編譯期直接報錯：
    // double d = r3;       // error: cannot convert 'const RationalExplicit' to 'double'
    // if (r3 == 1.5) {}    // error: no match for 'operator=='
    std::cout << r3 << ' ' << static_cast<double>(r3) << '\n';
    return 0;
}
