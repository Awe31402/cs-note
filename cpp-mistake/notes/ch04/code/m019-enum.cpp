// 舊 enum vs enum class：撞名、隱含轉 int、越界值、switch 漏 case
#include <cstdint>
#include <iostream>
#include <type_traits>

enum TrafficColor { Green, Yellow, Red };                  // 名字直接進全域
enum PaintColor { Gray, White, Black, Paint_Red, Blue };   // Red 已經被用掉了，只好叫 Paint_Red

enum class Traffic { Green, Yellow, Red };
enum class Paint : std::uint8_t { Gray, White, Black, Red, Blue };   // 指定底層型別

const char* name(Traffic t) {
    switch (t) {                                // 沒有 default：漏 case 時 -Wswitch 會警告
    case Traffic::Green:  return "Green";
    case Traffic::Yellow: return "Yellow";
#ifndef MISSING_CASE
    case Traffic::Red:    return "Red";
#endif
    }
    return "（不是合法的 Traffic）";
}

int main() {
    // 舊 enum：可以跟 int、跟別的 enum 互相比較、運算
    int color = 2;
    std::cout << "int color = 2 → 等於 Red？" << (color == Red) << "  Yellow == White？" << (Yellow == White) << '\n';
    std::cout << "Red + Blue = " << Red + Blue << "（兩種顏色相加？編譯器照算）\n";

    // enum class：不能隱含轉 int
    Traffic t = Traffic::Yellow;
    std::cout << "static_cast<int>(Traffic::Yellow) = " << static_cast<int>(t) << '\n';
    std::cout << "sizeof(Traffic)=" << sizeof(Traffic) << "  sizeof(Paint : uint8_t)=" << sizeof(Paint) << '\n';

    // 原書說「不可能放進越界的值」：實際上轉型、大括號都可以
    Traffic bad1 = static_cast<Traffic>(42);
    Traffic bad2{7};                            // C++17：有固定底層型別的 enum 可以用 {整數} 初始化
    std::cout << "static_cast<Traffic>(42) → " << name(bad1) << "  Traffic{7} → " << name(bad2) << '\n';

    // C++20：using enum 省掉前綴
    switch (t) {
        using enum Traffic;
    case Green:  std::cout << "using enum：green\n"; break;
    case Yellow: std::cout << "using enum：yellow\n"; break;
    case Red:    std::cout << "using enum：red\n"; break;
    }
#ifdef ASSIGN_INT
    Traffic t2 = 2;                             // 不能直接指定 int
#endif
#ifdef COMPARE
    bool same = (Traffic::Yellow == Paint::White);   // 不同的 enum class 不能比
#endif
#ifdef DUP_CASE
    switch (color) { case Yellow: break; case White: break; }   // 原書 ❺：兩個都是 1
#endif
}
