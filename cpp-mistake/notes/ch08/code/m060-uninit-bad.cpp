// ⚠ 錯誤示範：建構子漏掉內建型別成員的初始化，並於函式體才指定（原書 Listing 8.21，補上標頭檔）
#include <iostream>
#include <string>

class Person {
private:
    std::string name; // 類別型別：進入建構子本體前會先預設建構為空字串
    int age;          // ⚠ 內建型別：未初始化時為不確定值（garbage）
public:
    // ⚠ 漏初始化 age，且對 name 先預設建構再指定（做了兩次工）
    Person(const std::string& name) { this->name = name; }
    void setAge(int age) { this->age = age; }
    friend std::ostream& operator<<(std::ostream&, const Person&);
};

std::ostream& operator<<(std::ostream& o, const Person& p) {
    // ⚠ 讀取未初始化的 p.age 屬未定義行為（UB）
    o << p.name << " is " << p.age << " years old";
    return o;
}

int main() {
    Person joey("Joey");
    std::cout << joey << '\n';
    return 0;
}
