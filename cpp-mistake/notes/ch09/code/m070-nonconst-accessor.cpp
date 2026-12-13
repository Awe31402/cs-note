// ⚠ 錯誤示範（改寫自原書 Listing 9.25，補齊標頭檔以可獨立編譯）
// 示範未標記 const 的存取子如何在編譯器零警告下悄悄修改物件狀態，且無法用於 const 物件
#include <iostream>
#include <string>

class Person {
private:
    std::string name;
    int age;
public:
    Person(const std::string& name, int age) : name(name), age(age) {}

    // ⚠ 未標記 const：無法對 const Person 呼叫
    const std::string& getName() { return name; }

    // ⚠ 未標記 const：編譯器無法攔截意外修改成員變數 age
    int getAge() {
        ++age;  // 意外的狀態修改（原書示範 typo / 邏輯誤改）
        return age;
    }
};

#ifdef DEMO_CONST_OBJ_ERROR
void printPerson(const Person& p) {
    // 編譯失敗：const 物件只能呼叫 const 成員函式
    std::cout << p.getName() << " is " << p.getAge() << " years old\n";
}
#endif

int main() {
    Person amy("Aimee", 26);
    // 第一次呼叫就把 26 悄悄改成 27
    std::cout << amy.getName() << " is " << amy.getAge() << " years old\n";
    // 再次「讀取」年齡，結果又變成 28！
    std::cout << amy.getName() << " is " << amy.getAge() << " years old\n";
    return 0;
}
