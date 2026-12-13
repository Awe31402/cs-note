// 正確寫法：衍生類別自訂 operator=（包含 copy 與 move）時，先呼叫基底類別對應的 operator=
// 並補充對照 Rule of Zero（= default）版本

#include <iostream>
#include <string>
#include <utility>

class Person {
private:
    std::string name;
public:
    Person(const std::string& name) : name(name) {}
    const std::string& getName() const { return name; }
};

// 1. 原書 Listing 8.14：自訂 copy assignment 時明確呼叫 Person::operator=(o)
class Student : public Person {
private:
    double gpa;
public:
    Student(const std::string& name, double gpa) : Person(name), gpa(gpa) {}

    Student(const Student& o) = default;
    Student(Student&& o) noexcept = default;

    Student& operator=(const Student& o) {
        if (this == &o)
            return *this;
        Person::operator=(o); // 先呼叫基底類別的複製指定運算子
        gpa = o.gpa;          // 再複製衍生類別自己的成員
        return *this;
    }

    // 補充：若也自訂 move assignment，呼叫基底時務必加上 std::move(o)！
    Student& operator=(Student&& o) noexcept {
        if (this == &o)
            return *this;
        Person::operator=(std::move(o)); // 具名參數 o 是左值，必須 std::move 才會呼叫基底的 move 版本
        gpa = o.gpa;
        o.gpa = 0.0;
        return *this;
    }

    double getGpa() const { return gpa; }
};

// 2. 現代 C++ Rule of Zero：無特殊資源邏輯時，讓編譯器自動產生（會自動先呼叫基底類別）
class DefaultStudent : public Person {
private:
    double gpa;
public:
    DefaultStudent(const std::string& name, double gpa) : Person(name), gpa(gpa) {}
    DefaultStudent& operator=(const DefaultStudent&) = default;
    double getGpa() const { return gpa; }
};

int main() {
    std::cout << "=== 1. 原書 Listing 8.14：明確呼叫 Person::operator=(o) ===\n";
    Student thelma("Thelma", 3.85);
    Student louise("Louise", 3.75);
    louise = thelma;
    std::cout << thelma.getName() << ' ' << thelma.getGpa() << '\n';
    std::cout << louise.getName() << ' ' << louise.getGpa() << '\n';

    std::cout << "=== 2. 移動指定：Person::operator=(std::move(o)) ===\n";
    Student moved("Placeholder", 1.00);
    moved = std::move(thelma);
    std::cout << "moved: " << moved.getName() << ' ' << moved.getGpa() << '\n';

    std::cout << "=== 3. Rule of Zero（= default 自動呼叫基底類別） ===\n";
    DefaultStudent a("Alice", 4.0);
    DefaultStudent b("Bob", 3.2);
    b = a;
    std::cout << b.getName() << ' ' << b.getGpa() << '\n';
    return 0;
}
