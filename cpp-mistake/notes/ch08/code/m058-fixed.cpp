// 正確示範：待物件完整建構後才呼叫虛擬函式（對應原書 Listing 8.18，補上 virtual 解構子與 override）
#include <iostream>
#include <memory>
#include <string>

class Person {
private:
    std::string name;
public:
    explicit Person(const std::string& name) : name(name) {}
    virtual ~Person() = default;
    void print() const { std::cout << getHonorific() << name << '\n'; }
    std::string getName() const { return getHonorific() + name; }
    virtual std::string getHonorific() const { return ""; }
};

class Student : public Person {
private:
    std::string year;
public:
    Student(const std::string& name, const std::string& year)
        : Person(name), year(year) {}
    std::string getHonorific() const override { return year + " "; }
};

class GradStudent : public Student {
private:
    bool candidate;
public:
    GradStudent(const std::string& name, const std::string& year,
                bool candidate)
        : Student(name, year), candidate(candidate) {}
    std::string getHonorific() const override {
        return candidate ? "candidate " : "";
    }
};

// 進階模式（筆者補充）：若建立後務必執行一次多型動作，可用工廠函式封裝
template <typename T, typename... Args>
std::unique_ptr<T> createAndAnnounce(Args&&... args) {
    auto obj = std::make_unique<T>(std::forward<Args>(args)...);
    obj->print(); // 此時物件已完整建構，vptr 指向最衍生類別
    return obj;
}

int main() {
    std::cout << "=== 1. 原書 Listing 8.18：建構完成後呼叫 print() ===\n";
    GradStudent aimee("Aimee", "second year", true);
    aimee.print();

    std::cout << "=== 2. 透過基底參考多型呼叫 ===\n";
    const Person& ref = aimee;
    ref.print();

    std::cout << "=== 3. 工廠函式（建構完成後立刻多型初始化/印出）===\n";
    auto bob = createAndAnnounce<Student>("Bob", "third year");
    return 0;
}
