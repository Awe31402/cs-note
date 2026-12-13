// ⚠ 錯誤示範（忠實重現原書 Listing 7.1，僅補上必要標頭檔以便編譯）
#include <iostream>
#include <string>

struct Person {
    int age;          // 內建型別：default-initialization 不會清零
    std::string name; // 類別型別：會呼叫 std::string 預設建構子（空字串）
};

int main() {
    // ⚠ default-initialization：p1.age 為未初始化垃圾值，讀取屬未定義行為（UB）
    Person p1;
    std::cout << "p1 (default-init): age=" << p1.age << " name='" << p1.name
              << "'\n";

    // value-initialization：因無使用者提供預設建構子，先 zero-init（age=0）再建構 name
    Person p2 = Person();
    std::cout << "p2 (value-init)  : age=" << p2.age << " name='" << p2.name
              << "'\n";
    return 0;
}
