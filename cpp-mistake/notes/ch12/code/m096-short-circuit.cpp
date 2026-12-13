// Mistake 96: 修正版（對應原書 Listing 12.12 與現代 C++ 改善版）
// 移除多餘的 else 關鍵字，以短路護衛子句（guard clauses）降低縮排層數
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <vector>

// 對應原書 Listing 12.12（修正原書 size() == 1 筆誤，並改用 std::size_t 消除有號無號比較警告）
double mean(const std::vector<double>& values) {
    const std::size_t size = values.size();
    if (size == 0)
        throw std::invalid_argument("no values to average");
    if (size == 1)
        return values[0];

    double sum = 0.0;
    for (std::size_t i = 0; i < size; ++i)
        sum += values[i];
    return sum / static_cast<double>(size);
}

// 延伸：現代 C++ 搭配 range-based for，讓主計算更精簡
double meanModern(const std::vector<double>& values) {
    if (values.empty())
        throw std::invalid_argument("no values to average");
    if (values.size() == 1)
        return values.front();

    double sum = 0.0;
    for (double v : values)
        sum += v;
    return sum / static_cast<double>(values.size());
}

int main() {
    std::cout << "=== 1. 多筆元素（對應原書 main）===\n";
    std::vector<double> values{3.14159, 2.71828};
    std::cout << "mean       = " << mean(values) << '\n';
    std::cout << "meanModern = " << meanModern(values) << '\n';

    std::cout << "=== 2. 單筆元素（短路返回）===\n";
    std::cout << "single     = " << meanModern({42.0}) << '\n';

    std::cout << "=== 3. 空容器（短路拋例外）===\n";
    try {
        std::cout << meanModern({}) << '\n';
    } catch (const std::invalid_argument& e) {
        std::cout << "caught invalid_argument: " << e.what() << '\n';
    }
    return 0;
}
