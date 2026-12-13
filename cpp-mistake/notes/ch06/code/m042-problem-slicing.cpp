// ⚠ 錯誤示範：對應原書 Listing 6.14，示範將衍生類別放入 std::vector<Person> 導致物件切片
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct Person {
    std::string name;
    explicit Person(const std::string& n) : name(n) {}
    virtual std::string toString() const { return name; }
    virtual ~Person() = default;
};

struct Employee : public Person {
    double salary;
    Employee(const std::string& n, double s) : Person(n), salary(s) {}
    std::string toString() const override {
        std::stringstream ss;
        ss << Person::name << " gets paid " << salary;
        return ss.str();
    }
};

int main() {
    Person p("Sue");
    Employee e("Jane", 123.45);

    // ⚠ 錯誤：std::vector<Person> 只為每個元素配置 sizeof(Person)
    std::vector<Person> people;
    people.push_back(p);
    // ⚠ 物件切片（object slicing）：Employee 的 salary 與動態型別全部遺失
    people.push_back(e);

    std::cout << "=== 1. std::vector<Person>（發生切片，失去多型）===\n";
    for (int i = 0; i < people.size(); ++i) {
        std::cout << people[i].toString() << '\n';
    }

    // ⚠ 若在 C++17/20 下嘗試宣告 std::vector<std::auto_ptr<Person>>，std::auto_ptr 已遭移除；
    // 即使在 C++98/14，auto_ptr 因缺乏 const 複製建構語意也無法放入標準容器。

    // 原書 Listing 6.14 中開發者被迫拆成兩個獨立容器的權宜解法
    std::cout << "=== 2. 拆成各自獨立的容器（失去統一多型集合的彈性）===\n";
    std::vector<Person> peeps;
    peeps.push_back(p);
    for (int i = 0; i < peeps.size(); ++i) {
        std::cout << peeps[i].toString() << '\n';
    }

    std::vector<Employee> emps;
    emps.push_back(e);
    for (int i = 0; i < emps.size(); ++i) {
        std::cout << emps[i].toString() << '\n';
    }
    return 0;
}
