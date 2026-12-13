// 正確寫法：對照原書 Listing 12.16（絕對誤差），再延伸實測絕對誤差 vs 相對誤差
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>

// 原書 Listing 12.16：純絕對誤差（delta-epsilon）比較
bool close_enough_abs(double value, double target, double epsilon = 1e-14) {
    return std::fabs(value - target) < epsilon;
}

// 進階實務版：結合絕對誤差（處理接近 0）與相對誤差（處理大數與極小數），並排除 NaN / Inf 陷阱
bool nearly_equal(double a, double b,
                  double rel_eps = 1e-12,
                  double abs_eps = 1e-15) {
    // 處理完全相等（包含同號 Inf）
    if (a == b)
        return true;
    // 若任一為 NaN 或 Inf（走到這裡表示兩者不等），必不相等
    if (!std::isfinite(a) || !std::isfinite(b))
        return false;

    const double diff = std::fabs(a - b);
    // 接近 0 時退回絕對誤差門檻
    if (diff <= abs_eps)
        return true;
    // 一般尺度的數值以較大者之量級按比例縮放誤差容忍度
    return diff <= rel_eps * std::max(std::fabs(a), std::fabs(b));
}

int main() {
    std::cout << std::boolalpha;

    // 1. 原書 Listing 12.16 測試
    double amount = 100.0 / 3;
    std::cout << "[Listing 12.16] close_enough_abs(100.0/3, 33.3333333333, 1e-10) = "
              << close_enough_abs(amount, 33.3333333333, 1e-10) << '\n';
    std::cout << "[0.1 + 0.2]     close_enough_abs(0.1 + 0.2, 0.3, 1e-14)         = "
              << close_enough_abs(0.1 + 0.2, 0.3, 1e-14) << "\n\n";

    // 2. 純絕對誤差的三大盲區 vs 混合相對誤差
    // (a) 大數：1e16 附近 1 ULP 已經是 2.0，固定 1e-14 永遠比 1 ULP 還小
    double big1 = 1e16;
    double big2 = std::nextafter(big1, 2e16); // 只差 1 ULP（差距為 2.0）
    std::cout << "[Large 1e16, 1 ULP apart (diff=" << (big2 - big1) << ")]\n"
              << "  close_enough_abs(eps=1e-14): " << close_enough_abs(big1, big2) << '\n'
              << "  nearly_equal(rel=1e-12):     " << nearly_equal(big1, big2) << '\n';

    // (b) 極小數：1e-15 與 2e-15 相差整整 100%，但絕對差 < 1e-14 會誤判為相等
    double tiny1 = 1e-15;
    double tiny2 = 2e-15;
    std::cout << "[Tiny 1e-15 vs 2e-15 (100% relative diff)]\n"
              << "  close_enough_abs(eps=1e-14): " << close_enough_abs(tiny1, tiny2) << '\n'
              << "  nearly_equal(rel=1e-12, abs=1e-18): "
              << nearly_equal(tiny1, tiny2, 1e-12, 1e-18) << '\n';

    // (c) Inf 與 NaN：inf - inf 為 NaN，純絕對誤差會把 (+inf, +inf) 判為 false
    double inf = std::numeric_limits<double>::infinity();
    double nan = std::numeric_limits<double>::quiet_NaN();
    std::cout << "[Special values]\n"
              << "  close_enough_abs(+inf, +inf): " << close_enough_abs(inf, inf) << '\n'
              << "  nearly_equal(+inf, +inf):     " << nearly_equal(inf, inf) << '\n'
              << "  nearly_equal(NaN, NaN):       " << nearly_equal(nan, nan) << '\n';
    return 0;
}
