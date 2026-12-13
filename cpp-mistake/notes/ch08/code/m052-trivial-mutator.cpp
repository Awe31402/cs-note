// ⚠ 錯誤示範：改寫自原書 Listing 8.3（補上 #include <iostream> 以便編譯）
// 展示無驗證的平凡修改器（trivial mutator）如何輕易破壞類別不變式
#include <iostream>

class Circle {
private:
    double radius;
public:
    Circle() : radius(1) {}
    // ⚠ 建構子同樣沒有驗證 radius
    Circle(double radius) : radius(radius) {}
    // 原書 Listing 8.3 亦漏了 const（已在 Listing 8.4/8.5 補回）
    double getRadius() { return radius; }
    // ⚠ 關鍵錯誤：無任何範圍檢查，允許傳入負數破壞圓形半徑的不變式
    void setRadius(double radius) { this->radius = radius; }
};

int main() {
    Circle c1(2);
    std::cout << c1.getRadius() << '\n';
    // 傳入無意義的負半徑，程式靜默接受而不報錯
    c1.setRadius(-1);
    std::cout << c1.getRadius() << '\n';
    return 0;
}
