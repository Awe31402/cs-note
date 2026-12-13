// Mistake 95: 錯誤示範（對應原書 Listing 12.9，補上 #include <iostream>）
// 用 if/else 陳述句在兩條分支重複撰寫輸出程式碼
#include <iostream>

bool isEven(int n) {
    return n % 2 == 0;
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
