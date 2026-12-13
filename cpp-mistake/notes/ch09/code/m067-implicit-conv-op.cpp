// ⚠ 錯誤示範：對應原書 Ch9 §9.7 Mistake 67 / Listing 9.18（補上標頭檔並展示缺漏 operator<< 與浮點誤差陷阱）
#include <iostream>

class Rational {
private:
    int num;
    int den;
public:
    Rational(int num, int den = 1) : num(num), den(den) {}
    // ⚠ 隱式轉換運算子：編譯器可在未定義對應運算子時偷偷將 Rational 轉成 double
    operator double() const { return static_cast<double>(num) / den; }
    friend std::ostream& operator<<(std::ostream&, const Rational&);
};

std::ostream& operator<<(std::ostream& out, const Rational& r) {
    out << r.num << '/' << r.den;
    return out;
}

// 示範未定義 operator<< 時，輸出串流會靜默退化為呼叫 operator double()
class RationalNoStream {
private:
    int num;
    int den;
public:
    RationalNoStream(int num, int den = 1) : num(num), den(den) {}
    operator double() const { return static_cast<double>(num) / den; }
};

int main() {
    std::cout << "=== 1. 原書 Listing 9.18（有 operator<<，但 r1 == 3 暗中走 double 比較）===\n";
    Rational r1(3);
    std::cout << r1 << ' ' << (double)r1 << '\n';
    // ⚠ 看似比較整數，實則 r1 -> double(3.0) 且 3 -> double(3.0)
    if (r1 == 3)
        std::cout << "equal\n";
    else
        std::cout << "not equal\n";

    std::cout << "=== 2. 帶小數的有理數：1/3 轉 double 後比較失敗 ===\n";
    Rational r2(1, 3);
    std::cout << r2 << " -> double = " << (double)r2 << '\n';
    if (r2 == 0.333)
        std::cout << "r2 == 0.333: equal\n";
    else
        std::cout << "r2 == 0.333: not equal (浮點近似誤差)\n";

    std::cout << "=== 3. 若漏寫 operator<<：輸出靜默退化成 double ===\n";
    RationalNoStream r3(3, 2);
    // 原本以為會編譯報錯或印出 3/2，實際卻偷偷印出 1.5
    std::cout << r3 << ' ' << (double)r3 << '\n';
    return 0;
}
