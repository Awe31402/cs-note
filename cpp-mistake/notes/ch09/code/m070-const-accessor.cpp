// 正確寫法（改寫自原書 Listing 9.26，補齊標頭檔並示範 const 物件呼叫）
#include <iostream>
#include <string>

class Person {
private:
    std::string name;
    int age;
public:
    Person(const std::string& name, int age) : name(name), age(age) {}

    // 加上 const：保證不修改任何非 mutable 成員變數
    const std::string& getName() const { return name; }

    // 加上 const：若不小心寫出 ++age; 編譯期立刻報錯
    int getAge() const {
#ifdef DEMO_MUTATION_ERROR
        ++age;  // 編譯失敗：read-only object 中不可修改成員
#endif
        return age;
    }
};

// 現在可以安全接收 const Person& 並呼叫存取子
void printPerson(const Person& p) {
    std::cout << p.getName() << " is " << p.getAge() << " years old\n";
}

int main() {
    Person amy("Aimee", 26);
    printPerson(amy);
    printPerson(amy);  // 重複讀取依然保持 26，不變式完好
    return 0;
}
