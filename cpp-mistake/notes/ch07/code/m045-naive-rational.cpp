// ⚠ 錯誤示範：對應原書 Listing 7.3（補上 #include <iostream> 與 <cstdlib>）
// 展示未把類別當作資料型別設計的多重問題：型別選錯、不變式可被破壞、API 不直覺
#include <cstdlib>
#include <iostream>

class Rational {
private:
    double num;
    double den;
public:
    Rational() : num(0), den(1) {}
    Rational(double n, double d) : num(n), den(d) { reduce(); }
    void setNumerator(double n) { num = n; }
    void setDenominator(double d) { den = d; } // ⚠ 允許把分母設成 0，破壞不變式
    double getNumerator() { return num; }
    double getDenominator() { return den; }
    static int gcd(int a, int b) { return a == 0 ? b : gcd(b % a, a); }
    void reduce() {
        // ⚠ 隱含將 double 轉成 int；若 num==0 且 den==0 還會產生 0/0 (NaN)
        int div = gcd(static_cast<int>(num), static_cast<int>(den));
        if (div == 0) return; // 避免未定義行為，僅供觀察；原書直接除以 div
        num = (den > 0 ? 1 : -1) * num / div;
        den = std::abs(static_cast<int>(den)) / div;
    }
    // ⚠ 非直覺命名：plus/times 看不出是否修改呼叫者本身
    Rational plus(const Rational& o) const {
        int n = static_cast<int>(num * o.den + den * o.num);
        int d = static_cast<int>(den * o.den);
        return Rational(n, d);
    }
    Rational times(const Rational& o) const {
        int n = static_cast<int>(num * o.num);
        int d = static_cast<int>(den * o.den);
        return Rational(n, d);
    }
    // ⚠ 寫死 std::cout，無法輸出到檔案或字串串流，且漏標 const
    void print() { std::cout << num << '/' << den; }
};

int main() {
    Rational r1(1, 3);
    Rational r2(2, 4);
    Rational r3 = r1.plus(r2);
    std::cout << "r1.plus(r2) = ";
    r3.print();
    std::cout << '\n';

    // ⚠ 分母為 0 卻未拋出例外，默默建構出非法有理數
    Rational bad(1, 0);
    std::cout << "Rational(1, 0) = ";
    bad.print();
    std::cout << '\n';

    // ⚠ 透過 trivial mutator 也能把原本合法的有理數改壞
    r3.setDenominator(0);
    std::cout << "r3 after setDenominator(0) = ";
    r3.print();
    std::cout << '\n';
    return 0;
}
