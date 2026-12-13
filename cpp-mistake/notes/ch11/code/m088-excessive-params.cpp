// Mistake 88 錯誤示範（節錄自原書 Listing 11.13，補上標頭檔以便編譯）
// 過多同型別參數且順序不直覺，呼叫端極易傳錯而不自知
#include <iostream>
#include <string>

class Person {
private:
    std::string first;
    std::string middle;
    std::string last;
    int year;
    int month;
    int day;

public:
    // ⚠ 參數多達 6 個、命名過度簡略，且順序為 (first, last, middle, year, day, month)
    Person(const std::string& f, const std::string& l, const std::string& m,
           int y, int d, int mo)
        : first(f), middle(m), last(l), year(y), month(mo), day(d) {}

    const std::string& getFirst() const { return first; }
    const std::string& getMiddle() const { return middle; }
    const std::string& getLast() const { return last; }
    int getYear() const { return year; }
    int getMonth() const { return month; }
    int getDay() const { return day; }
};

int main() {
    // 1. 原書 Listing 11.13：硬背 (first, last, middle, year, day, month) 才寫對
    Person p("Ann", "Konda", "A.", 2000, 14, 3);
    std::cout << p.getFirst() << " is " << 2024 - p.getYear() << " years old\n";

    // 2. 常見誤用：呼叫端憑直覺照 (first, middle, last, year, month, day) 傳入
    //    因相鄰參數型別完全相同（3 個 string、3 個 int），編譯器完全不給任何警告！
    Person wrong("Ann", "A.", "Konda", 2000, 3, 14);
    std::cout << "誤傳結果 -> 姓名: " << wrong.getFirst() << ' '
              << wrong.getMiddle() << ' ' << wrong.getLast()
              << "，生日: " << wrong.getYear() << '-'
              << wrong.getMonth() << '-' << wrong.getDay() << '\n';
    return 0;
}
