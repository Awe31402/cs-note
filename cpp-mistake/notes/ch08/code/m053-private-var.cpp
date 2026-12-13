// 正確示範（對應原書 Ch8 §8.4 Mistake 53 Listing 8.7，並補充 protected 驗證 mutator 用法）
#include <iostream>
#include <stdexcept>
#include <string>

// === 1. 原書 Listing 8.7：將實例變數改為 private，由基底類別統一驗證 ===
class Person {
private:
    std::string name;
    int age; // 改為 private，防止任何衍生類別繞過驗證直接修改
public:
    Person(std::string name, int age) : name(std::move(name)) {
        setAge(age); // 建構子也共用同一份驗證邏輯（遵守 DRY）
    }
    std::string getName() const { return name; }
    int getAge() const { return age; }
    void setAge(int age) {
        if (age < 0)
            throw std::invalid_argument("negative age");
        this->age = age;
    }
};

class Student : public Person {
private:
    double gpa;
public:
    Student(std::string name, int age, double gpa)
        : Person(std::move(name), age), gpa(gpa) {}
    double getGpa() const { return gpa; }
    // 不需重複實作 setAge；直接使用 Person::setAge
};

// === 2. 原書 Solution 補充：若不希望外部呼叫端修改，但允許衍生類別受控修改 ===
class RestrictedPerson {
private:
    std::string name;
    int age;
protected:
    // 僅對衍生類別開放的驗證 mutator：外部無法呼叫，衍生類別也必須通過驗證
    void setAge(int newAge) {
        if (newAge < 0)
            throw std::invalid_argument("negative age");
        age = newAge;
    }
public:
    RestrictedPerson(std::string name, int age) : name(std::move(name)), age(0) {
        setAge(age);
    }
    int getAge() const { return age; }
};

class EnrolledStudent : public RestrictedPerson {
public:
    EnrolledStudent(std::string name, int age)
        : RestrictedPerson(std::move(name), age) {}
    void celebrateBirthday() { setAge(getAge() + 1); }
    void attemptInvalidAge() { setAge(-5); } // 仍會被基底類別攔截
};

int main() {
    std::cout << "=== 1. Listing 8.7：private 成員 + public 驗證 mutator ===\n";
    Student jane("Jane", 26, 3.85);
    try {
        jane.setAge(-26); // 觸發 Person::setAge 驗證並拋出例外
    } catch (const std::invalid_argument& ex) {
        std::cout << "攔截非法修改：" << ex.what()
                  << "（目前年齡仍維持 " << jane.getAge() << "）\n";
    }

    std::cout << "=== 2. private 成員 + protected 驗證 mutator ===\n";
    EnrolledStudent bob("Bob", 20);
    bob.celebrateBirthday();
    std::cout << "Bob 生日後年齡：" << bob.getAge() << '\n';
    try {
        bob.attemptInvalidAge();
    } catch (const std::invalid_argument& ex) {
        std::cout << "衍生類別嘗試寫入負值亦被攔截：" << ex.what()
                  << "（年齡維持 " << bob.getAge() << "）\n";
    }
    return 0;
}
