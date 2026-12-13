// 原書 Listing 2.3（⚠ 舊寫法）＋一個「非空」的 throw(int)，看各標準怎麼處理
#include <iostream>

const double pi = 3.1415927;
struct Circle {
    double radius;
    Circle(double r) : radius(r) {}
    double perimeter() const throw() { return 2 * pi * radius; }   // 空的例外規格
    double area() const throw() { return pi * radius * radius; }
};

#ifdef DYNAMIC
void may_throw() throw(int) {}   // 動態例外規格：C++17 起直接移除
#endif

int main() {
    Circle c(3);
    std::cout << "perimeter " << c.perimeter() << ", area " << c.area() << '\n';
    // noexcept 運算子：在編譯期問「這個運算式可能丟例外嗎？」
    std::cout << "noexcept(c.area()) = " << noexcept(c.area()) << '\n';
}
