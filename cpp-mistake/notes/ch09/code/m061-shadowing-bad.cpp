// ⚠ 錯誤示範：變數遮蔽（改編自原書 Listing 9.1，補上標頭檔並測試 setRadius）
#include <iostream>
#include <stdexcept>

// 全域變數命名過短，極易與類別成員或區域變數同名
double rad = 1.0;

class Circle {
private:
    // 成員變數與全域變數同名
    double rad;
public:
    // 初始化串列裡：括號外是成員 rad，括號內是參數 rad（語法合法但易混淆）
    Circle(double rad) : rad(rad) {}

    void setRadius(double rad) {
        if (rad < 0)
            throw std::invalid_argument("negative radius");
        // ⚠ 關鍵錯誤：參數 rad 遮蔽了成員 rad，這行只是把參數指派給自己！
        rad = rad;
    }

    double sum() const {
        // ⚠ 關鍵錯誤：想把成員 rad 加上全域 ::rad，卻兩次都讀到成員 rad
        return rad + rad;
    }

    double getRadius() const { return rad; }
};

int main() {
    Circle c(3);
    std::cout << "initial radius is " << c.getRadius() << '\n';
    // 預期 3 + 1 = 4，實際印出 3 + 3 = 6
    std::cout << "enlarged radius is " << c.sum() << '\n';

    c.setRadius(5);
    // 預期變為 5，實際因為 rad = rad 自我指派，仍停留在 3
    std::cout << "after setRadius(5), radius is " << c.getRadius() << '\n';
    return 0;
}
