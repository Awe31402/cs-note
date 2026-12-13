// 正確示範：對照原書 C++98 解法（Listing 6.15）與 Modern C++（unique_ptr / reference_wrapper）
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

struct Person {
    std::string name;
    explicit Person(const std::string& n) : name(n) {}
    virtual std::string toString() const { return name; }
    // 多型基底類別務必宣告 virtual 解構子
    virtual ~Person() {
        std::cout << "  [~Person] " << name << '\n';
    }
};

struct Employee : public Person {
    double salary;
    Employee(const std::string& n, double s) : Person(n), salary(s) {}
    std::string toString() const override {
        std::stringstream ss;
        ss << Person::name << " gets paid " << salary;
        return ss.str();
    }
    ~Employee() override {
        std::cout << "  [~Employee] " << name << '\n';
    }
};

int main() {
    // 1. 原書 Listing 6.15（C++98 權宜寫法：非擁有的 raw pointer 指向壽命更長的區域物件）
    std::cout << "=== 1. C++98 原書寫法：std::vector<Person*>（指向區域物件）===\n";
    {
        Person p("Sue");
        Employee e("Jane", 123.45);

        std::vector<Person*> people;
        people.push_back(&p);
        people.push_back(&e);
        for (const Person* ptr : people) {
            std::cout << ptr->toString() << '\n';
        }
    }

    // 2. Modern C++ 推薦（容器擁有物件生命週期）：std::vector<std::unique_ptr<Person>>
    std::cout << "\n=== 2. Modern C++（獨佔所有權）：std::vector<std::unique_ptr<Person>> ===\n";
    {
        std::vector<std::unique_ptr<Person>> owned_people;
        owned_people.push_back(std::make_unique<Person>("Alice"));
        owned_people.push_back(std::make_unique<Employee>("Bob", 987.65));

        for (const auto& ptr : owned_people) {
            std::cout << ptr->toString() << '\n';
        }
        // 離開區塊時，unique_ptr 自動 delete 並透過 virtual ~Person() 正確解構衍生類別
    }

    // 3. Modern C++ 推薦（外部擁有、容器僅借用非空參考）：std::vector<std::reference_wrapper<Person>>
    std::cout << "\n=== 3. Modern C++（非擁有借用）：std::vector<std::reference_wrapper<Person>> ===\n";
    {
        Person p("Carol");
        Employee e("Dave", 555.0);

        std::vector<std::reference_wrapper<Person>> borrowed_people;
        borrowed_people.push_back(std::ref(p));
        borrowed_people.push_back(std::ref(e));

        for (const Person& person : borrowed_people) {
            std::cout << person.toString() << '\n';
        }
    }
    return 0;
}
