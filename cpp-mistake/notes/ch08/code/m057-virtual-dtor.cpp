// 正確寫法：多型基底類別 Shape 宣告 virtual 解構子（對應原書 Listing 8.16 + 延伸示範）
// 編譯測試：
//   g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m057-virtual-dtor.cpp -o /tmp/m057-good && /tmp/m057-good

#include <iostream>
#include <memory>

class Point {
private:
    double x;
    double y;
public:
    Point(double x, double y) : x(x), y(y) {}
};

class Shape {
private:
    Point* location;
public:
    Shape(double x, double y) : location(new Point(x, y)) {}
    virtual ~Shape() {
        delete location;
        std::cout << "~Shape\n";
    }
    virtual double area() const = 0;
};

class Square : public Shape {
private:
    double* side;
public:
    Square(double side, double x, double y)
        : Shape(x, y), side(new double(side)) {}
    ~Square() override {
        delete side;
        std::cout << "~Square\n";
    }
    double area() const override { return *side * *side; }
};

int main() {
    std::cout << "=== 1. 原書 Listing 8.16：raw pointer + delete ===\n";
    Shape* s = new Square(2.5, 0, 0);
    std::cout << s->area() << '\n';
    delete s;

    std::cout << "=== 2. Modern C++：std::unique_ptr<Shape> ===\n";
    std::unique_ptr<Shape> u = std::make_unique<Square>(3.0, 1, 2);
    std::cout << u->area() << '\n';
    return 0;
}
