// auto 的好處與三個陷阱：倒數迴圈、複製、auto i = 0 不是 size_t
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

struct Student {
    std::string name;
    const std::string& getName() const { return name; }
};

int main(int argc, char**) {
    std::vector<int> values;
    for (auto i = 0; i < 10; ++i)          // 原書 Listing 3.4：auto i = 0 推導成 int，不是 size_t
        values.push_back(i * 2);
    auto i0 = 0;
    auto sz = values.size();
    std::cout << std::boolalpha
              << "auto i0 = 0 是 int？" << std::is_same_v<decltype(i0), int> << '\n'
              << "auto sz = size() 是 size_t？" << std::is_same_v<decltype(sz), std::size_t> << '\n';

    // auto 會丟掉參考和 const
    Student s{"Samuel"};
    auto name1 = s.getName();               // std::string：複製一份
    auto& name2 = s.getName();              // const std::string&：不複製
    s.name = "Sam";
    std::cout << "name1=" << name1 << "（副本，沒跟著變） name2=" << name2 << "（參考，跟著變）\n"
              << "decltype(name1) 是 std::string？" << std::is_same_v<decltype(name1), std::string> << '\n'
              << "decltype(name2) 是 const std::string&？" << std::is_same_v<decltype(name2), const std::string&> << '\n';

    // 原書 Listing 3.5：倒數迴圈
    if (argc > 1) {
        long n = 0;
        for (auto i = values.size() - 1; i >= 0; --i) {   // size_t 永遠 >= 0
            std::cout << values[i] << ' ';
            if (++n > 12) { std::cout << "…（跑了 " << n << " 圈還沒停，i=" << i << "）\n"; break; }
        }
    }
    // 修正法：從 size() 倒數到 1，用 i - 1 當索引
    for (auto i = values.size(); i > 0; --i)
        std::cout << values[i - 1] << ' ';
    std::cout << '\n';
}
