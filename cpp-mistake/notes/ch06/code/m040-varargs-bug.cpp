// Mistake 40：⚠ 錯誤示範 —— 使用 C 風格 varargs 接收可變參數（改編自原書 Listing 6.9）
// 編譯：g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch06/code/m040-varargs-bug.cpp -o /tmp/m040-bad && /tmp/m040-bad
#include <cstdarg>
#include <iostream>

// ⚠ 原書 Listing 6.9：va_start 傳錯第二個參數（應為最後具名參數 initial，卻寫成 len）
int sum_book_bug(int len, int initial, ...) {
    int total = initial;
    va_list args;
    // ⚠ 編譯器警告 [-Wvarargs]：len 不是 ellipsis 前最後一個具名參數
    va_start(args, len);
    for (int i = 0; i < len; ++i)
        total += va_arg(args, int);
    va_end(args);
    return total;
}

// 即使修正 va_start(args, initial)，varargs 仍完全沒有型別與數量檢查
int sum_fixed_vastart(int len, int initial, ...) {
    int total = initial;
    va_list args;
    va_start(args, initial);
    for (int i = 0; i < len; ++i)
        total += va_arg(args, int);
    va_end(args);
    return total;
}

int main() {
    std::cout << "=== 1. 原書 Listing 6.9（va_start 錯傳 len）===\n";
    std::cout << "sum_book_bug(9, 0, 1..9) = "
              << sum_book_bug(9, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9) << "（預期 45）\n";
    std::cout << "sum_book_bug(3, 5, 1,2,3) = "
              << sum_book_bug(3, 5, 1, 2, 3) << "（預期 11）\n";

    std::cout << "\n=== 2. 修正 va_start 後，故意傳入錯誤型別（double）===\n";
    // ⚠ 編譯器完全不報錯、也不警告！x86-64 上 double 放 XMM 暫存器，va_arg(..., int) 卻讀整數暫存器垃圾值
    std::cout << "sum_fixed_vastart(3, 0, 1.5, 2.5, 3.5) = "
              << sum_fixed_vastart(3, 0, 1.5, 2.5, 3.5) << "（UB：讀到垃圾值）\n";

    std::cout << "\n=== 3. 修正 va_start 後，長度參數 len 大於實際參數數量 ===\n";
    // ⚠ 實際只給 2 個值卻聲稱有 5 個，越界讀取未初始化暫存器／堆疊
    std::cout << "sum_fixed_vastart(5, 0, 10, 20) = "
              << sum_fixed_vastart(5, 0, 10, 20) << "（UB：越界讀取）\n";
    return 0;
}
