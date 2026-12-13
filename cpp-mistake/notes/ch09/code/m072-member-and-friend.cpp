// ⚠ 封裝弱化示範（對應原書 Listing 9.30，補齊標頭檔）
// formatUS() 為成員函式、operator<< 為 friend，共有 5 個函式直接存取私有成員
#include <iostream>
#include <sstream>
#include <string>

class Date {
private:
    int year;
    int month;
    int day;
public:
    Date(int year, int month, int day) : year(year), month(month), day(day) {}
    // ⚠ 1. 成員函式：直接存取私有欄位
    std::string formatUS();
    // ⚠ 2. friend 函式：同樣直接存取私有欄位，等同擴大封裝破口
    friend std::ostream& operator<<(std::ostream&, const Date&);
    // 3~5. 三個存取子（原書 Listing 9.30 亦漏標 const）
    int getYear() { return year; }
    int getMonth() { return month; }
    int getDay() { return day; }
};

std::ostream& operator<<(std::ostream& o, const Date& d) {
    o << d.year << '/' << d.month << '/' << d.day;
    return o;
}

std::string Date::formatUS() {
    std::stringstream ss;
    ss << month << '/' << day << '/' << year;
    return ss.str();
}

int main() {
    Date birthday(1970, 1, 1);
    Date sample(2025, 3, 15);
    std::cout << birthday << "  (US: " << birthday.formatUS() << ")\n";
    std::cout << sample << "  (US: " << sample.formatUS() << ")\n";
    return 0;
}
