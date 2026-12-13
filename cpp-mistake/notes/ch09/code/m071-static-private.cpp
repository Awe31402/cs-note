// 過渡版示範（對應原書 Listing 9.28，補齊 #include <iostream>）
// 將 gcd 與 reduce 都改成 private static，但 reduce 為了改成 static 被迫傳入兩個參考參數
#include <iostream>

class Rational {
private:
    int num;
    int den;

    // 純函式，改為 static 很自然
    static int gcd(int a, int b) {
        if (b == 0)
            return a;
        return gcd(b, a % b);
    }

    // 為了硬改 static 而改收兩個參考參數，反而讓語意變彆扭
    static void reduce(int& num, int& den) {
        int div = gcd(num, den);
        num /= div;
        den /= div;
    }
public:
    Rational(int num, int den = 1) : num(num), den(den) {
        reduce(this->num, this->den);
    }
    friend std::ostream& operator<<(std::ostream&, const Rational&);
    Rational& operator*=(const Rational&);
};

std::ostream& operator<<(std::ostream& out, const Rational& r) {
    out << r.num << '/' << r.den;
    return out;
}

Rational& Rational::operator*=(const Rational& o) {
    num *= o.num;
    den *= o.den;
    reduce(num, den);
    return *this;
}

int main() {
    Rational r1(3, 9);
    Rational r2(6, 4);
    r1 *= r2;
    std::cout << "r1 * r2 = " << r1 << '\n';
    return 0;
}
