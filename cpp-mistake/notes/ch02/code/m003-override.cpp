// 原書 Listing 2.5（⚠ 錯誤示範：aria 打錯字）；-DUSE_OVERRIDE 時改成 Listing 2.6 的寫法
#include <iostream>
#include <string>
#include <vector>

#ifdef USE_OVERRIDE
#define OVR override
#else
#define OVR
#endif

struct Shape {
    std::string type;
    explicit Shape(const std::string& t) : type(t) {}
    virtual double area() const { return 0; }
    virtual ~Shape() = default;
};
struct Square : public Shape {
    double side;
    Square(double s) : Shape("square"), side(s) {}
    double aria() const OVR { return side * side; }   // 打錯字：aria
};
const static double pi = 3.1415927;
struct Circle : public Shape {
    double radius;
    Circle(double r) : Shape("circle"), radius(r) {}
    double area() const OVR { return pi * radius * radius; }
};
int main() {
    Square s(2);
    Circle c(2);
    std::vector<Shape*> shapes;
    shapes.push_back(&s);
    shapes.push_back(&c);
    for (auto* shape : shapes)
        std::cout << shape->type << ": " << shape->area() << '\n';
}
