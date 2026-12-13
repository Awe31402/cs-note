// Mistake 41：⚠ 錯誤示範 —— 成員初始化順序與宣告順序不符（節錄自原書 Listing 6.11，並加上整數範例）
// 編譯：g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch06/code/m041-wrong-init-order.cpp -o /tmp/m041-bad && /tmp/m041-bad
#include <exception>
#include <iostream>
#include <string>

// 範例 A：整數成員初始化順序錯誤（不崩潰但讀到未初始化垃圾值，觸發 -Wreorder 與 -Wuninitialized）
struct BadRect {
    int area;   // 宣告第 1 位 -> 實際最先初始化！
    int width;  // 宣告第 2 位
    int height; // 宣告第 3 位

    // ⚠ 開發者以為 width, height 會先初始化，實則 area 先讀取尚未初始化的 width 與 height
    BadRect(int w, int h) : width(w), height(h), area(width * height) {}
};

// 範例 B：原書 Listing 6.11（std::string 成員未建構就被串接 -> UB／崩潰／std::bad_alloc）
struct Person {
    std::string full;   // 宣告第 1 位 -> 實際最先初始化！
    std::string first;
    std::string middle;
    std::string last;
    std::string title;

    // ⚠ 編譯器依宣告順序先初始化 full，此時 title/first/middle/last 仍是未建構的原始記憶體
    Person(std::string f, std::string m, std::string l, std::string t)
        : first(f), middle(m), last(l), title(t),
          full(title + ' ' + first + ' ' + ' ' + middle + ' ' + last) {}
};

int main() {
    std::cout << "=== 範例 A：整數成員順序錯置（讀取未初始化成員）===\n";
    BadRect r(6, 7);
    std::cout << "width=" << r.width << ", height=" << r.height
              << ", area=" << r.area << "（預期 42，實為未初始化垃圾運算）\n";

    std::cout << "\n=== 範例 B：原書 Listing 6.11（未建構 std::string 串接）===\n";
    try {
        Person judge("Hank", "M.", "Hye", "Hon.");
        std::cout << "judge.full = [" << judge.full << "]\n";
    } catch (const std::exception& e) {
        std::cout << "捕獲例外：" << e.what() << '\n';
    }
    return 0;
}
