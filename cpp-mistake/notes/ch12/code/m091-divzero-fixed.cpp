// 正確寫法（改寫自原書 Listing 12.2，補齊標頭檔、改用 const& 捕獲例外，並示範 IEEE 754 浮點除以零）
#include <cfenv>
#include <climits>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

bool divides(int b, int a) {
    // 事前檢查除數為零，主動拋出 C++ 例外
    if (b == 0)
        throw std::invalid_argument("divisor is zero");
    // 額外防護：二補數系統上 INT_MIN % -1 同樣會觸發有號溢位 UB / SIGFPE
    if (a == INT_MIN && b == -1)
        return true; // 數學上 -1 整除任何整數，餘數為 0
    return a % b == 0;
}

int main() {
    std::cout << "=== 1. 事前檢查並拋出 C++ 例外 ===\n";
    int x = 0;
    int y = 42;
    try {
        if (divides(x, y))
            std::cout << x << " divides " << y << '\n';
    } catch (const std::invalid_argument& ex) { // 以 const 參考捕獲（對照 Mistake 81）
        std::cout << "caught exception: " << ex.what() << '\n';
    }

    // 正常路徑驗證
    if (divides(6, 42))
        std::cout << "6 divides 42\n";
    if (divides(-1, INT_MIN))
        std::cout << "-1 divides INT_MIN (safe)\n";

    std::cout << "\n=== 2. IEEE 754 浮點數除以零（不觸發 SIGFPE，改產出 inf / -inf / nan）===\n";
    std::cout << "IEEE 754 (is_iec559): "
              << std::boolalpha << std::numeric_limits<double>::is_iec559 << '\n';

    volatile double zero = 0.0; // 用 volatile 避免編譯期常數折疊，讓 FPU 實跑並設旗標
    std::feclearexcept(FE_ALL_EXCEPT);
    double pos_inf = 1.0 / zero;
    bool divzero_flag = std::fetestexcept(FE_DIVBYZERO) != 0;

    double neg_inf = -1.0 / zero;

    std::feclearexcept(FE_ALL_EXCEPT);
    double not_a_num = 0.0 / zero;
    bool invalid_flag = std::fetestexcept(FE_INVALID) != 0;

    std::cout << " 1.0 / 0.0 = " << pos_inf
              << " (isfinite=" << std::isfinite(pos_inf)
              << ", FE_DIVBYZERO=" << divzero_flag << ")\n";
    std::cout << "-1.0 / 0.0 = " << neg_inf
              << " (isinf=" << std::isinf(neg_inf) << ")\n";
    std::cout << " 0.0 / 0.0 = " << not_a_num
              << " (isnan=" << std::isnan(not_a_num)
              << ", FE_INVALID=" << invalid_flag << ")\n";
    return 0;
}
