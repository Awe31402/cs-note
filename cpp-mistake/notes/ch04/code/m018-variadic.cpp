// 可變參數：vector 打包 vs 遞迴樣板 vs fold expression vs C 的 va_list
#include <cstdarg>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

// 原書 Listing 4.2：遞迴版
template <typename T>  // base case
T sum(T t) { return t; }
template <typename T, typename... Pack>  // general (recursive) case
T sum(T t, Pack... remaining) { return t + sum(remaining...); }

// 原書提到的 C++17 fold expression 版
template <typename T, typename... Pack>
T sum_fold(T t, Pack... remaining) { return (t + ... + remaining); }

// 筆者：回傳型別交給編譯器推導，不固定成第一個參數的型別
template <typename... Args>
auto sum_auto(Args... args) { return (args + ...); }

// 筆者：限制參數個數（至少一個）與型別（都要是算術型別），C++20 concept 可寫得更短
template <typename... Args>
    requires (sizeof...(Args) > 0 && (std::is_arithmetic_v<Args> && ...))
auto sum_checked(Args... args) { return (args + ...); }

// C 的做法（Mistake 40）：要自己傳個數、自己說型別，傳錯編譯器不管
double sum_c(int count, ...) {
    va_list ap;
    va_start(ap, count);
    double total = 0;
    for (int i = 0; i < count; ++i) total += va_arg(ap, double);
    va_end(ap);
    return total;
}

int main() {
    std::cout << "sum(3, 4)=" << sum(3, 4) << "  sum(3, 4, 5)=" << sum(3, 4, 5)
              << "  sum(3, 4, 6, 7)=" << sum(3, 4, 6, 7) << '\n';
    std::cout << "sum_fold(3, 4, 6, 7)=" << sum_fold(3, 4, 6, 7) << '\n';

    // 陷阱：回傳型別是第一個參數的型別
    std::cout << "sum(1, 2.5)=" << sum(1, 2.5) << "  ← T 是 int，2.5 被截掉\n";
    std::cout << "sum(2.5, 1)=" << sum(2.5, 1) << '\n';
    std::cout << "sum_auto(1, 2.5)=" << sum_auto(1, 2.5) << '\n';

    // 字串：遞迴版是「從右邊開始加」，fold 版 (t + ... + rest) 是從左邊
    std::cout << "sum_fold(string(\"a\"), \"b\", \"c\")=" << sum_fold(std::string("a"), "b", "c") << '\n';
#ifdef STR
    sum(std::string("a"), "b", "c");   // 先算 sum("b", "c")：const char* + const char*，編不過
#endif

    std::cout << "sum_checked(1, 2, 3.5)=" << sum_checked(1, 2, 3.5) << '\n';

    std::cout << "sum_c(3, 1.0, 2.0, 3.0)=" << sum_c(3, 1.0, 2.0, 3.0) << '\n';
    std::cout << "sum_c(3, 1, 2, 3)=" << sum_c(3, 1, 2, 3) << "  ← 傳 int 給 va_arg(double)：未定義行為\n";
#ifdef EMPTY
    sum();                       // 沒有參數：沒有符合的函式
#endif
#ifdef CHECKED_STR
    sum_checked(std::string("a"), "b");   // concept 擋下非算術型別
#endif
}
