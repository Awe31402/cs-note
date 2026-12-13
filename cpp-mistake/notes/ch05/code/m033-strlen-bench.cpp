// Mistake 33：迴圈條件裡呼叫 strlen 會不會變 O(n²)？
// 用法：./x 長度
#include <algorithm>
#include <chrono>
#include <cstring>
#include <iostream>
#include <string>

__attribute__((noinline)) int freq_loop_strlen(const char* s, char k) {
    int count = 0;
    for (std::size_t i = 0; i < std::strlen(s); ++i)
        if (s[i] == k) ++count;
    return count;
}

// 迴圈裡會寫入的版本：編譯器不能確定 s 沒被改，就不能把 strlen 搬出去
__attribute__((noinline)) int freq_loop_strlen_write(const char* s, char k, int* hits) {
    int count = 0;
    for (std::size_t i = 0; i < std::strlen(s); ++i)
        if (s[i] == k) { ++count; ++*hits; }
    return count;
}

__attribute__((noinline)) int freq_hoisted(const char* s, char k) {
    int count = 0;
    std::size_t len = std::strlen(s);
    for (std::size_t i = 0; i < len; ++i)
        if (s[i] == k) ++count;
    return count;
}

__attribute__((noinline)) int freq_string(const std::string& s, char k) {
    return static_cast<int>(std::count(s.begin(), s.end(), k));
}

template <typename F>
void bench(const char* name, F f) {
    auto t0 = std::chrono::steady_clock::now();
    int r = f();
    auto t1 = std::chrono::steady_clock::now();
    std::cout << name << " = " << r << "  "
              << std::chrono::duration<double, std::milli>(t1 - t0).count() << " ms\n";
}

int main(int argc, char* argv[]) {
    std::size_t n = argc > 1 ? std::stoul(argv[1]) : 100000;
    std::string s(n, 'a');
    for (std::size_t i = 0; i < n; i += 10) s[i] = 'l';
    int hits = 0;
    bench("strlen 在條件裡      ", [&] { return freq_loop_strlen(s.c_str(), 'l'); });
    bench("strlen 在條件裡＋寫入", [&] { return freq_loop_strlen_write(s.c_str(), 'l', &hits); });
    bench("strlen 搬到迴圈外    ", [&] { return freq_hoisted(s.c_str(), 'l'); });
    bench("std::count(string)   ", [&] { return freq_string(s, 'l'); });
}
