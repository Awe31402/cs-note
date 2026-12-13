// 對照原書 Listing 12.17 / 12.18：比較四種浮點轉整數方式（含 std::trunc 與 std::lround）
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

int main() {
    std::vector<double> values = {3.14, 2.71, 1.5, -1.5, -2.71, -3.14};

    std::cout << " value  cast  trunc  floor  round lround   ceil\n";
    for (double v : values) {
        std::cout << std::setw(6) << v
                  << std::setw(6) << static_cast<int>(v) // 朝 0 截斷
                  << std::setw(7) << std::trunc(v)       // 回傳 double，朝 0 截斷
                  << std::setw(7) << std::floor(v)       // 回傳 double，朝 -inf
                  << std::setw(7) << std::round(v)       // 回傳 double，四捨五入（.5 遠離 0）
                  << std::setw(7) << std::lround(v)      // 回傳 long，真正整數型別
                  << std::setw(7) << std::ceil(v)        // 回傳 double，朝 +inf
                  << '\n';
    }

    // 實務問題驗證（原書 Analysis / Solution 案例）
    double items_boxes = 3.14;
    double debt = -3.14;
    std::cout << "\n[Real-world cases]\n";
    std::cout << "Packing boxes for 3.14 loads (ceil):   "
              << static_cast<int>(std::ceil(items_boxes)) << '\n';
    std::cout << "Account withdrawal for -$3.14 (floor): "
              << static_cast<int>(std::floor(debt)) << '\n';
    // 注意 std::ceil(-0.5) 回傳 double 型別的 -0.0
    std::cout << "std::ceil(-0.5) returns double:        " << std::ceil(-0.5) << '\n';
    return 0;
}
