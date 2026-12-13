// Mistake 26：變數全宣告在函式開頭
// -DBOOK51 : 原書 Listing 5.1；-DBOOK52 : 原書 Listing 5.2；預設：筆者版本
#include <algorithm>
#include <iostream>
#include <limits>
#include <optional>
#include <vector>

#if defined(BOOK51)
int maximum(const std::vector<int>& values) {
    int max = 0;
    int pos;
    // assume code here that uses pos ...
    pos = 1;
    for (; pos < values.size(); ++pos)
        if (values[pos] > max)
            max = values[pos];
    return max;
}
#elif defined(BOOK52)
int maximum(const std::vector<int>& values) {
    int max = values[0];
    for (int pos = 1; pos < values.size(); ++pos)
        if (values[pos] > max)
            max = values[pos];
    return max;
}
#else
// 空的時候沒有最大值：用 optional 講清楚
std::optional<int> maximum(const std::vector<int>& values) {
    if (values.empty()) return std::nullopt;
    return *std::ranges::max_element(values);
}
#endif

#ifdef UNINIT
int f(bool b) {
    int x;            // 沒初始化
    if (b) x = 42;
    return x;         // b 為 false 時讀到垃圾
}
#endif

int main([[maybe_unused]] int argc, char**) {
    std::vector<int> values;
    values.push_back(1);
    values.push_back(-2);
    values.push_back(-3);
#if defined(BOOK51) || defined(BOOK52)
    std::cout << "maximum({1,-2,-3}) = " << maximum(values) << '\n';
    std::vector<int> neg{-5, -2, -9};
    std::cout << "maximum({-5,-2,-9}) = " << maximum(neg) << '\n';
#else
    std::cout << "maximum({1,-2,-3}) = " << *maximum(values) << '\n';
    std::vector<int> neg{-5, -2, -9};
    std::cout << "maximum({-5,-2,-9}) = " << *maximum(neg) << '\n';
    std::vector<int> empty;
    std::cout << "maximum({}) has_value = " << maximum(empty).has_value() << '\n';
#endif
#ifdef UNINIT
    std::cout << "f(argc > 1) = " << f(argc > 1) << '\n';
#endif
#ifdef EMPTY52
    std::vector<int> e;
    std::cout << "maximum({}) = " << maximum(e) << '\n';
#endif
    return 0;
}
