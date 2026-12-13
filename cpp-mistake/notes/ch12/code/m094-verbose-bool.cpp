// Mistake 94: 錯誤示範（對應原書 Listing 12.7，補上 #include <iostream>）
// 使用多餘區域變數與 if/else 重複包裝已經算好的布林運算式
#include <iostream>

bool isEven(int n) {
    bool even = false;       // 多餘的區域狀態變數
    if (n % 2 == 0)          // n % 2 == 0 本身就已是 bool 型別
        even = true;
    else
        even = false;
    return even;
}

int main() {
    int n = 42;
    if (isEven(n))
        std::cout << n << " is even\n";
    else
        std::cout << n << " is odd\n";
    ++n;
    if (isEven(n))
        std::cout << n << " is even\n";
    else
        std::cout << n << " is odd\n";
    return 0;
}
