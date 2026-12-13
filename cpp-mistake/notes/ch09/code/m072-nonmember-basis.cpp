// 正確設計示範（改寫自原書 Listing 9.31，補齊標頭檔並修正 getDay 的算術勘誤）
// 只有 3 個基底成員函式存取私有狀態；operator<< 與 formatUS 為非成員非 friend 函式
#include <iostream>
#include <sstream>
#include <string>

class Date {
private:
    static const long sec_in_year = 31536000;
    static const long sec_in_mon  = 2592000;
    static const long sec_in_day  = 86400;
    long seconds;
public:
    Date(int year, int month, int day) {
        seconds  = (year  - 1970L) * sec_in_year;
        seconds += (month - 1L)    * sec_in_mon;
        seconds += (day   - 1L)    * sec_in_day;
    }

    // 最小基底集合（basis set）：底層資料結構改變時，只需修改這三個計算型存取子
    int getYear() const {
        return static_cast<int>(seconds / sec_in_year + 1970);
    }
    int getMonth() const {
        long sec = seconds % sec_in_year;
        return static_cast<int>(sec / sec_in_mon + 1);
    }
    int getDay() const {
        // 修正原書筆誤：使用取餘數 % 而非除法 /
        long sec = (seconds % sec_in_year) % sec_in_mon;
        return static_cast<int>(sec / sec_in_day + 1);
    }

    // 對照原書 Listing 9.31 寫法（誤用兩次除法 /，導致幾乎所有日期都回傳 1）
    int getDayBookBug() const {
        int sec = static_cast<int>(seconds / sec_in_year / sec_in_mon);
        return sec / static_cast<int>(sec_in_day) + 1;
    }
};

// 非成員、非 friend：完全透過公開介面實作，底層改動時一行都不用改
std::ostream& operator<<(std::ostream& o, const Date& d) {
    o << d.getYear() << '/' << d.getMonth() << '/' << d.getDay();
    return o;
}

std::string formatUS(const Date& d) {
    std::stringstream ss;
    ss << d.getMonth() << '/' << d.getDay() << '/' << d.getYear();
    return ss.str();
}

int main() {
    Date birthday(1970, 1, 1);
    Date sample(2025, 3, 15);
    std::cout << birthday << "  (US: " << formatUS(birthday) << ")\n";
    std::cout << sample   << "  (US: " << formatUS(sample)   << ")\n";
    std::cout << "對照原書 getDay() 寫法對 2025/3/15 的回傳值: "
              << sample.getDayBookBug() << "（正確應為 15）\n";
    return 0;
}
