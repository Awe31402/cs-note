// uniform initialization：好處（擋窄化、一行建好容器）與陷阱（initializer_list 建構子優先）
#include <initializer_list>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

struct Point { int x; int y; };               // aggregate：可以 {1, 2}，C++20 可以 {.x = 1, .y = 2}

int main() {
    // 原書 Listing 3.10：push_back 一個一個放
    std::vector<int> v1;
    for (int i = 0; i < 10; ++i) v1.push_back(i);
    v1.push_back(33);
    v1.push_back(42);
    int count1 = v1.size();                   // size_t -> int，默默窄化（-Wall -Wextra 不警告）

    // 原書 Listing 3.11：大括號
    std::vector<int> v2{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 33, 42};
    auto count2{v2.size()};
    std::cout << "count1=" << count1 << " count2=" << count2
              << std::boolalpha << " count2 是 size_t？" << std::is_same_v<decltype(count2), std::size_t> << '\n';

    // 陷阱一：auto x = {…} 是 initializer_list，auto x{…} 才是元素型別（C++17 起）
    auto a = {42};
    auto b{42};
    std::cout << "auto a = {42} 是 initializer_list<int>？" << std::is_same_v<decltype(a), std::initializer_list<int>>
              << "  auto b{42} 是 int？" << std::is_same_v<decltype(b), int> << '\n';

    // 陷阱二：有 initializer_list 建構子時，{} 一定先選它
    std::vector<int> p(10, 1);                // 10 個 1
    std::vector<int> q{10, 1};                // 兩個元素：10 和 1
    std::vector<int> r(10);                   // 10 個 0
    std::vector<int> s{10};                   // 一個元素：10
    std::cout << "v(10, 1).size()=" << p.size() << "  v{10, 1}.size()=" << q.size()
              << "  v(10).size()=" << r.size() << "  v{10}.size()=" << s.size() << '\n';
    std::string s1(3, 'x');                   // "xxx"
    std::string s2{3, 'x'};                   // "\3x"：兩個字元
    std::cout << "string(3,'x')=\"" << s1 << "\" size " << s1.size()
              << "  string{3,'x'} size " << s2.size() << '\n';

    // 好處：aggregate 與 C++20 designated initializer
    Point pt{.x = 1, .y = 2};
    std::cout << "Point{.x = 1, .y = 2} -> " << pt.x << ',' << pt.y << '\n';

#ifdef NARROW
    double d = 3.7;
    int i1 = d;                               // OK：默默變 3
    int i2{d};                                // 錯：窄化
    int c3{v2.size()};                        // 錯：size_t -> int 也是窄化
#endif
}
