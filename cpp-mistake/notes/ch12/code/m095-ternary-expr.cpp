// Mistake 95: 修正版（對應原書 Listing 12.10 與延伸實務示範）
// 以三元運算子（conditional operator）取代重複的 if/else 輸出與初始化
#include <iostream>
#include <string_view>

bool isEven(int n) {
    return n % 2 == 0;
}

// 呼應原書 Recommendations：重複的輸出邏輯可再抽成函式
void printParity(int n) {
    std::cout << n << " is " << (isEven(n) ? "even" : "odd") << '\n';
}

int main() {
    std::cout << "=== 1. 原書 Listing 12.10 ===\n";
    int n = 42;
    std::cout << n << " is " << (isEven(n) ? "even" : "odd") << '\n';
    ++n;
    std::cout << n << " is " << (isEven(n) ? "even" : "odd") << '\n';

    std::cout << "=== 2. 抽成輔助函式 + const 直接初始化 ===\n";
    const int k = 100;
    // 用三元運算式可直接初始化 const 變數，不需先宣告可變變數再於 if/else 賦值
    const std::string_view label = isEven(k) ? "even" : "odd";
    std::cout << k << " label = " << label << '\n';
    printParity(7);

    std::cout << "=== 3. 忘了加括號的優先權陷阱（<< 高於 ?:）===\n";
    // 下行會被解析成 (std::cout << isEven(42)) ? "even" : "odd"
    // 因此只印出 1，字串 "even" 被直接丟棄！
    std::cout << "without parens: ";
    (void)(std::cout << isEven(42) ? "even" : "odd");
    std::cout << "  <-- 實際只印出布林值 1！\n";
    return 0;
}
