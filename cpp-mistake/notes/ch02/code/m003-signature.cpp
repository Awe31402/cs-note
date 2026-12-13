// 筆者補充：不只打錯字，簽章差一點點（少 const、參數型別不同）也一樣會「另開新函式」
#include <cstdio>

struct Base {
    virtual void draw() const { std::puts("Base::draw"); }
    virtual void scale(double) { std::puts("Base::scale"); }
    virtual ~Base() = default;
};
struct Derived : Base {
    void draw() { std::puts("Derived::draw"); }        // 少了 const
    void scale(float) { std::puts("Derived::scale"); } // double -> float
};
int main() {
    Derived d;
    Base& b = d;
    b.draw();      // 期待 Derived::draw
    b.scale(2.0);  // 期待 Derived::scale
}
