// Mistake 89 錯誤示範（節錄自原書 Listing 11.15，補上標頭檔以便編譯）
// 一個過長函式塞進三種行為：資料清理、算術平均、標準差，且函式名稱未透露清理動作
#include <cmath>
#include <iostream>
#include <vector>

// ⚠ 函式名稱只說 std_dev，實際上暗中過濾了負數並同時計算平均數與標準差
double std_dev(const std::vector<double>& values) {
    // 行為 1：資料清理（過濾負數）—— 呼叫端看函式名完全猜不到
    std::vector<double> new_values;
    for (int i = 0; i < values.size(); ++i)
        if (values[i] >= 0)
            new_values.push_back(values[i]);

    // 行為 2：計算算術平均數
    double sum = 0.0;
    for (int i = 0; i < new_values.size(); ++i)
        sum += new_values[i];
    double mean = sum / new_values.size();

    // 行為 3：計算樣本標準差
    sum = 0.0;
    for (int i = 0; i < new_values.size(); ++i)
        sum += std::pow(new_values[i] - mean, 2);
    return std::sqrt(sum / (new_values.size() - 1));
}

int main() {
    std::vector<double> values;
    values.push_back(3.14159);
    values.push_back(-1.23456);
    values.push_back(2.71828);
    std::cout << "standard deviation is " << std_dev(values) << '\n';
    return 0;
}
