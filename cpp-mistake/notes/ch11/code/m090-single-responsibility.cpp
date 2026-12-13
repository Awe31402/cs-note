// Mistake 90 修正示範：原書 Listing 11.18 單一職責拆分 + 原書挑戰題（函式樣板）+ C++11 lambda
#include <algorithm>
#include <functional>
#include <iostream>
#include <iterator>
#include <vector>

// 1. 原書 Listing 11.18：拆成兩個單一職責函式（改用範圍迴圈消除 -Wsign-compare）
std::vector<double> filter_above(const std::vector<double>& values) {
    std::vector<double> new_values;
    for (double v : values)
        if (v > 0.0)
            new_values.push_back(v);
    return new_values;
}

std::vector<double> filter_below(const std::vector<double>& values) {
    std::vector<double> new_values;
    for (double v : values)
        if (v < 0.0)
            new_values.push_back(v);
    return new_values;
}

// 2. 原書 Solution 結尾挑戰題：以函式樣板接收比較子（std::greater / std::less）
template <typename Compare>
std::vector<double> filter_by(const std::vector<double>& values,
                              Compare comp,
                              double threshold = 0.0) {
    std::vector<double> result;
    for (double v : values)
        if (comp(v, threshold))
            result.push_back(v);
    return result;
}

void print_vec(const char* label, const std::vector<double>& vec) {
    std::cout << label << ": ";
    for (double v : vec)
        std::cout << v << ' ';
    std::cout << '\n';
}

int main() {
    std::vector<double> values{3.14159, -1.23456, 2.71828, -3.14159};

    // 原書 Listing 11.18：呼叫端語意一目了然，無需查閱實作即可看懂
    print_vec("[Listing 11.18] filter_above", filter_above(values));
    print_vec("[Listing 11.18] filter_below", filter_below(values));

    // 原書挑戰題：以標準函式物件傳入比較規則，零執行期分支負擔
    print_vec("[Template 挑戰] greater<double>",
              filter_by(values, std::greater<double>{}, 0.0));
    print_vec("[Template 挑戰] less<double>   ",
              filter_by(values, std::less<double>{}, 0.0));

    // 現代 C++11：直接用 std::copy_if 搭配 lambda（呼應 Mistake 23）
    std::vector<double> positive;
    std::copy_if(values.begin(), values.end(), std::back_inserter(positive),
                 [](double v) { return v > 0.0; });
    print_vec("[C++11 copy_if] lambda > 0    ", positive);

    return 0;
}
