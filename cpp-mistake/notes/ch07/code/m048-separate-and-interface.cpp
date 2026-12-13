// 正確示範：修正 Mistake 48 的兩種策略
// 1) 水平分離互不相關的類別（對應 Listing 7.12，改以值語意避免洩漏）
// 2) 抽離純虛擬介面類別 Moveable（對應 Listing 7.13，補上 virtual 解構子與 unique_ptr）
#include <iostream>
#include <memory>
#include <vector>

namespace separate {

class Square {
private:
    double side;
    double offset;
public:
    explicit Square(double side) : side(side), offset(0) {}
    void move(int n) { offset += n * side; }
    double getOffset() const { return offset; }
    double area() const { return side * side; }
};

class Horse {
private:
    double height;
    double position;
public:
    explicit Horse(double height) : height(height), position(0) {}
    void move(int distance) { position += distance; }
    double getPosition() const { return position; }
};

void run() {
    std::cout << "=== 解法一：分離無關類別（Listing 7.12 精神）===\n";
    // 直接以值存放於各自容器，免手動 delete、無需 dynamic_cast
    std::vector<Square> squares;
    squares.emplace_back(1);
    for (auto& sq : squares) {
        sq.move(2);
        std::cout << "Square moved to (" << sq.getOffset()
            << ", " << sq.getOffset() << ")\n";
        std::cout << "Square area is " << sq.area() << '\n';
    }

    std::vector<Horse> horses;
    horses.emplace_back(15);
    for (auto& h : horses) {
        h.move(10);
        std::cout << "Horse moved " << h.getPosition() << " meters ahead\n";
    }
}

} // namespace separate

namespace interface_based {

// 介面類別（interface-like class）：只宣告純虛擬行為，不含實作狀態
class Moveable {
public:
    // 補上 virtual 解構子，確保透過基底指標刪除安全（見 Mistake 57）
    virtual ~Moveable() = default;
    virtual void move(int) = 0;
    virtual double getPosition() const = 0;
};

class Square : public Moveable {
private:
    double side;
    double offset;
public:
    explicit Square(double side) : side(side), offset(0) {}
    void move(int n) override { offset += n * side; }
    double getPosition() const override { return offset; }
    double area() const { return side * side; }
};

class Horse : public Moveable {
private:
    double height;
    double position;
public:
    explicit Horse(double height) : height(height), position(0) {}
    void move(int distance) override { position += distance; }
    double getPosition() const override { return position; }
};

void run() {
    std::cout << "=== 解法二：純虛擬介面 Moveable（Listing 7.13 精神）===\n";
    std::vector<std::unique_ptr<Moveable>> movers;
    movers.push_back(std::make_unique<Square>(1));
    movers.push_back(std::make_unique<Horse>(15));

    // 統一以 Moveable 介面操作，完全不需要 dynamic_cast
    for (const auto& m : movers) {
        m->move(2);
        std::cout << "Mover moved " << m->getPosition() << " units\n";
    }
}

} // namespace interface_based

int main() {
    separate::run();
    interface_based::run();
    return 0;
}
