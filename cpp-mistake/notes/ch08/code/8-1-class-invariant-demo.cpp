// 示範 8.1：維護類別不變式（Class Invariant）vs 破壞類別不變式
// 不變式定義：Rectangle 物件的 width > 0、height > 0，且 area() 永遠等於 width * height
#include <iostream>
#include <stdexcept>
#include <string>

// ⚠ 錯誤示範：公開／無驗證修改器 + 冗餘快取成員，極易破壞類別不變式
class BrokenRectangle {
private:
    double width;
    double height;
    double cachedArea; // 冗餘狀態：必須時刻與 width * height 同步
public:
    BrokenRectangle(double w, double h)
        : width(w), height(h), cachedArea(w * h) {}

    // ⚠ 未檢查數值，也沒更新 cachedArea → 不變式立刻破裂
    void setWidth(double w) { width = w; }
    double getWidth() const { return width; }
    double getHeight() const { return height; }
    double getArea() const { return cachedArea; }
};

// 正確示範：所有狀態皆 private、由單一驗證點守門、衍生值即時計算
class ValidRectangle {
private:
    double width;
    double height;

    // 單一驗證來源：同時維護建構與修改的不變式
    static double validatePositive(double value, const char* name) {
        if (!(value > 0.0)) { // 同時擋下 <= 0 與 NaN
            throw std::invalid_argument(std::string(name) + " must be positive");
        }
        return value;
    }

public:
    ValidRectangle(double w, double h)
        : width(validatePositive(w, "width")),
          height(validatePositive(h, "height")) {}

    // 透過驗證後才允許修改，且沒有冗餘快取不會不同步
    void resize(double w, double h) {
        double validW = validatePositive(w, "width");
        double validH = validatePositive(h, "height");
        width = validW;
        height = validH;
    }

    double area() const { return width * height; }
};

int main() {
    std::cout << "=== 1. 破壞不變式（BrokenRectangle）===\n";
    BrokenRectangle bad(3.0, 4.0);
    std::cout << "初始：width=" << bad.getWidth()
              << ", height=" << bad.getHeight()
              << ", area=" << bad.getArea() << '\n';

    // 傳入負數寬度：物件狀態同時違反「正數」與「area == width * height」
    bad.setWidth(-5.0);
    std::cout << "setWidth(-5) 後：width=" << bad.getWidth()
              << ", height=" << bad.getHeight()
              << ", area=" << bad.getArea()
              << "（與 width*height=" << (bad.getWidth() * bad.getHeight())
              << " 矛盾！）\n";

    std::cout << "\n=== 2. 維護不變式（ValidRectangle）===\n";
    ValidRectangle good(3.0, 4.0);
    std::cout << "初始：area=" << good.area() << '\n';

    try {
        // 嘗試以無效值破壞不變式 -> 拋出例外，原物件維持一致狀態
        good.resize(-5.0, 4.0);
    } catch (const std::invalid_argument& e) {
        std::cout << "攔截非法修改：" << e.what() << '\n';
    }
    std::cout << "攔截後狀態仍完整：area=" << good.area() << '\n';

    good.resize(5.0, 6.0);
    std::cout << "合法 resize(5, 6) 後：area=" << good.area() << '\n';
    return 0;
}
