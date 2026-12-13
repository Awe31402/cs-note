// ⚠ 錯誤示範：讓 Square 公開繼承 Rectangle，違反里氏替換原則（LSP）
// 對應原書 Ch7 §7.9 Mistake 50 Listing 7.16（補上標頭檔以便編譯）
#include <cassert>
#include <iostream>
#include <vector>

class Rectangle {
private:
    double height;
    double width;
public:
    Rectangle(double h, double w) : height(h), width(w) {}
    virtual ~Rectangle() = default; // 補上虛擬解構子以避免干擾示範焦點
    double getHeight() const { return height; }
    void setHeight(double h) { height = h; }
    double getWidth() const { return width; }
    void setWidth(double w) { width = w; }
    virtual void validate() const { assert(height >= 0 && width >= 0); }
};

// ⚠ 為了省幾行程式碼讓 Square 繼承 Rectangle，但 Square 無法允許高與寬各自獨立變動
class Square : public Rectangle {
public:
    explicit Square(double s) : Rectangle(s, s) {}
    void validate() const override {
        Rectangle::validate();
        assert(getHeight() == getWidth());
    }
};

int main() {
    std::vector<Rectangle*> shapes { new Rectangle(3, 4), new Square(2) };
    int idx = 0;
    for (auto* shape : shapes) {
        // 合法的 Rectangle 操作：將高設為寬 + 1，刻意讓高與寬不同
        shape->setHeight(shape->getWidth() + 1);
        std::cout << "shape[" << idx++ << "]: height=" << shape->getHeight()
                  << ", width=" << shape->getWidth() << " -> validating...\n";
        // ⚠ 對 Square(2) 呼叫時，高變成 3、寬仍為 2，立刻觸發 assert 失敗！
        shape->validate();
    }
    for (auto* shape : shapes) {
        delete shape;
    }
    return 0;
}
