// 原書 Listing 3.8（自己寫 sum、find）vs 3.9（標準演算法），加上 accumulate 初始值的陷阱
#include <algorithm>
#include <iostream>
#include <numeric>     // std::accumulate 在這裡（不是 <functional>）
#include <vector>

// Listing 3.8：自己寫
template <typename T>
T sum(const std::vector<T>& values) {
    T total = (T)0;
    for (auto val : values)
        total += val;
    return total;
}
template <typename T>
bool find(const std::vector<T> values, T key) {   // ⚠ 傳值：整個 vector 複製一份
    for (auto val : values)
        if (val == key)
            return true;
    return false;
}

int main() {
    std::vector<int> v{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    std::cout << "自己寫：sum=" << sum(v) << " find(4)=" << find(v, 4) << '\n';

    // Listing 3.9：標準演算法
    std::cout << "標準：accumulate=" << std::accumulate(v.begin(), v.end(), 0);
    auto it = std::find(v.begin(), v.end(), 4);
    std::cout << " find(4)=" << (it != v.end()) << '\n';

    // 其他常見的「自己寫過很多次」的演算法
    std::cout << "count_if(偶數)=" << std::count_if(v.begin(), v.end(), [](int x) { return x % 2 == 0; })
              << " max=" << *std::max_element(v.begin(), v.end())
              << " any_of(>9)=" << std::any_of(v.begin(), v.end(), [](int x) { return x > 9; }) << '\n';

    // 筆者補充：accumulate 的結果型別 = 初始值的型別
    std::vector<double> prices{0.5, 0.5, 0.5};
    std::cout << "accumulate(prices, 0)   = " << std::accumulate(prices.begin(), prices.end(), 0) << "  ← 0 是 int，每一步都截斷\n";
    std::cout << "accumulate(prices, 0.0) = " << std::accumulate(prices.begin(), prices.end(), 0.0) << '\n';
}
