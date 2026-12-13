// ⚠ 錯誤示範：對應原書 Listing 7.5（補上 #include <iostream> 與 main）
// 每個建構子各自重複初始化與面積／體積公式，缺乏基底函式且容易在維護時分歧
#include <iostream>

class Cylinder {
private:
    double radius;
    double height;
    double area;
    double volume;
public:
    // ⚠ 非 static 的 const 成員：每個物件多佔 8 bytes，且隱含刪除 copy assignment
    const double PI = 3.1415927;
    Cylinder() {
        radius = 1;
        height = 1;
        area = PI;
        volume = PI;
    }
    Cylinder(double h) {
        radius = 1;
        height = h;
        area = PI;
        volume = PI * h;
    }
    Cylinder(double r, double h) {
        radius = r;
        height = h;
        area = PI * r * r;       // 計算一次底面積
        volume = PI * r * r * h; // ⚠ 又重複寫一次底面積公式
    }
    double getBaseArea() const { return area; }
    double getVolume() const { return volume; }
};

int main() {
    Cylinder c1;
    Cylinder c2(5.0);
    Cylinder c3(2.0, 5.0);
    std::cout << "sizeof(Cylinder) = " << sizeof(Cylinder) << " bytes\n";
    std::cout << "c1: area=" << c1.getBaseArea() << ", vol=" << c1.getVolume() << '\n';
    std::cout << "c2: area=" << c2.getBaseArea() << ", vol=" << c2.getVolume() << '\n';
    std::cout << "c3: area=" << c3.getBaseArea() << ", vol=" << c3.getVolume() << '\n';
    return 0;
}
