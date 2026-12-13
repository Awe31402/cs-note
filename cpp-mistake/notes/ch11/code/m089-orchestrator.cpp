// Mistake 89 修正示範（改寫自原書 Listing 11.16，改用範圍迴圈消除 -Wsign-compare 並補上邊界檢查）
// 將長函式拆為三個單一行為的小函式，再加上一個編排函式（orchestrator）協調順序
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

// 行為 1：單獨負責清理負數資料
std::vector<double> cleanse(const std::vector<double>& values) {
    std::vector<double> good;
    for (double v : values)
        if (v >= 0.0)
            good.push_back(v);
    return good;
}

// 行為 2：單獨負責計算算術平均數
double arith_mean(const std::vector<double>& values) {
    if (values.empty())
        throw std::invalid_argument("arith_mean 需要至少 1 筆資料");
    double sum = 0.0;
    for (double v : values)
        sum += v;
    return sum / static_cast<double>(values.size());
}

// 行為 3：單獨負責依給定平均數計算樣本標準差
double std_deviation(const std::vector<double>& values, double mean) {
    if (values.size() < 2)
        throw std::invalid_argument("樣本標準差需要至少 2 筆有效資料");
    double sum = 0.0;
    for (double v : values)
        sum += std::pow(v - mean, 2);
    return std::sqrt(sum / static_cast<double>(values.size() - 1));
}

// 編排函式（orchestrator）：封裝步驟順序，讓呼叫端（boss code）維持簡潔不微管理細節
double std_dev(const std::vector<double>& values) {
    std::vector<double> new_values = cleanse(values);
    double mean = arith_mean(new_values);
    return std_deviation(new_values, mean);
}

int main() {
    std::vector<double> values{3.14159, -1.23456, 2.71828};

    // 1. 呼叫端（boss code）的介面完全不變
    std::cout << "standard deviation is " << std_dev(values) << '\n';

    // 2. 拆開後每個子函式都能獨立複用與單元測試
    auto cleaned = cleanse(values);
    double mean = arith_mean(cleaned);
    std::cout << "[獨立驗證] cleaned.size()=" << cleaned.size()
              << ", mean=" << mean
              << ", std_deviation=" << std_deviation(cleaned, mean) << '\n';

    // 3. 邊界保護示範：若清理後只剩不到 2 筆資料，立即回報錯誤而非除以 0 算出 nan
    try {
        std::vector<double> only_one_valid{-5.0, 2.0, -1.0};
        std::cout << std_dev(only_one_valid) << '\n';
    } catch (const std::invalid_argument& ex) {
        std::cout << "[邊界攔截] " << ex.what() << '\n';
    }
    return 0;
}
