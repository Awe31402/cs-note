// 正確示範：對應原書 Listing 6.17 / 6.18，並展示迭代器、range-based for 與 <numeric>/<algorithm>
// 在 std::vector、std::list、std::set 之間無縫切換
#include <algorithm>
#include <iostream>
#include <list>
#include <numeric>
#include <set>
#include <vector>

// 1. 原書 Listing 6.17（C++98 顯式 const_iterator：vector）
double sum_vector_cpp98(const std::vector<double>& values) {
    double total = 0.0;
    for (std::vector<double>::const_iterator it = values.begin();
         it != values.end(); ++it) {
        total += *it;
    }
    return total;
}

// 2. 原書 Listing 6.18（C++98 顯式 const_iterator：set）
double sum_set_cpp98(const std::set<double>& values) {
    double total = 0.0;
    for (std::set<double>::const_iterator it = values.begin();
         it != values.end(); ++it) {
        total += *it;
    }
    return total;
}

// 3. 泛型迭代器寫法（C++11 auto + cbegin/cend）：vector / list / set 完全通用
template <typename Container>
double sum_with_iterator(const Container& values) {
    double total = 0.0;
    for (auto it = values.cbegin(); it != values.cend(); ++it) {
        total += *it;
    }
    return total;
}

// 4. Range-based for（C++11）：底層即使用 begin()/end() 迭代器
template <typename Container>
double sum_with_range_for(const Container& values) {
    double total = 0.0;
    for (const auto& v : values) {
        total += v;
    }
    return total;
}

// 5. 標準演算法（<numeric> std::accumulate）：注意初始值必須寫 0.0（double）避免整數截斷
template <typename Container>
double sum_with_accumulate(const Container& values) {
    return std::accumulate(values.cbegin(), values.cend(), 0.0);
}

int main() {
    std::vector<double> vec = { 3.14, 2.78, 3.45, 7.77 };
    // 從 std::vector 切換成 std::list，所有基於迭代器的函式完全不必修改
    std::list<double> lst = { 3.14, 2.78, 3.45, 7.77 };

    // 原書 Listing 6.18：重複插入 3.45 與 7.77 會被 std::set 自動去重
    std::set<double> uniq_set;
    uniq_set.insert(3.14);
    uniq_set.insert(2.78);
    uniq_set.insert(3.45);
    uniq_set.insert(7.77);
    uniq_set.insert(3.45);
    uniq_set.insert(7.77);

    std::cout << "=== 1. 原書 C++98 顯式迭代器（Listing 6.17 / 6.18）===\n";
    std::cout << "vector sum = " << sum_vector_cpp98(vec) << '\n';
    std::cout << "set    sum = " << sum_set_cpp98(uniq_set)
              << " (size=" << uniq_set.size() << ", 重複值已自動忽略)\n";

    std::cout << "\n=== 2. C++11 auto 迭代器（vector / list / set 無縫共用）===\n";
    std::cout << "vector = " << sum_with_iterator(vec) << '\n';
    std::cout << "list   = " << sum_with_iterator(lst) << '\n';
    std::cout << "set    = " << sum_with_iterator(uniq_set) << '\n';

    std::cout << "\n=== 3. C++11 range-based for ===\n";
    std::cout << "vector = " << sum_with_range_for(vec) << '\n';
    std::cout << "list   = " << sum_with_range_for(lst) << '\n';
    std::cout << "set    = " << sum_with_range_for(uniq_set) << '\n';

    std::cout << "\n=== 4. <numeric> std::accumulate 與 <algorithm> std::count_if ===\n";
    std::cout << "accumulate(vector) = " << sum_with_accumulate(vec) << '\n';
    std::cout << "accumulate(list)   = " << sum_with_accumulate(lst) << '\n';
    std::cout << "accumulate(set)    = " << sum_with_accumulate(uniq_set) << '\n';

    auto gt_three = [](double v) { return v > 3.0; };
    std::cout << "count_if(>3.0) vector = "
              << std::count_if(vec.cbegin(), vec.cend(), gt_three) << '\n';
    std::cout << "count_if(>3.0) list   = "
              << std::count_if(lst.cbegin(), lst.cend(), gt_three) << '\n';
    return 0;
}
