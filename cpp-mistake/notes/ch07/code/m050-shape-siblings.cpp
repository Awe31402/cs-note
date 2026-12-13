// 正確示範：抽離抽象基底類別 Shape，讓 Rectangle 與 Square 成為兄弟類別（siblings）
// 對應原書 Ch7 §7.9 Mistake 50 Listing 7.17（補上標頭檔、virtual 解構子、const 與 unique_ptr）
#include <cassert>
#include <iostream>
#include <memory>
#include <vector>

// 抽象基底類別：只定義所有形狀共同擁有的行為介面
class Shape {
public:
    virtual ~Shape() = default;
    virtual double area() const = 0;
    virtual double perimeter() const = 0;
    virtual void validate() const = 0;
};

// Rectangle 與 Square 各自維護獨立的資料成員與不變式，互不干擾
class Rectangle : public Shape {
private:
    double height;
    double width;
public:
    Rectangle(double h, double w) : height(h), width(w) {}
    double area() const override { return height * width; }
    double perimeter() const override { return (height + width) * 2; }
    void validate() const override { assert(height >= 0 && width >= 0); }
};

class Square : public Shape {
private:
    double side;
public:
    explicit Square(double s) : side(s) {}
    double area() const override { return side * side; }
    double perimeter() const override { return side * 4; }
    void validate() const override { assert(side >= 0); }
};

int main() {
    std::vector<std::unique_ptr<Shape>> shapes;
    shapes.push_back(std::make_unique<Square>(2));
    shapes.push_back(std::make_unique<Rectangle>(3, 4));

    // 每個衍生類別皆可完美替換為 Shape，滿足 LSP
    for (const auto& shape : shapes) {
        shape->validate();
        std::cout << "valid shape: area=" << shape->area()
                  << ", perimeter=" << shape->perimeter() << '\n';
    }
    return 0;
}
