// 正確寫法（原書 Listing 11.12：先獨立求值再傳參，並附索引迴圈與 std::is_sorted 對照）
#include <algorithm>
#include <iostream>
#include <vector>

bool isIncreasing(int a, int b) {
    std::cout << "  compare(" << a << ", " << b << ") -> "
              << (a <= b ? "true" : "false") << '\n';
    return a <= b;
}

void run_listing_11_12(const char* title, const std::vector<int>& values) {
    std::cout << "=== " << title << " ===\n";
    int loc = 0;
    int last = static_cast<int>(values.size()) - 1;
    while (loc < last) {
        // 原書 Listing 11.12：把帶副作用的求值拆到函式呼叫之前，順序完全明確
        int x = values[loc];
        int y = values[++loc];
        if (!isIncreasing(x, y))
            break;
    }
    if (loc == last)
        std::cout << "result: success\n\n";
    else
        std::cout << "result: failure\n\n";
}

int main() {
    std::vector<int> inc = {1, 2, 3, 4, 5};
    std::vector<int> dec = {5, 4, 3, 2, 1};

    run_listing_11_12("Listing 11.12 遞增序列 {1, 2, 3, 4, 5}", inc);
    run_listing_11_12("Listing 11.12 遞減序列 {5, 4, 3, 2, 1}", dec);

    // 現代 C++ 標準演算法：完全無需手寫索引與副作用
    std::cout << "std::is_sorted(inc) = " << std::boolalpha
              << std::is_sorted(inc.begin(), inc.end()) << '\n';
    std::cout << "std::is_sorted(dec) = " << std::boolalpha
              << std::is_sorted(dec.begin(), dec.end()) << '\n';
    return 0;
}
