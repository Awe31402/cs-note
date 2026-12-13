// ⚠ 設計不良示範（對應原書 Listing 9.27，補齊 #include <iostream>）
// gcd 不存取任何實例變數，卻宣告為 public 實例方法；reduce 亦不應公開暴露
#include <iostream>

class Rational {
private:
    int num;
    int den;
public:
    Rational(int num, int den = 1) : num(num), den(den) {
        reduce();
    }
    friend std::ostream& operator<<(std::ostream&, const Rational&);
    Rational& operator*=(const Rational&);

    // ⚠ 實例方法：不依賴 num/den，卻強迫外部呼叫端必須先建立 Rational 物件
    int gcd(int a, int b) {
        if (b == 0)
            return a;
        return gcd(b, a % b);
    }

    // ⚠ 實例內部輔助函式：原本就不該開放成 public 介面
    void reduce() {
        int div = gcd(num, den);
        num /= div;
        den /= div;
    }
};

std::ostream& operator<<(std::ostream& out, const Rational& r) {
    out << r.num << '/' << r.den;
    return out;
}

Rational& Rational::operator*=(const Rational& o) {
    num *= o.num;
    den *= o.den;
    reduce();
    return *this;
}

int main() {
    Rational r1(3, 9);
    std::cout << "r1 = " << r1 << '\n';
    // 若想直接算最大公因數，被迫透過某個實例呼叫（語意怪異）
    std::cout << "r1.gcd(42, 30) = " << r1.gcd(42, 30) << '\n';
#ifdef DEMO_CALL_WITHOUT_INSTANCE
    std::cout << Rational::gcd(42, 30) << '\n';  // 編譯失敗：非 static 成員無法無實例呼叫
#endif
    return 0;
}
