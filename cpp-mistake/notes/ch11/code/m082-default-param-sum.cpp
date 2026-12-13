// 正確示範（對應原書 Listing 11.2，補上 #include <iostream>；並附 C++17 折疊運算式延伸）
// 使用預設參數（defaulted parameters）消除多載重複

#include <iostream>

// 單一函式搭配有意義的預設值（加法單位元素 0），涵蓋 2~4 個引數
int sum(int a, int b, int c = 0, int d = 0) {
    return a + b + c + d;
}

// 延伸示範（呼應原書 See also Mistake 18）：C++17 可變參數樣板 + 折疊運算式（支援任意個數）
template <typename... Args>
int sumAll(Args... args) {
    return (0 + ... + args);
}

int main() {
    std::cout << "=== 1. 原書 Listing 11.2：預設參數 ===\n";
    std::cout << sum(3, 4) << '\n';
    std::cout << sum(3, 4, 5) << '\n';
    std::cout << sum(3, 4, 6, 7) << '\n';

    std::cout << "=== 2. Modern C++17 延伸：variadic template（任意個數）===\n";
    std::cout << sumAll(3, 4) << '\n';
    std::cout << sumAll(3, 4, 5) << '\n';
    std::cout << sumAll(3, 4, 6, 7) << '\n';
    std::cout << sumAll(1, 2, 3, 4, 5, 6) << '\n';
    return 0;
}
