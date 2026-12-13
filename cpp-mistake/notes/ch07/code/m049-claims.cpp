// 筆者補充：驗證 Mistake 49 的三個說法
#include <iostream>
#include <memory>
#include <string>
#include <vector>

class Person {                 // 沒有預設建構子
    std::string name;
    int age;
public:
    Person(const std::string& n, int a) : name(n), age(a) {}
    const std::string& getName() const { return name; }
    int getAge() const { return age; }
};

class Badge {                  // 只能搬移、不能複製
    std::unique_ptr<int> id;
public:
    explicit Badge(int i) : id(std::make_unique<int>(i)) {}
    int get() const { return *id; }
};

int main() {
#ifdef NO_DEFAULT_ARRAY
    Person people[2];          // 沒有預設建構子 -> 編譯失敗
#endif
    // (1) C++11 聚合初始化：陣列也可以不用預設建構子
    Person people[] = {{"Susan", 21}, {"Jason", 25}};
    for (const auto& p : people) std::cout << p.getName() << " is " << p.getAge() << '\n';

    // (2) vector 不一定要元素可複製：只能搬移的型別也行
    std::vector<Badge> badges;
    badges.emplace_back(7);
    badges.push_back(Badge(8));
    std::cout << "badges: " << badges[0].get() << ' ' << badges[1].get() << '\n';

    // (3) vector(n) 一樣會呼叫預設建構子
#ifdef VECTOR_N
    std::vector<Person> v(2);
#endif
    return 0;
}
