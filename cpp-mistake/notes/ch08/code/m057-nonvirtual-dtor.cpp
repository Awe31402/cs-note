// ⚠ 錯誤示範：多型基底類別 Shape 的解構子未加 virtual（對應原書 Listing 8.15）
// 編譯測試：
//   g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch08/code/m057-nonvirtual-dtor.cpp -o /tmp/m057-bad && /tmp/m057-bad
//   g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m057-nonvirtual-dtor.cpp -o /tmp/m057-bad-asan && /tmp/m057-bad-asan

#include <iostream>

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
    ~Shape() {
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
    ~Square() {
        delete side;
        std::cout << "~Square\n";
    }
    double area() const override { return *side * *side; }
};

int main() {
    Shape* s = new Square(2.5, 0, 0);
    std::cout << s->area() << '\n';
    delete s; // 透過基底類別指標刪除衍生類別物件 -> 未定義行為 (UB)
    return 0;
}
