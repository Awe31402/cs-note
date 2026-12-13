// ⚠ 錯誤示範（對應原書 Ch8 §8.4 Mistake 53 Listing 8.6，補齊標頭檔以便編譯）
// 展示 protected 實例變數如何讓衍生類別繞過基底類別的驗證邏輯、破壞類別不變式
#include <iostream>
#include <stdexcept>
#include <string>

class Person {
protected:
    std::string name;
    int age; // 容易被衍生類別直接竄改的實例變數
public:
    Person(const std::string& name, int age) : name(name) {
        // 基底建構子正確驗證不變式（age >= 0）
        if (age < 0)
            throw std::invalid_argument("negative age");
        this->age = age;
    }
    std::string getName() const { return name; }
    int getAge() const { return age; }
};

class Student : public Person {
private:
    double gpa;
public:
    Student(const std::string& name, int age, double gpa)
        : Person(name, age), gpa(gpa) {}
    double getGpa() const { return gpa; }
    // ⚠ 為了圖方便直接寫入 protected 成員 age，完全繞過 age >= 0 的驗證
    void setAge(int age) { this->age = age; }
};

int main() {
    Student jane("Jane", 26, 3.85);
    jane.setAge(-26); // 類別不變式在此遭到靜默破壞
    std::cout << "Jane is " << jane.getAge() << " years old\n";
    return 0;
}
