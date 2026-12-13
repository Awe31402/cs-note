// ⚠ 錯誤示範（節錄自原書 Listing 8.13，補上標頭檔以便編譯）
// 衍生類別自訂 operator= 卻忘了呼叫基底類別的 Person::operator=(o)

#include <iostream>
#include <string>

class Person {
private:
    std::string name;
public:
    Person(const std::string& name) : name(name) {}
    const std::string& getName() const { return name; }
};

class Student : public Person {
private:
    double gpa;
public:
    Student(const std::string& name, double gpa) : Person(name), gpa(gpa) {}
    Student& operator=(const Student& o) {
        if (this == &o)
            return *this;
        // ⚠ 遺漏 Person::operator=(o); —— 基底類別私有成員 name 完全沒有被複製！
        gpa = o.gpa;
        return *this;
    }
    double getGpa() const { return gpa; }
};

int main() {
    Student thelma("Thelma", 3.85);
    Student louise("Louise", 3.75);

    louise = thelma;
    std::cout << thelma.getName() << ' ' << thelma.getGpa() << '\n';
    std::cout << louise.getName() << ' ' << louise.getGpa() << '\n';
    return 0;
}
