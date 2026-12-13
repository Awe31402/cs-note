// Mistake 27：巨集 vs C++ 功能（筆者補充）
// -DBOOL_INC : ++ 一個 bool（C++17 起是錯誤）
// -DMAX_MACRO: 模擬 <windows.h> 的 max 巨集撞到 std::max
// -DSCOPE    : 巨集不管命名空間
#include <iostream>
#include <numbers>
#include <source_location>
#include <algorithm>

#ifdef MAX_MACRO
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif

// 加了括號還是有問題：參數被算兩次
#define SQUARE2(n) ((n) * (n))

constexpr double PI = std::numbers::pi;

template <typename T>
constexpr T square(T n) { return n * n; }

int calls = 0;
int next_value() { return ++calls; }

void log(const char* msg,
         std::source_location loc = std::source_location::current()) {
    std::cout << loc.file_name() << ':' << loc.line() << ' ' << msg << '\n';
}

namespace a {
#define LIMIT 10
}
namespace b {
#ifdef SCOPE
    int LIMIT = 20;      // 被換成 int 10 = 20;
#endif
}

int main() {
    int n = 3;
    std::cout << "SQUARE2(n + (n - 1)) = " << SQUARE2(n + (n - 1)) << '\n';
    calls = 0;
    int r1 = SQUARE2(next_value());
    std::cout << "SQUARE2(next_value()) = " << r1 << ", calls = " << calls << '\n';
    calls = 0;
    int r2 = square(next_value());
    std::cout << "square(next_value())  = " << r2 << ", calls = " << calls << '\n';

    static_assert(square(4) == 16);          // constexpr：編譯期就算好
    std::cout << "PI = " << PI << '\n';
    std::cout << "LIMIT 不管 namespace：b 裡也看得到 LIMIT = " << LIMIT << '\n';

    std::cout << "std::max(1, 2) = " << std::max(1, 2) << '\n';

    bool truth = false;
#ifdef BOOL_INC
    ++truth;
#endif
    truth = !truth;
    std::cout << "truth = " << std::boolalpha << truth << '\n';

    log("source_location 取代 __FILE__/__LINE__");
    return 0;
}
