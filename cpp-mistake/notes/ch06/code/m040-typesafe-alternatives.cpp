// Mistake 40：型別安全的替代方案 —— std::vector、std::initializer_list、Variadic Templates (C++11/17)
// 編譯：g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch06/code/m040-typesafe-alternatives.cpp -o /tmp/m040-good && /tmp/m040-good
#include <initializer_list>
#include <iostream>
#include <type_traits>
#include <vector>

// 1. 原書 Listing 6.10（改用 range-based for 消除原書 int vs size_t 的 -Wsign-compare 警告）
template <typename T>
T sum_vector(T initial, const std::vector<T>& vals) {
    T total = initial;
    for (const T& v : vals) {
        total += v;
    }
    return total;
}

// 2. C++11：std::initializer_list<T>（呼叫端免先建 vector，且仍享編譯期型別與窄化檢查）
template <typename T>
T sum_init_list(T initial, std::initializer_list<T> vals) {
    T total = initial;
    for (const T& v : vals) {
        total += v;
    }
    return total;
}

// 3. C++11：遞迴版 variadic template（編譯期展開、零容器開銷）
template <typename T>
T sum_variadic_cpp11(T initial) {
    return initial;
}

template <typename T, typename First, typename... Rest>
auto sum_variadic_cpp11(T initial, First first, Rest... rest) {
    return sum_variadic_cpp11(initial + first, rest...);
}

// 4. C++17：折疊運算式（fold expression），一行取代整個 varargs 與遞迴終止函式
template <typename T, typename... Args>
auto sum_fold_cpp17(T initial, Args... args) {
    return (initial + ... + args);
}

int main() {
    std::cout << "=== 1. 原書方案：std::vector<T> ===\n";
    std::vector<int> intvalues{1, 2, 3, 4, 5, 6, 7, 8, 9};
    std::cout << "sum_vector(0, {1..9})     = " << sum_vector(0, intvalues) << '\n';
    std::vector<double> doublevalues{1.0, 2.0, 3.0};
    std::cout << "sum_vector(5.0, {1,2,3})  = " << sum_vector(5.0, doublevalues) << '\n';

    std::cout << "\n=== 2. C++11：std::initializer_list<T> ===\n";
    std::cout << "sum_init_list(0, {1..9})  = " << sum_init_list(0, {1, 2, 3, 4, 5, 6, 7, 8, 9}) << '\n';
    std::cout << "sum_init_list(5.0, {1.5, 2.5, 3.5}) = "
              << sum_init_list(5.0, {1.5, 2.5, 3.5}) << '\n';
    // 若寫 sum_init_list(0, {1.5, 2.5}) 會在編譯期因 narrowing conversion 直接報錯！

    std::cout << "\n=== 3. C++11 遞迴 variadic template ===\n";
    std::cout << "sum_variadic_cpp11(0, 1..9)      = "
              << sum_variadic_cpp11(0, 1, 2, 3, 4, 5, 6, 7, 8, 9) << '\n';

    std::cout << "\n=== 4. C++17 fold expression（支援混合數值型別自動推導）===\n";
    std::cout << "sum_fold_cpp17(5, 1, 2, 3)       = " << sum_fold_cpp17(5, 1, 2, 3) << '\n';
    std::cout << "sum_fold_cpp17(0, 1.5, 2.5, 3.5) = " << sum_fold_cpp17(0, 1.5, 2.5, 3.5) << '\n';
    return 0;
}
