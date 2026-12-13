// ⚠ 錯誤示範：對照原書 Listing 12.15，加上 IEEE 754 binary64 位元與高精度十進位實測
#include <bit>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string_view>

void inspect_double(std::string_view label, double v) {
    // 透過 C++20 std::bit_cast 讀取 IEEE 754 double 的原始 64 位元表示
    const auto bits = std::bit_cast<std::uint64_t>(v);
    const std::uint64_t sign = (bits >> 63) & 0x1ULL;
    const std::uint64_t exp  = (bits >> 52) & 0x7FFULL;
    const std::uint64_t frac = bits & 0x000FFFFFFFFFFFFFULL;

    std::cout << std::left << std::setw(10) << label
              << " | dec(20)=" << std::setprecision(20) << std::setw(24) << v
              << std::right
              << " | hex=0x" << std::hex << std::setfill('0') << std::setw(16) << bits
              << std::dec << std::setfill(' ')
              << " | s=" << sign << " exp=" << exp
              << " frac=0x" << std::hex << std::setfill('0') << std::setw(13) << frac
              << std::dec << std::setfill(' ') << '\n';
}

int main() {
    // 1. 原書 Listing 12.15：100.0 / 3 與 33.3333333333 直接用 == 比較
    double amount = 100.0 / 3;
    std::cout << "[Listing 12.15] (100.0 / 3 == 33.3333333333) -> "
              << (amount == 33.3333333333 ? "true" : "false") << '\n';
    std::cout << "  100.0 / 3 (precision 18): " << std::setprecision(18) << amount << '\n';
    std::cout << "  100.0 / 3 (precision 20): " << std::setprecision(20) << amount << "\n\n";

    // 2. 經典 IEEE 754 陷阱：0.1 + 0.2 != 0.3
    double a = 0.1;
    double b = 0.2;
    double sum = a + b;
    double c = 0.3;
    std::cout << "[IEEE 754] (0.1 + 0.2 == 0.3) -> "
              << (sum == c ? "true" : "false") << '\n';
    inspect_double("0.1", a);
    inspect_double("0.2", b);
    inspect_double("0.1 + 0.2", sum);
    inspect_double("0.3", c);
    inspect_double("100.0 / 3", amount);

    const auto diff_ulps = std::bit_cast<std::uint64_t>(sum)
                         - std::bit_cast<std::uint64_t>(c);
    std::cout << "ULP difference between (0.1 + 0.2) and 0.3: " << diff_ulps << " ULP\n";
    return 0;
}
