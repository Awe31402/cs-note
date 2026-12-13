// 正確示範：對照原書 Listing 7.6（init + basearea 基底）與 Modern C++ 委託建構子版
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <type_traits>

// 1. 原書 Listing 7.6：以 private init() 與 basearea() 作為基底
namespace book_v1 {
class Cylinder {
private:
    double radius;
    double height;
    void init(double r, double h) {
        radius = r;
        height = h;
    }
public:
    const double PI = 3.1415927;
    Cylinder() { init(1, 1); }
    Cylinder(double h) { init(1, h); }
    Cylinder(double r, double h) { init(r, h); }
    double basearea() { return PI * radius * radius; }
    double volume() { return basearea() * height; } // 建立在 basearea() 之上
};
} // namespace book_v1

// 2. Modern C++（C++11 委託建構子 + C++20 std::numbers::pi + const 正確性 + 不變式驗證）
namespace modern {
class Cylinder {
private:
    double radius;
    double height;

    static double requirePositive(double v, const char* name) {
        if (v <= 0.0) {
            throw std::invalid_argument(std::string(name) + " must be positive");
        }
        return v;
    }

public:
    // 以雙參數建構子作為唯一建構基底，其他建構子全部委託（delegating constructor）
    Cylinder(double r, double h)
        : radius(requirePositive(r, "radius")),
          height(requirePositive(h, "height")) {}
    explicit Cylinder(double h) : Cylinder(1.0, h) {}
    Cylinder() : Cylinder(1.0, 1.0) {}

    // 計算基底：baseArea()；衍生函式 volume() 與 lateralArea() 皆建立於唯一真相之上
    double baseArea() const { return std::numbers::pi * radius * radius; }
    double volume() const { return baseArea() * height; }
};
} // namespace modern

int main() {
    book_v1::Cylinder b1(2.0, 5.0);
    std::cout << "=== 1. 原書 Listing 7.6 ===\n";
    std::cout << "sizeof(book_v1::Cylinder) = " << sizeof(book_v1::Cylinder) << " bytes, "
              << "copy-assignable = " << std::boolalpha
              << std::is_copy_assignable_v<book_v1::Cylinder> << '\n';
    std::cout << "b1: basearea=" << b1.basearea() << ", volume=" << b1.volume() << '\n';

    std::cout << "\n=== 2. Modern C++ 委託建構子版 ===\n";
    modern::Cylinder m1;
    modern::Cylinder m2(5.0);
    modern::Cylinder m3(2.0, 5.0);
    std::cout << "sizeof(modern::Cylinder) = " << sizeof(modern::Cylinder) << " bytes, "
              << "copy-assignable = " << std::is_copy_assignable_v<modern::Cylinder> << '\n';
    std::cout << "m1: area=" << m1.baseArea() << ", vol=" << m1.volume() << '\n';
    std::cout << "m2: area=" << m2.baseArea() << ", vol=" << m2.volume() << '\n';
    std::cout << "m3: area=" << m3.baseArea() << ", vol=" << m3.volume() << '\n';

    // 驗證不變式只寫在唯一基底建構子，所有多載建構子自動受保護
    try {
        modern::Cylinder bad(-3.0); // 透過委託建構子自動檢查 height <= 0
        (void)bad;
    } catch (const std::invalid_argument& e) {
        std::cout << "委託建構子自動攔截非法值: " << e.what() << '\n';
    }
    return 0;
}
