// Mistake 88 修正示範：原書 Listing 11.14 參數物件（aggregate struct）與 C++20 進階寫法
#include <iostream>
#include <stdexcept>
#include <string>
#include <type_traits>

// 1. 原書 Listing 11.14：以 struct 作為參數傳輸層（原書稱為 POD，實為聚合型別 aggregate）
struct personPOD {
    std::string first;
    std::string middle;
    std::string last;
    int year;
    int month;
    int day;
};

// 驗證 C++ 標準型別性質：因含 std::string（非 trivial），它其實是 aggregate 而非嚴格 POD
static_assert(std::is_aggregate_v<personPOD>, "personPOD 是聚合型別 (aggregate)");
static_assert(!std::is_trivial_v<personPOD>, "含 std::string，因此不是 trivial 型別");

class Person {
private:
    std::string first;
    std::string middle;
    std::string last;
    int year;
    int month;
    int day;

public:
    Person(const std::string& f, const std::string& l, const std::string& m,
           int y, int d, int mo)
        : first(f), middle(m), last(l), year(y), month(mo), day(d) {}

    // 透過參數物件建構：呼叫端按欄位名稱填寫，不再受限於參數順序
    explicit Person(const personPOD& pp)
        : first(pp.first), middle(pp.middle), last(pp.last),
          year(pp.year), month(pp.month), day(pp.day) {}

    const std::string& getFirst() const { return first; }
    int getYear() const { return year; }
    int getMonth() const { return month; }
    int getDay() const { return day; }
};

// 2. 現代 C++20 進階改善：依概念拆成具語意的參數物件 + 成員預設初值 + 建構子驗證
struct FullName {
    std::string first{};
    std::string middle{};
    std::string last{};
};

struct BirthDate {
    int year = 0;
    int month = 0;
    int day = 0;
};

class SafePerson {
private:
    FullName name_;
    BirthDate birth_;

public:
    SafePerson(FullName name, BirthDate birth)
        : name_(std::move(name)), birth_(birth) {
        // 在建構子驗證必要欄位，避免漏填破壞類別不變式
        if (name_.first.empty() || name_.last.empty()) {
            throw std::invalid_argument("first 與 last 姓名不可為空");
        }
        if (birth_.year <= 0 || birth_.month < 1 || birth_.month > 12 ||
            birth_.day < 1 || birth_.day > 31) {
            throw std::invalid_argument("出生日期不合法或漏填");
        }
    }

    const std::string& getFirst() const { return name_.first; }
    int getYear() const { return birth_.year; }
    int getMonth() const { return birth_.month; }
    int getDay() const { return birth_.day; }
};

int main() {
    // 原書 Listing 11.14 寫法：自由決定填寫順序，用欄位名稱自明其意
    personPOD pp;
    pp.month = 3;
    pp.day = 14;
    pp.year = 2000;
    pp.last = "Konda";
    pp.first = "Ann";
    pp.middle = "A.";

    Person p(pp);
    std::cout << "[Listing 11.14] " << p.getFirst() << " is "
              << 2024 - p.getYear() << " years old (birth: "
              << p.getYear() << '-' << p.getMonth() << '-' << p.getDay() << ")\n";

    // C++20 指定初始化器（designated initializers）：兼具具名可讀性與型別隔離
    SafePerson sp(
        FullName{.first = "Ann", .middle = "A.", .last = "Konda"},
        BirthDate{.year = 2000, .month = 3, .day = 14}
    );
    std::cout << "[C++20 概念分組] " << sp.getFirst() << " is "
              << 2024 - sp.getYear() << " years old (birth: "
              << sp.getYear() << '-' << sp.getMonth() << '-' << sp.getDay() << ")\n";

    // 驗證漏填欄位時，SafePerson 建構子會立即擋下，不會默默塞進未初始化垃圾值
    try {
        SafePerson incomplete(
            FullName{.first = "Ann", .last = "Konda"},
            BirthDate{.year = 2000} // month、day 被值初始化為 0 -> 觸發驗證例外
        );
        (void)incomplete;
    } catch (const std::invalid_argument& ex) {
        std::cout << "[防呆攔截] 漏填出生日期已被攔下: " << ex.what() << '\n';
    }
    return 0;
}
