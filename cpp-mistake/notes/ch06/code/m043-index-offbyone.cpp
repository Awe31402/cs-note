// ⚠ 錯誤示範：對應原書 Listing 6.16 的索引差一錯誤，以及容器改為 std::list 時 operator[] 直接編譯失敗
#include <iostream>
#include <list>
#include <string>
#include <vector>

double sum_array(const double* values, int size) {
    double total = 0.0;
    for (int i = 0; i < size; ++i) {
        total += values[i];
    }
    return total;
}

#ifdef BREAK_LIST_INDEX
// ⚠ 只要把 std::vector<double> 換成 std::list<double>，依賴索引 operator[] 的函式立刻無法編譯
double sum_indexed(const std::list<double>& values) {
    double total = 0.0;
    for (std::size_t i = 0; i < values.size(); ++i) {
        total += values[i]; // 編譯錯誤：std::list 不提供 operator[]
    }
    return total;
}
#else
double sum_indexed(const std::vector<double>& values) {
    double total = 0.0;
    for (std::size_t i = 0; i < values.size(); ++i) {
        total += values[i];
    }
    return total;
}
#endif

int main(int argc, char* argv[]) {
    double vals[] = { 3.14, 2.78, 3.45, 7.77 };

    // ⚠ 差一錯誤（少算）：把最後索引 3 當成個數 4，靜默漏算 7.77
    std::cout << "=== 1. 原書 Listing 6.16：傳入 size=3（少算最後一筆）===\n";
    std::cout << "sum_array(vals, 3) = " << sum_array(vals, 3) << " (正確應為 17.14)\n";

    std::string mode = (argc > 1) ? argv[1] : "normal";
    if (mode == "oob") {
        // ⚠ 差一錯誤（多算）：傳入 size=5 越界讀取堆疊陣列 -> ASan stack-buffer-overflow
        std::cout << "=== 2. 傳入 size=5（越界讀取）===\n";
        std::cout << "sum_array(vals, 5) = " << sum_array(vals, 5) << '\n';
    }

#ifdef BREAK_LIST_INDEX
    std::list<double> container = { 3.14, 2.78, 3.45, 7.77 };
#else
    std::vector<double> container = { 3.14, 2.78, 3.45, 7.77 };
#endif
    std::cout << "=== 3. 使用索引加總 vector ===\n";
    std::cout << "sum_indexed(container) = " << sum_indexed(container) << '\n';
    return 0;
}
