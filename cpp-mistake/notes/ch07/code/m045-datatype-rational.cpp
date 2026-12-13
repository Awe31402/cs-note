// 正確示範：對照原書 Listing 7.4 與修正負數 gcd / 非成員對稱運算子的現代版
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>

// 1. 原書 Listing 7.4 版本（補上必要標頭檔，並實測負數分子的 gcd 潛在問題）
namespace book_v1 {
class Rational {
private:
    int num;
    int den;
    static int gcd(int a, int b) { return a == 0 ? b : gcd(b % a, a); }
    void reduce();
    static int validate(int v) {
        return v != 0 ? v : throw std::invalid_argument("zero denominator");
    }
public:
    Rational(int n, int d = 1) : num(n), den(validate(d)) { reduce(); }
    Rational operator+(const Rational& o) const;
    Rational operator*(const Rational& o) const;
    friend std::ostream& operator<<(std::ostream&, const Rational&);
};

void Rational::reduce() {
    int div = gcd(num, den);
    num = (den > 0 ? 1 : -1) * num / div;
    den = std::abs(den) / div;
}

Rational Rational::operator+(const Rational& o) const {
    return Rational(num * o.den + den * o.num, den * o.den);
}

Rational Rational::operator*(const Rational& o) const {
    return Rational(num * o.num, den * o.den);
}

std::ostream& operator<<(std::ostream& out, const Rational& r) {
    out << r.num << '/' << r.den;
    return out;
}
} // namespace book_v1

// 2. 筆者強化版：使用 C++17 std::gcd（保證非負）＋隱藏友元非成員運算子支援對稱轉換 (2 + r1)
namespace refined {
class Rational {
private:
    int num;
    int den;

    void reduce() {
        // std::gcd 保證回傳非負整數，避免負數分子時分母變負
        int div = std::gcd(num, den);
        if (den < 0) {
            num = -num;
            den = -den;
        }
        num /= div;
        den /= div;
    }

    static int validate(int v) {
        if (v == 0) {
            throw std::invalid_argument("zero denominator");
        }
        return v;
    }

public:
    Rational(int n, int d = 1) : num(n), den(validate(d)) { reduce(); }

    // 非成員 friend 運算子讓 r1 + 2 與 2 + r1 都能對稱運作
    friend Rational operator+(const Rational& lhs, const Rational& rhs) {
        return Rational(lhs.num * rhs.den + lhs.den * rhs.num, lhs.den * rhs.den);
    }

    friend Rational operator*(const Rational& lhs, const Rational& rhs) {
        return Rational(lhs.num * rhs.num, lhs.den * rhs.den);
    }

    friend std::ostream& operator<<(std::ostream& out, const Rational& r) {
        return out << r.num << '/' << r.den;
    }
};
} // namespace refined

int main() {
    std::cout << "=== 1. 原書 Listing 7.4 ===\n";
    book_v1::Rational r1(1, 3);
    book_v1::Rational r2(2, 4);
    std::cout << "r1 + r2 = " << (r1 + r2) << '\n';
    std::cout << "r1 * r2 = " << (r1 * r2) << '\n';

    // 驗證原書 Listing 7.4 在負數分子上的隱藏 bug：gcd(-2, 4) 回傳 -2 導致分母變負
    book_v1::Rational neg(-2, 4);
    std::cout << "book_v1::Rational(-2, 4) = " << neg << " (分母意外變負)\n";

    try {
        book_v1::Rational bad(1, 0);
        (void)bad;
    } catch (const std::invalid_argument& e) {
        std::cout << "捕獲分母為 0 例外: " << e.what() << '\n';
    }

    std::cout << "\n=== 2. 筆者強化版（std::gcd + 對稱運算子 + 任意 ostream）===\n";
    refined::Rational a(1, 3);
    refined::Rational b(-2, 4);
    std::ostringstream oss;
    oss << "b=" << b << ", 2 + a=" << (2 + a) << ", a * b=" << (a * b);
    std::cout << oss.str() << '\n';
    return 0;
}
