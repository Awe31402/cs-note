// 原書 Listing 2.13 的 Student：建構子把 gpa 寫死成 0
#include <cstdio>
#include <stdexcept>
#include <string>

struct Student {
    std::string name;
    int id;
    double gpa;
    Student(const std::string& name, int id, double gpa) : name(name),
            id(id), gpa(0) {
        if (gpa < 0)
            throw std::invalid_argument("gpa is negative");
    }
};

int main() {
    Student* sammy = nullptr;
    sammy = new Student("Samuel", 0, 3.75);
    std::printf("sammy->gpa = %g（傳進去的是 3.75）\n", sammy->gpa);
    delete sammy;
    sammy = nullptr;
}
