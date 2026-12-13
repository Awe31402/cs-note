// ⚠ 錯誤示範：對照原書 Listing 12.19（補上標頭檔以便實測編譯器警告差異）
#include <cstddef>
#include <iostream>

int compute(int* x, int y) {
    int* pos = x;       // 未使用變數 [-Wunused-variable]
    if (*x > NULL)      // ⚠ NULL 用於整數算術比較 [-Wpointer-arith]
        return *x + *x;
    return 0;
}

int main() {
    int* x;                  // ⚠ 未初始化指標（解參考為 UB）
    int res = compute(x, 0); // ⚠ 傳入未初始化指標 [-Wuninitialized]；res 未使用
    std::cout << "hello, world\n";
    return 0;
}
