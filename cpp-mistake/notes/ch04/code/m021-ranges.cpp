// 原書 Listing 4.8（三個迴圈）vs 4.9（ranges 管線）；兩個原書 bug 一起實測
#include <algorithm>   // std::ranges::count_if 在這裡
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <ranges>
#include <vector>

int loops(std::vector<int> vals) {               // Listing 4.8
    for (auto v : vals)                          // ⚠ v 是副本：改了也不會寫回 vals
        if (v < 0)
            v = -v;
    std::vector<int> evens;
    for (const auto v : vals)
        if (v % 2 == 0)
            evens.push_back(v);
    int sum = 0;
    for (const auto v : evens)
        sum += v;
    return sum;
}

int pipeline(const std::vector<int>& vals) {     // Listing 4.9
    auto evens = vals
        | std::views::transform([](int x) { return std::abs(x); })
        | std::views::filter([](int x) { return x % 2 == 0; });
    return std::accumulate(evens.begin(), evens.end(), 0);   // evens 是 view：沒有第二個容器
}

int main() {
    std::vector<int> book{42, 3, 7 -9, 0, 22, 23, -7, 22};      // 原書原樣：7 -9 少了逗號
    std::vector<int> fixed{42, 3, 7, -9, 0, 22, 23, -7, 22};
    std::cout << "原書的初始值有 " << book.size() << " 個，第 3 個是 " << book[2] << '\n';
    std::cout << "原書資料：loops=" << loops(book) << " pipeline=" << pipeline(book) << "  ← 兩個 listing 結果不同\n";
    std::cout << "補逗號後：loops=" << loops(fixed) << " pipeline=" << pipeline(fixed) << '\n';
    std::vector<int> neg_even{-4, 2};
    std::cout << "{-4, 2}  ：loops=" << loops(neg_even) << " pipeline=" << pipeline(neg_even) << "  ← loops 的 abs 沒生效\n";

    // view 是懶惰的：要用的時候才算
    int calls = 0;
    auto lazy = fixed | std::views::transform([&](int x) { ++calls; return x * 2; });
    std::cout << "建好 view 後呼叫次數=" << calls;
    for (int x : lazy | std::views::take(2)) (void)x;
    std::cout << "，取前 2 個後=" << calls << '\n';

    // filter 之後再接 transform：filter 的條件會被呼叫幾次？
    int pred = 0;
    auto f = fixed | std::views::filter([&](int x) { ++pred; return x % 2 == 0; });
    int s1 = 0; for (int x : f) s1 += x;
    int s2 = 0; for (int x : f) s2 += x;
    std::cout << "filter 走兩遍，條件被呼叫 " << pred << " 次（9 個元素）\n";

    // C++20 ranges 演算法：直接傳容器
    std::cout << "ranges::count_if(偶數)=" << std::ranges::count_if(fixed, [](int x) { return x % 2 == 0; }) << '\n';
#ifdef CONST_FILTER
    const auto cf = fixed | std::views::filter([](int x) { return x > 0; });
    for (int x : cf) (void)x;                    // filter_view 沒有 const 的 begin()
#endif
}
