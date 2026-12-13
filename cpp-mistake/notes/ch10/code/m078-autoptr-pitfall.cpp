// ⚠ 錯誤／歷史警示示範：對應原書 Listing 10.11（Ch10 §10.6 Mistake 78）
// 展示 std::auto_ptr 複製時悄悄清空來源指標的危險語意，且已在 C++11 棄用、C++17 移除。
// 請以 -std=c++14 編譯觀察棄用警告，並以 -std=c++20 觀察移除後的編譯錯誤。
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

struct Student {
    std::string name;
    double gpa;
    Student(const std::string& name, double gpa) : name(name), gpa(gpa) {
        if (gpa < 0)
            throw std::invalid_argument("gpa is negative");
    }
};

int main() {
    std::auto_ptr<Student> sammy(new Student("Samuel", 3.75));
    // ⚠ 看似「複製」語法，實則悄悄把所有權轉走並將 sammy 設成 nullptr
    std::auto_ptr<Student> copyOfSammy = sammy;
    std::cout << "sammy.get() == nullptr? " << (sammy.get() == nullptr ? "YES" : "NO") << '\n';
    std::cout << "copyOfSammy->name = " << copyOfSammy->name << '\n';
    return 0;
}
