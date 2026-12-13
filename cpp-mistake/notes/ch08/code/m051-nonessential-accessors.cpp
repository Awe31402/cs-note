// ⚠ 錯誤示範：改寫自原書 Listing 8.1（補上 #include <iostream> 以便編譯）
// 展示非必要存取器（getRadius）與預先計算並儲存衍生狀態（area）的問題
#include <iostream>

class Circle {
private:
    const static double PI;
    double radius;
    double area; // 冗餘的衍生狀態：永遠由 radius 決定，卻多佔 8 bytes
public:
    Circle() : radius(1), area(PI) {}
    // 不論呼叫端需不需要面積，建構時一律先算好並存起來
    Circle(double radius) : radius(radius),
        area(radius * radius * PI) {}
    // 平凡存取器：只回傳預先算好的 area
    double getArea() const { return area; }
    // 非必要存取器：若呼叫端只需要面積，暴露 radius 只會洩漏實作細節
    double getRadius() const { return radius; }
};

const double Circle::PI = 3.1415927;

int main() {
    Circle c1(3);
    std::cout << "sizeof(Circle) = " << sizeof(Circle) << " bytes\n";
    std::cout << "c1.getArea()   = " << c1.getArea() << '\n';
    return 0;
}
