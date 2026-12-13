// ⚠ 錯誤示範：在建構子與解構子內（間接）呼叫虛擬函式（改寫自原書 Listing 8.17，補上標頭檔並加入解構子觀察）
#include <iostream>
#include <string>

class Person {
private:
    std::string name;
public:
    Person(const std::string& name) : name(name) {
        std::cout << "[建構 Person]      ";
        // ⚠ 建構子中透過 print() 間接呼叫虛擬函式 getHonorific()
        print();
    }
    virtual ~Person() {
        std::cout << "[解構 ~Person]     ";
        // ⚠ 解構子中同樣只會呼叫到 Person::getHonorific()
        print();
    }
    void print() const { std::cout << getHonorific() << name << '\n'; }
    std::string getName() const { return getHonorific() + name; }
    virtual std::string getHonorific() const { return ""; }
};

class Student : public Person {
private:
    std::string year;
public:
    Student(const std::string& name, const std::string& year)
        : Person(name), year(year) {
        std::cout << "[建構 Student]     ";
        print();
    }
    ~Student() override {
        std::cout << "[解構 ~Student]    ";
        print();
    }
    std::string getHonorific() const override { return year + " "; }
};

class GradStudent : public Student {
private:
    bool candidate;
public:
    GradStudent(const std::string& name, const std::string& year,
                bool candidate)
        : Student(name, year), candidate(candidate) {
        std::cout << "[建構 GradStudent] ";
        print();
    }
    ~GradStudent() override {
        std::cout << "[解構 ~GradStudent] ";
        print();
    }
    std::string getHonorific() const override {
        return candidate ? "candidate " : "";
    }
};

int main() {
    GradStudent aimee("Aimee", "second year", true);
    return 0;
}
