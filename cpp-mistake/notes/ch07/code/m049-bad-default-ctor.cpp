// ⚠ 錯誤示範：依賴編譯器隱含產生的預設建構子，導致物件處於無意義／未初始化狀態
// 對應原書 Ch7 §7.8 Mistake 49 Listing 7.14（補上標頭檔以便編譯）
#include <iostream>
#include <string>

class Person {
private:
    std::string name; // 預設建構為空字串 ""（無意義姓名）
    int age;          // ⚠ 內建型別未初始化，保留垃圾值（讀取即為 UB）
public:
    std::string getName() { return name; }
    int getAge() { return age; }
};

int main() {
    // ⚠ 呼叫編譯器產生的預設建構子：name=""，age 未初始化
    Person p1;
    std::cout << "name=\"" << p1.getName() << "\" age=" << p1.getAge() << '\n';
    return 0;
}
