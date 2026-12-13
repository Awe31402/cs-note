// 正確寫法（修正原書 Listing 9.29 的語法勘誤，將 gcd 正式宣告為 public static 類別方法）
#include <iostream>
#include <numeric>  // C++17 std::gcd 對照

class Rational {
private:
    int num;
    int den;

    // 私有實例方法：直接操作 num 與 den，語意最清晰
    void reduce();
public:
    Rational(int num, int den = 1) : num(num), den(den) { reduce(); }
    friend std::ostream& operator<<(std::ostream&, const Rational&);
    Rational& operator*=(const Rational&);

    // 公開類別方法（public static）：不需實例即可供外部呼叫
    static int gcd(int a, int b);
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

// 類別外定義 static 成員函式時「不可」重複加上 static 關鍵字
int Rational::gcd(int a, int b) {
    if (b == 0)
        return a;
    return gcd(b, a % b);
}

void Rational::reduce() {
    int div = gcd(num, den);
    num /= div;
    den /= div;
}

int main() {
    Rational r1(3, 9);
    std::cout << "r1 = " << r1 << '\n';

    // 無需建立 Rational 物件即可呼叫類別方法
    std::cout << "Rational::gcd(42, 30) = " << Rational::gcd(42, 30) << '\n';
    // C++17 標準函式庫亦提供自由函式 std::gcd
    std::cout << "std::gcd(42, 30)      = " << std::gcd(42, 30) << '\n';
    return 0;
}
