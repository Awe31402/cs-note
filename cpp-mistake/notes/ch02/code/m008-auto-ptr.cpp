// auto_ptr：C++11 淘汰，C++17 移除
#include <memory>
int main() {
    std::auto_ptr<int> a(new int(1));
    std::auto_ptr<int> b = a;   // 「複製」其實是搬走，a 變成空的
    return *b;
}
