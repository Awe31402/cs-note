// 正確寫法：原書修正（delete 後設為 nullptr）與 Modern C++ 寫法（std::unique_ptr）
#include <iostream>
#include <memory>
#include <string>

class Person {
private:
    std::string name;
    int age;
public:
    Person(const std::string& name, int age) : name(name), age(age) {}
    const std::string& getName() const { return name; }
    int getAge() const { return age; }
};

int main() {
    std::cout << "=== 1. 傳統指標：delete 後立刻設為 nullptr（對照 Listing 12.6）===\n";
    Person* anne = new Person("Annette", 28);
    if (anne)
        std::cout << anne->getName() << " is " << anne->getAge() << " years old\n";

    delete anne;
    anne = nullptr; // 清除懸置位址（C++11 起優先用 nullptr 而非 NULL）

    if (anne)
        std::cout << anne->getName() << " is " << anne->getAge() << " years old\n";
    else
        std::cout << "anne is nullptr -> safely skipped\n";

    // 對 nullptr 再次 delete 是標準保證的安全空操作（no-op）
    delete anne;

    std::cout << "\n=== 2. Modern C++：使用 std::unique_ptr 自動管理與置空 ===\n";
    auto bob = std::make_unique<Person>("Bob", 35);
    if (bob)
        std::cout << bob->getName() << " is " << bob->getAge() << " years old\n";

    bob.reset(); // 原子式地釋放物件並將內部指標設為 nullptr
    if (!bob)
        std::cout << "bob is empty after reset() -> safely skipped\n";
    bob.reset(); // 重複 reset() 也是安全空操作
    return 0;
}
