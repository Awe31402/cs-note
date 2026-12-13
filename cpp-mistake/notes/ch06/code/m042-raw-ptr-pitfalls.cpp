// ⚠ 錯誤示範：std::vector<Person*> 原始指標的兩大實務陷阱
//   參數 "leak"     ：存放 heap 物件卻忘記手動 delete -> 記憶體洩漏（LSan 抓包）
//   參數 "dangling" ：存放指向另一個 vector 元素的指標，擴容後成為懸置指標（ASan 抓包）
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

void demo_raw_ptr_leak() {
    std::cout << "=== 陷阱 A：std::vector<Person*> 存放 new 物件，離開作用域不會自動 delete ===\n";
    std::vector<Person*> people;
    people.push_back(new Person("Sue"));
    people.push_back(new Employee("Jane", 123.45));
    for (const Person* ptr : people) {
        std::cout << ptr->toString() << '\n';
    }
    // ⚠ 離開函式時 vector 只釋放指標陣列本身，不會呼叫 delete -> 兩個 heap 物件全數洩漏！
}

void demo_reallocation_dangling() {
    std::cout << "=== 陷阱 B：指標指向另一個 vector 的元素，擴容後變成懸置指標 ===\n";
    std::vector<Employee> staff;
    staff.reserve(1);
    staff.emplace_back("Jane", 123.45);

    std::vector<Person*> roster;
    // 記下 staff[0] 目前的記憶體位址
    roster.push_back(&staff[0]);

    // 觸發 staff 重新配置（reallocation），舊記憶體區塊被釋放
    staff.emplace_back("Bob", 456.78);
    staff.emplace_back("Carol", 789.00);

    // ⚠ 未定義行為（UB）：roster[0] 仍指向已釋放的舊記憶體（heap-use-after-free）
    std::cout << roster[0]->toString() << '\n';
}

int main(int argc, char* argv[]) {
    std::string mode = (argc > 1) ? argv[1] : "leak";
    if (mode == "dangling") {
        demo_reallocation_dangling();
    } else {
        demo_raw_ptr_leak();
    }
    return 0;
}
