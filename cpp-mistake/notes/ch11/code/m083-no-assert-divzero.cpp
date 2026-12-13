// ⚠ 錯誤示範（對應原書 Listing 11.3，補上 #include <iostream> 以便編譯）
// 未以斷言檢查前置條件（除數不可為 0），導致整數除以零的未定義行為

#include <iostream>

// a 是否整除 b
bool divides(int a, int b) {
    // ⚠ 未檢查前置條件 a != 0；當 a == 0 時 b % a 為未定義行為（UB）
    return b % a == 0;
}

int main() {
    int x = 0;
    int y = 42;
    if (divides(x, y))
        std::cout << x << " divides " << y << '\n';

    return 0;
}
