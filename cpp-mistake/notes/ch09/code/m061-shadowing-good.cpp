// 正確示範：以 namespace 與清楚命名消除變數遮蔽（改編自原書 Listing 9.3）
#include <iostream>
#include <stdexcept>

// 用 namespace 包裝全域常數／變數，使用時必須明確寫出 global::radius
namespace global {
    double radius = 1.0;
}

class Circle {
private:
    // 實務上也可加上後綴底線 radius_，連 -Wshadow 都能完全零警告
    double radius_;
public:
    explicit Circle(double radius) : radius_(radius) {}

    void setRadius(double radius) {
        if (radius < 0)
            throw std::invalid_argument("negative radius");
        // 成員與參數名稱清楚區分，不會發生自我指派
        radius_ = radius;
    }

    double sum() const {
        // 明確區分成員 radius_ 與命名空間內的 global::radius
        return radius_ + global::radius;
    }

    double getRadius() const { return radius_; }
};

int main() {
    Circle c(3);
    std::cout << "initial radius is " << c.getRadius() << '\n';
    std::cout << "enlarged radius is " << c.sum() << '\n';

    c.setRadius(5);
    std::cout << "after setRadius(5), radius is " << c.getRadius() << '\n';
    return 0;
}
