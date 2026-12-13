// 正確示範：對照原書 Listing 8.5（單一驗證來源）與完全不可變設計
// （補上 #include <iostream> / <stdexcept>，並用 try/catch 觀察例外攔截）
#include <cmath>
#include <iostream>
#include <stdexcept>

// 1. 原書 Listing 8.5：以 private static validateRadius 作為單一驗證知識來源
class Circle {
private:
    double radius;

    // 單一驗證來源：建構子與修改器共用同一條不變式規則
    static double validateRadius(double radius) {
        if (radius < 0)
            throw std::invalid_argument("radius is negative");
        return radius;
    }

public:
    Circle() : radius(1) {}
    // 直接在成員初始化清單呼叫驗證函式
    Circle(double radius) : radius(validateRadius(radius)) {}
    double getRadius() const { return radius; }
    // 若此類別需要可變半徑，透過同一驗證函式把關；若應不可變，直接移除此方法
    void setRadius(double r) { radius = validateRadius(r); }
};

// 2. 筆者補充：若「不同半徑即代表不同圓」，移除 setRadius 並同時防範 NaN
class ImmutableCircle {
private:
    double radius;

    static double validateRadius(double r) {
        // !(r >= 0.0) 比 r < 0 更嚴謹：NaN 與任何數比較都是 false，會被 !(...) 擋下
        if (!std::isfinite(r) || !(r >= 0.0)) {
            throw std::invalid_argument("radius must be a finite non-negative number");
        }
        return r;
    }

public:
    ImmutableCircle() : radius(1.0) {}
    explicit ImmutableCircle(double r) : radius(validateRadius(r)) {}
    double getRadius() const { return radius; }
    // 不提供 setRadius：半徑一經建構即不可變，需要新半徑就建立新物件
};

int main() {
    std::cout << "=== 1. 原書 Listing 8.5（單一驗證來源）===\n";
    Circle c1(2);
    std::cout << "c1 初始半徑：" << c1.getRadius() << '\n';

    try {
        c1.setRadius(-1);
    } catch (const std::invalid_argument& e) {
        std::cout << "c1.setRadius(-1) 拋出例外：" << e.what() << '\n';
    }
    std::cout << "攔截後 c1 半徑仍為：" << c1.getRadius() << '\n';

    try {
        Circle c2(-1);
        std::cout << c2.getRadius() << '\n';
    } catch (const std::invalid_argument& e) {
        std::cout << "Circle c2(-1) 拋出例外：" << e.what() << '\n';
    }

    std::cout << "\n=== 2. 筆者補充：不可變類別 + NaN 防護 ===\n";
    ImmutableCircle ic1(5.0);
    std::cout << "ic1 半徑：" << ic1.getRadius() << '\n';

    try {
        ImmutableCircle icNan(std::nan(""));
        std::cout << icNan.getRadius() << '\n';
    } catch (const std::invalid_argument& e) {
        std::cout << "ImmutableCircle(NaN) 拋出例外：" << e.what() << '\n';
    }
    return 0;
}
