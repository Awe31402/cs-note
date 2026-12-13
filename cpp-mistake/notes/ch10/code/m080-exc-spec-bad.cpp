// ⚠ 錯誤示範：對應原書 Ch10 §10.8 Mistake 80（Listing 10.15）
// 動態例外規格 throw(T) 在 C++11 已棄用、C++17 起正式移除（僅 C++14 以下能編譯）
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

double arith_mean(const std::vector<double>& values) {
    if (values.size() == 0)
        // 空向量會拋出 std::domain_error，而非 std::invalid_argument
        throw std::domain_error("missing values");
    double sum = 0.0;
    for (std::size_t i = 0; i < values.size(); ++i)
        sum += values[i];
    return sum / values.size();
}

// ⚠ 錯誤：以動態例外規格宣稱只會拋出 std::invalid_argument
double std_dev(const std::vector<double>& values)
        throw(std::invalid_argument) {
    // 先呼叫 arith_mean，若 values 為空會拋出未列於規格中的 std::domain_error
    double mean = arith_mean(values);
    if (values.size() < 2)
        throw std::invalid_argument("too few values");
    double sum = 0.0;
    for (std::size_t i = 0; i < values.size(); ++i)
        sum += std::pow(values[i] - mean, 2);
    return std::sqrt(sum / (values.size() - 1));
}

int main() {
    // 情況 1：原書 Listing 10.15 原本放入 2 個值（正常路徑，看不出問題）
    std::vector<double> values;
    values.push_back(3.14159);
    values.push_back(2.71828);
    try {
        std::cout << "[2 elements] standard deviation is " << std_dev(values) << '\n';
    } catch (...) {
        std::cout << "[2 elements] exception caught, but we did not crash\n";
    }

    // 情況 2：傳入空向量，觸發 arith_mean 拋出 std::domain_error -> 違反 throw(...) -> std::terminate()
    std::vector<double> empty_values;
    std::cout << "[0 elements] calling std_dev(empty_values)...\n" << std::flush;
    try {
        std::cout << "standard deviation is " << std_dev(empty_values) << '\n';
    } catch (...) {
        // 永遠到不了這裡：違反動態例外規格會直接呼叫 std::unexpected() -> std::terminate()
        std::cout << "[0 elements] exception caught, but we did not crash\n";
    }
    return 0;
}
