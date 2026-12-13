// 正確寫法：對應原書 Ch10 §10.8 Mistake 80（Listing 10.16）與 Modern C++ noexcept 對照
#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <vector>

double arith_mean(const std::vector<double>& values) {
    if (values.empty())
        throw std::domain_error("missing values");
    double sum = 0.0;
    for (std::size_t i = 0; i < values.size(); ++i)
        sum += values[i];
    return sum / values.size();
}

// 移除動態例外規格，且先檢查本地前置條件再呼叫其他函式
double std_dev(const std::vector<double>& values) {
    if (values.size() < 2)
        throw std::invalid_argument("too few values");
    double mean = arith_mean(values);
    double sum = 0.0;
    for (std::size_t i = 0; i < values.size(); ++i)
        sum += std::pow(values[i] - mean, 2);
    return std::sqrt(sum / (values.size() - 1));
}

// Modern C++（C++11+）：僅在「確實保證絕不拋出例外」的函式上標記 noexcept
double square_diff(double x, double mean) noexcept {
    const double d = x - mean;
    return d * d;
}

void run_case(const char* label, const std::vector<double>& values) {
    try {
        const double sd = std_dev(values);
        std::cout << "[" << label << "] standard deviation is " << sd << '\n';
    } catch (const std::exception& ex) {
        std::cout << "[" << label << "] caught exception: " << ex.what() << '\n';
    }
}

int main() {
    run_case("2 elements", {3.14159, 2.71828});
    run_case("1 element ", {3.14159});
    run_case("0 elements", {});

    // 查詢編譯期 noexcept 屬性（noexcept 運算子）
    std::cout << "noexcept(square_diff): " << std::boolalpha
              << noexcept(square_diff(1.0, 2.0)) << '\n';
    std::cout << "noexcept(std_dev)    : "
              << noexcept(std_dev(std::vector<double>{})) << '\n';
    return 0;
}
