// Mistake 90 錯誤示範（節錄自原書 Listing 11.17，補上標頭檔以便編譯）
// 用布林旗標（flag argument）把兩種過濾行為塞進同一個函式，呼叫端語意晦澀難懂
#include <iostream>
#include <vector>

// ⚠ 單一函式身兼兩職，靠布林旗標 less_than 在迴圈內切換行為
std::vector<double> cleanse(const std::vector<double>& values,
                            bool less_than) {
    std::vector<double> new_values;
    for (int i = 0; i < values.size(); ++i)
        if (less_than) {
            if (values[i] < 0)
                new_values.push_back(values[i]);
        } else
            if (values[i] > 0)
                new_values.push_back(values[i]);
    return new_values;
}

int main() {
    std::vector<double> values;
    values.push_back(3.14159);
    values.push_back(-1.23456);
    values.push_back(2.71828);
    values.push_back(-3.14159);

    // ⚠ 讀者看到 false / true 完全不知道代表「保留正數」還是「剔除負數」
    std::vector<double> above = cleanse(values, false);
    for (int i = 0; i < above.size(); ++i)
        std::cout << above[i] << ' ';
    std::cout << '\n';

    std::vector<double> below = cleanse(values, true);
    for (int i = 0; i < below.size(); ++i)
        std::cout << below[i] << ' ';
    std::cout << '\n';
    return 0;
}
