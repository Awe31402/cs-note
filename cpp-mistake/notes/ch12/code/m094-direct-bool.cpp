// Mistake 94: 修正版（對應原書 Listing 12.8 與延伸實務示範）
// 直接回傳布林運算式與非布林計算結果
#include <iostream>

// 原書 Listing 12.8：直接回傳比較運算式的布林結果
bool isEven(int n) {
    return n % 2 == 0;
}

// 延伸：C++17 [[nodiscard]] + constexpr 純謂詞，並正確處理負數
[[nodiscard]] constexpr bool isOddSafe(int n) noexcept {
    return n % 2 != 0; // 注意：不要寫 n % 2 == 1，因為 -3 % 2 == -1
}

// 延伸：非布林函式同樣適用直接回傳運算式（原書 Solution 提及）
[[nodiscard]] constexpr double rectangleArea(double width, double height) noexcept {
    return width * height;
}

int main() {
    std::cout << "=== 1. 原書 Listing 12.8 ===\n";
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

    std::cout << "=== 2. 負數邊界與直接回傳延伸 ===\n";
    for (int v : {-4, -3, 0, 7}) {
        std::cout << v << ": isEven=" << std::boolalpha << isEven(v)
                  << ", isOddSafe=" << isOddSafe(v)
                  << ", (v%2==1)=" << (v % 2 == 1) << '\n';
    }
    std::cout << "area(3.5, 2.0) = " << rectangleArea(3.5, 2.0) << '\n';
    return 0;
}
