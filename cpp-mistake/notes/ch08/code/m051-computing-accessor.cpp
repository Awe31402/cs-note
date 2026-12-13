// 正確示範：原書 Listing 8.2（即時計算型存取器）＋ 昂貴計算的延遲快取（lazy caching）示範
#include <cmath>
#include <iostream>
#include <optional>

// 1. 原書 Listing 8.2：移除非必要 getRadius() 與冗餘 area 成員，改為需要時才計算
class Circle {
private:
    const static double PI;
    double radius;
public:
    Circle() : radius(1) {}
    Circle(double radius) : radius(radius) {}
    // 標記 const 承諾不修改物件狀態，並於呼叫時即時計算面積
    double getArea() const { return radius * radius * PI; }
};

const double Circle::PI = 3.1415927;

// 2. 筆者補充：若計算成本高昂，使用 mutable + std::optional 實作首次存取快取（lazy cache）
class HeavyCircle {
private:
    static constexpr double PI = 3.14159265358979323846;
    double radius;
    // mutable 允許在 const 成員函式中更新快取（不改變物件的邏輯狀態）
    mutable std::optional<double> cachedExpensiveMetric;
    mutable int computeCount = 0;

public:
    explicit HeavyCircle(double r) : radius(r) {}

    // 對外維持 const 語意；首次呼叫才計算，後續呼叫直接回傳快取
    double getExpensiveMetric() const {
        if (!cachedExpensiveMetric.has_value()) {
            ++computeCount;
            // 模擬較耗時的計算
            cachedExpensiveMetric = std::sqrt(radius * radius * PI);
        }
        return *cachedExpensiveMetric;
    }

    int getComputeCount() const { return computeCount; }
};

int main() {
    std::cout << "=== 1. 原書 Listing 8.2：即時計算（on-demand）===\n";
    Circle c1(3);
    std::cout << "sizeof(Circle) = " << sizeof(Circle) << " bytes\n";
    std::cout << "c1.getArea()   = " << c1.getArea() << '\n';

    std::cout << "\n=== 2. 昂貴計算：首次存取才快取（lazy caching）===\n";
    const HeavyCircle hc(3.0);
    std::cout << "尚未呼叫前計算次數：" << hc.getComputeCount() << '\n';
    std::cout << "第 1 次呼叫：" << hc.getExpensiveMetric()
              << "（計算次數：" << hc.getComputeCount() << "）\n";
    std::cout << "第 2 次呼叫：" << hc.getExpensiveMetric()
              << "（計算次數：" << hc.getComputeCount() << "）\n";
    return 0;
}
