// 正確示範：對比陣列迫使類別提供預設建構子 vs vector 搭配無預設建構子的類別
// 對應原書 Ch7 §7.8 Mistake 49 Listing 7.15 與進階無預設建構子版本
#include <iostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

// 1. 原書 Listing 7.15 形式：為了讓 Person people[2] 編過，被迫保留無意義的預設建構子
class LegacyPerson {
private:
    std::string name;
    int age;
public:
    LegacyPerson() : name(""), age(0) {}
    LegacyPerson(const std::string& name, int age) : name(name), age(age) {}
    const std::string& getName() const { return name; }
    int getAge() const { return age; }
};

// 2. 嚴格維持類別不變式的設計：不提供預設建構子，物件一誕生就必須具備有效狀態
class Person {
private:
    std::string name;
    int age;
public:
    // 只提供帶參數建構子（編譯器不再自動產生預設建構子），並驗證不變式
    Person(std::string name, int age) : name(std::move(name)), age(age) {
        if (this->name.empty() || this->age < 0) {
            throw std::invalid_argument("Person requires non-empty name and non-negative age");
        }
    }
    const std::string& getName() const { return name; }
    int getAge() const { return age; }
};

// 編譯期驗證：Person 不可預設建構，徹底杜絕無意義空物件
static_assert(!std::is_default_constructible_v<Person>,
              "Person must not be default-constructible");

int main() {
    std::cout << "=== 1. 陣列強迫預設建構（原書 Listing 7.15 上半部）===\n";
    LegacyPerson people[2]; // 每個元素都被迫先填上 "" 與 0
    for (int i = 0; i < 2; ++i) {
        std::cout << "\"" << people[i].getName() << "\" is " << people[i].getAge() << '\n';
    }

    std::cout << "=== 2. 改用 vector + 移除預設建構子（嚴格不變式）===\n";
    std::vector<Person> peeps;
    peeps.reserve(2);
    // 直接原地建構有效物件，無需預設建構子
    peeps.emplace_back("Susan", 21);
    peeps.emplace_back("Jason", 25);

    for (const auto& p : peeps) {
        std::cout << p.getName() << " is " << p.getAge() << '\n';
    }
    return 0;
}
