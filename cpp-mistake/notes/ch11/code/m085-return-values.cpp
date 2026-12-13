// 正確寫法（含原書 Listing 11.8 std::pair、具名 struct、std::tuple 與 C++17 結構化繫結）
#include <iostream>
#include <string>
#include <tuple>
#include <utility>

// 1. 原書 Listing 11.8：回傳 std::pair<int, int>（C++98 起可用）
std::pair<int, int> divide_pair(int value, int divisor) {
    return std::make_pair(value / divisor, value % divisor);
}

// 2. 具名 struct：欄位自帶語意名稱，不用猜 first / second 誰是誰
struct DivResult {
    int quotient;
    int remainder;
};

DivResult divide_struct(int value, int divisor) {
    return {value / divisor, value % divisor};
}

// 3. std::tuple：需要回傳三個以上異質型別時的通用方案（C++11 起可用）
std::tuple<int, int, bool> divide_tuple(int value, int divisor) {
    if (divisor == 0) {
        return {0, 0, false};
    }
    return {value / divisor, value % divisor, true};
}

// 4. 驗證回傳大型 struct 不會產生額外複製（C++17 保證 copy elision / NRVO）
struct TrackedResult {
    int quotient;
    int remainder;
    std::string label;
    inline static int copies = 0;
    inline static int moves = 0;

    TrackedResult(int q, int r, std::string l)
        : quotient(q), remainder(r), label(std::move(l)) {}
    TrackedResult(const TrackedResult& other)
        : quotient(other.quotient), remainder(other.remainder), label(other.label) {
        ++copies;
    }
    TrackedResult(TrackedResult&& other) noexcept
        : quotient(other.quotient), remainder(other.remainder), label(std::move(other.label)) {
        ++moves;
    }
};

TrackedResult divide_tracked(int value, int divisor) {
    return TrackedResult{value / divisor, value % divisor, "42/4"};
}

int main() {
    int x = 42;
    int y = 4;

    // 原書 Listing 11.8 寫法：res.first / res.second
    std::pair<int, int> res = divide_pair(x, y);
    std::cout << "[std::pair] " << x << " divided by " << y
              << " is " << res.first << " with remainder " << res.second << '\n';

    // C++17 結構化繫結（structured binding）拆解 std::pair
    auto [pq, pr] = divide_pair(x, y);
    std::cout << "[pair + binding] q=" << pq << ", r=" << pr << '\n';

    // 具名 struct：可直接用欄位名，也支援結構化繫結
    DivResult dr = divide_struct(x, y);
    std::cout << "[named struct] quotient=" << dr.quotient
              << ", remainder=" << dr.remainder << '\n';

    // C++17 結構化繫結拆解 std::tuple（3 個回傳值）
    auto [tq, tr, ok] = divide_tuple(x, y);
    std::cout << "[std::tuple + binding] ok=" << std::boolalpha << ok
              << ", q=" << tq << ", r=" << tr << '\n';

    // 實測 C++17 guaranteed copy elision：直接構造於呼叫端，0 copy、0 move
    auto [trq, trr, label] = divide_tracked(x, y);
    std::cout << "[RVO check] " << label << " -> q=" << trq << ", r=" << trr
              << " (copies=" << TrackedResult::copies
              << ", moves=" << TrackedResult::moves << ")\n";
    return 0;
}
