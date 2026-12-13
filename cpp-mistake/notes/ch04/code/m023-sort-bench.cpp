// std::sort 傳「函式」vs 傳 lambda：-O2，5,000,000 個 int，跑兩輪
#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <vector>
bool less_fn(int a, int b) { return a < b; }
int main() {
    std::vector<int> base(5'000'000); std::mt19937 g(1); for (auto& x : base) x = g();
    for (int r = 0; r < 2; ++r) {
    auto v = base; auto t0 = std::chrono::steady_clock::now(); std::sort(v.begin(), v.end(), less_fn);
    auto t1 = std::chrono::steady_clock::now(); auto w = base; std::sort(w.begin(), w.end(), [](int a, int b) { return a < b; });
    auto t2 = std::chrono::steady_clock::now(); bool (*fp)(int,int) = less_fn; volatile auto vfp = fp; auto u = base; std::sort(u.begin(), u.end(), vfp);
    auto t3 = std::chrono::steady_clock::now();
    using ms = std::chrono::milliseconds;
    std::cout << "函式名=" << std::chrono::duration_cast<ms>(t1 - t0).count() << "ms lambda=" << std::chrono::duration_cast<ms>(t2 - t1).count()
              << "ms 執行期函式指標=" << std::chrono::duration_cast<ms>(t3 - t2).count() << "ms\n"; }
}
