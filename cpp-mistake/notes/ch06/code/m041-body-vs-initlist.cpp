// Mistake 41：比較建構子本體賦值（Listing 6.12）vs 正確宣告順序的初始化串列（Listing 6.13）
// 編譯：g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch06/code/m041-body-vs-initlist.cpp -o /tmp/m041-good && /tmp/m041-good
#include <iostream>
#include <string>
#include <utility>

// 追蹤建構與指定次數的小型包裝型別，用來量化 Listing 6.12 與 6.13 的成本差異
struct TracedString {
    inline static int default_ctors = 0;
    inline static int value_ctors = 0;
    inline static int copy_ctors = 0;
    inline static int move_ctors = 0;
    inline static int copy_assigns = 0;
    inline static int move_assigns = 0;

    std::string val;

    TracedString() { ++default_ctors; }
    explicit TracedString(std::string s) : val(std::move(s)) { ++value_ctors; }
    TracedString(const TracedString& o) : val(o.val) { ++copy_ctors; }
    TracedString(TracedString&& o) noexcept : val(std::move(o.val)) { ++move_ctors; }
    TracedString& operator=(const TracedString& o) {
        val = o.val;
        ++copy_assigns;
        return *this;
    }
    TracedString& operator=(TracedString&& o) noexcept {
        val = std::move(o.val);
        ++move_assigns;
        return *this;
    }

    static void reset() {
        default_ctors = value_ctors = copy_ctors = move_ctors = copy_assigns = move_assigns = 0;
    }
    static void report(const char* label) {
        int total = default_ctors + value_ctors + copy_ctors + move_ctors + copy_assigns + move_assigns;
        std::cout << label << " -> default_ctor=" << default_ctors
                  << ", value_ctor=" << value_ctors
                  << ", copy_ctor=" << copy_ctors
                  << ", copy_assign=" << copy_assigns
                  << ", move_assign=" << move_assigns
                  << "（合計 " << total << " 次操作）\n";
    }
};

// 對應原書 Listing 6.12：在建構子本體賦值（先預設建構 5 個成員，再逐一指定）
struct PersonBodyAssign {
    TracedString full;
    TracedString first;
    TracedString middle;
    TracedString last;
    TracedString title;

    PersonBodyAssign(const TracedString& f, const TracedString& m,
                     const TracedString& l, const TracedString& t) {
        first = f;
        middle = m;
        last = l;
        title = t;
        full = TracedString(title.val + ' ' + first.val + ' ' + middle.val + ' ' + last.val);
    }
};

// 對應原書 Listing 6.13：宣告順序與初始化串列順序一致（直接初始化，0 次預設建構與指定）
struct PersonInitList {
    TracedString first;
    TracedString middle;
    TracedString last;
    TracedString title;
    TracedString full;

    PersonInitList(const TracedString& f, const TracedString& m,
                   const TracedString& l, const TracedString& t)
        : first(f), middle(m), last(l), title(t),
          full(title.val + ' ' + first.val + ' ' + middle.val + ' ' + last.val) {}
};

// 原書 Listing 6.13 精簡版（修正原書 ' ' + ' ' 多一空格的小筆誤，並改為 const& 避免多餘複製）
struct Person {
    std::string first;
    std::string middle;
    std::string last;
    std::string title;
    std::string full;

    Person(const std::string& f, const std::string& m,
           const std::string& l, const std::string& t)
        : first(f), middle(m), last(l), title(t),
          full(title + ' ' + first + ' ' + middle + ' ' + last) {}
};

int main() {
    TracedString f("Hank"), m("M."), l("Hye"), t("Hon.");

    TracedString::reset();
    PersonBodyAssign p1(f, m, l, t);
    TracedString::report("Listing 6.12（建構子本體賦值）");
    std::cout << "  p1.full = " << p1.full.val << '\n';

    TracedString::reset();
    PersonInitList p2(f, m, l, t);
    TracedString::report("Listing 6.13（初始化串列對齊）");
    std::cout << "  p2.full = " << p2.full.val << '\n';

    Person judge("Hank", "M.", "Hye", "Hon.");
    std::cout << "修正版 Person.full = " << judge.full << '\n';
    return 0;
}
