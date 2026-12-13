// 結構化繫結：好讀；但它是照「位置」綁，不是照「名字」
#include <array>
#include <iostream>
#include <map>
#include <string>
#include <tuple>
#include <type_traits>

#ifndef SWAPPED
using Student = std::tuple<std::string, int, double>;    // name, age, gpa
#else
using Student = std::tuple<std::string, double, int>;    // 有人把 age 和 gpa 對調了
#endif

struct Point { int x; int y; };
class Hidden { int secret = 1; public: int pub = 2; };

int main() {
    Student s("Susan", 23, 3.85);
#ifdef SWAPPED
    s = Student("Susan", 3.85, 23);
#endif
    // 原書 Listing 3.17
    auto [name, age, gpa] = s;
    std::cout << "student " << name << ", " << age << " years old, carries a " << gpa << '\n';
    std::cout << std::boolalpha << "age 的型別是 int？" << std::is_same_v<decltype(age), int> << '\n';

    // auto 是複製；auto& 才是綁到原物件
    auto& [rname, rage, rgpa] = s;
    rage = 24;
    std::cout << "改 rage 後：age(副本)=" << age << " get<1>(s)=" << std::get<1>(s) << '\n';

    // 不只 tuple：struct、陣列、std::array、map 的元素都可以
    Point p{3, 4};
    auto [x, y] = p;
    int arr[2] = {5, 6};
    auto [a0, a1] = arr;
    std::array<int, 2> sa{7, 8};
    auto [b0, b1] = sa;
    std::cout << "Point " << x << ',' << y << "  int[2] " << a0 << ',' << a1 << "  array " << b0 << ',' << b1 << '\n';

    std::map<std::string, int> ages{{"Ann", 30}, {"Bob", 40}};
    for (const auto& [who, how_old] : ages)
        std::cout << who << '=' << how_old << ' ';
    std::cout << '\n';
    std::cout << "Point 是 POD（trivial＋standard-layout）？" << (std::is_trivial_v<Point> && std::is_standard_layout_v<Point>) << '\n';

#ifdef PRIVATE
    auto [h] = Hidden{};          // 有 private 成員：不能拆
#endif
#ifdef COUNT
    auto [n1, n2] = s;            // 個數不對：編譯錯誤
#endif
}
