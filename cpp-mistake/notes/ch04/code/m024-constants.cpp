// 常數：位數分隔符號、std::numbers、使用者定義字面值（UDL）、std::chrono
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numbers>

const int SEC_PER_YEAR_BOOK = 315360000;                   // 原書 Listing 4.16：多了一個 0
constexpr int SEC_PER_YEAR = 31'536'000;                   // C++14 位數分隔符號
constexpr int SEC_PER_YEAR_CALC = 365 * 24 * 60 * 60;      // 筆者：讓編譯器算
static_assert(SEC_PER_YEAR == SEC_PER_YEAR_CALC);

const double pi_book = 3.1415927;

// 原書 Listing 4.17 的 UDL：只有 long double 版
constexpr double operator""_deg_in_rad(long double d) { return d * std::numbers::pi / 180; }
#ifdef INT_OVERLOAD
constexpr double operator""_deg_in_rad(unsigned long long d) { return d * std::numbers::pi / 180; }
#endif

// 筆者：一般函式也很清楚
constexpr double deg_to_rad(double d) { return d * std::numbers::pi / 180; }

int main() {
    std::cout << "原書 SEC_PER_YEAR=" << SEC_PER_YEAR_BOOK << "，正確是 " << SEC_PER_YEAR
              << "（365*24*60*60=" << SEC_PER_YEAR_CALC << "）\n";
    std::cout << std::setprecision(17)
              << "pi_book          = " << pi_book << '\n'
              << "std::numbers::pi = " << std::numbers::pi << '\n'
              << "差 = " << pi_book - std::numbers::pi << '\n';
    double r = 6'371'000;                                   // 地球半徑（公尺）
    std::cout << std::setprecision(6) << "半徑 6371 km 的圓周差 = " << 2 * (pi_book - std::numbers::pi) * r << " 公尺\n";

    std::cout << "90.0_deg_in_rad = " << 90.0_deg_in_rad << "  deg_to_rad(45) = " << deg_to_rad(45) << '\n';
#ifdef INT_LITERAL
    std::cout << 90_deg_in_rad << '\n';                     // 只有 long double 版時：整數字面值找不到
#endif

    using namespace std::chrono_literals;
    auto t = 1h + 30min + 15s;                              // 型別就是單位
    std::cout << "1h + 30min + 15s = " << std::chrono::duration_cast<std::chrono::seconds>(t).count() << " 秒\n";
    std::cout << "一年（365 天）= " << std::chrono::duration_cast<std::chrono::seconds>(std::chrono::days{365}).count() << " 秒\n";
    constexpr int mask = 0b1111'0000;                       // 二進位也能分隔
    std::cout << "0b1111'0000 = " << mask << '\n';
}
