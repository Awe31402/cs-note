// ⚠ 錯誤示範（對應原書 Listing 11.1，補上 #include <iostream> 以便編譯）
// 用多個多載函式處理不同數量的同質參數，導致樣板程式碼重複

#include <iostream>

int sum(int a, int b) { return a + b; }
int sum(int a, int b, int c) { return a + b + c; }
int sum(int a, int b, int c, int d) { return a + b + c + d; }

int main() {
    std::cout << sum(3, 4) << '\n';
    std::cout << sum(3, 4, 5) << '\n';
    std::cout << sum(3, 4, 6, 7) << '\n';
    return 0;
}
