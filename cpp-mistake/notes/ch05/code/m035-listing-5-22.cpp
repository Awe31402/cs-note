// 原書 Listing 5.22（原樣，只加 #include 和印 age 的一行）
#include <iostream>
#include <string>

struct Person {
    std::string name;
    int age;
    Person(const std::string& n, int a) : name(n), age(a) {}
    Person() : name("", 0) {}
};

int main() {
    Person people[3];
    Person suzy("Susan", 25);
    people[0] = suzy;
    Person anna("Annette", 32);
    people[2] = anna;
    std::cout << people[1].name << '\n';
    std::cout << "people[1].age = " << people[1].age << '\n';   // 筆者加的

    int count = 5;  // assume this is computed
    Person* others = new Person[count];
    return 0;
}
