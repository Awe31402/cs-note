// 原書 Listing 2.8 的寫法，再用 type traits 看編譯器「自動產生」了什麼
#include <cstdio>
#include <type_traits>
#include <vector>

// 舊寫法（Listing 2.7 修好冒號）：把賦值藏在 private、不實作
class OldStyle {
    std::vector<int> values;
    OldStyle& operator=(const OldStyle&);
public:
    OldStyle() {}
    OldStyle(const OldStyle& o) : values(o.values) {}
};

// 新寫法（Listing 2.8）
class NewStyle {
    std::vector<int> values;
public:
    NewStyle() = default;
    NewStyle(const NewStyle& o) : values(o.values) {}
    NewStyle& operator=(const NewStyle&) = delete;
};

// 筆者建議：複製也交給編譯器，並把移動明確 default 回來
class Better {
    std::vector<int> values;
public:
    Better() = default;
    Better(const Better&) = default;
    Better(Better&&) noexcept = default;
    Better& operator=(const Better&) = delete;
    Better& operator=(Better&&) noexcept = default;
};

// 什麼都不寫
class Nothing {
    std::vector<int> values;
};

template <class T> void report(const char* name) {
    std::printf("%-9s 預設建構:%d  複製建構:%d  複製賦值:%d  移動建構(nothrow):%d  移動賦值:%d\n", name,
                std::is_default_constructible_v<T>, std::is_copy_constructible_v<T>,
                std::is_copy_assignable_v<T>, std::is_nothrow_move_constructible_v<T>,
                std::is_move_assignable_v<T>);
}

int main() {
    report<OldStyle>("OldStyle");
    report<NewStyle>("NewStyle");
    report<Better>("Better");
    report<Nothing>("Nothing");
}
