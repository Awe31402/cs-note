// 筆者補充：(1) Figure 7.1 的切割（slicing）(2) Listing 7.13 的 Moveable 沒有 virtual 解構子
#include <iostream>
#include <memory>
#include <string>
#include <vector>

struct Person {
    std::string name;
    int age;
    virtual ~Person() = default;
    virtual std::string kind() const { return "Person"; }
};
struct Student : Person {
    double gpa = 0;
    std::string kind() const override { return "Student"; }
};

// 原書 Listing 7.13 的 Moveable：沒有 virtual 解構子
class Moveable {
public:
    virtual void move(int) = 0;
    virtual double getPosition() = 0;
};
class Horse : public Moveable {
    std::string name = std::string(40, 'h');   // 有需要解構的成員
    double position = 0;
public:
    void move(int offset) override { position += offset; }
    double getPosition() override { return position; }
};

int main() {
    std::cout << "sizeof(Person)=" << sizeof(Person)
              << ", sizeof(Student)=" << sizeof(Student) << '\n';

    Student sally;
    sally.name = "Sally"; sally.age = 20; sally.gpa = 3.9;
    std::vector<Person> byValue;
    byValue.push_back(sally);                       // 切割：只複製 Person 那一段
    std::vector<std::unique_ptr<Person>> byPtr;
    byPtr.push_back(std::make_unique<Student>(sally));
    std::cout << "vector<Person>:      " << byValue[0].kind() << '\n';
    std::cout << "vector<unique_ptr>:  " << byPtr[0]->kind() << '\n';

#ifdef DELETE_VIA_BASE
    Moveable* m = new Horse;
    m->move(2);
    delete m;                                       // UB：~Horse 不會被呼叫
#endif
    return 0;
}
