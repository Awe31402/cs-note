// 正確寫法（改寫自原書 Listing 9.33，並示範零複製唯讀參考 vs 明確複製）
#include <iostream>
#include <string>

class Person {
private:
    std::string name;
    int age;
public:
    Person(const std::string& name, int age) : name(name), age(age) {}

    // 回傳 const 參考 + const 成員函式：兼顧零複製效能與封裝完整性
    const std::string& getName() const { return name; }
    int getAge() const { return age; }
};

int main() {
    Person sam("Samantha", 26);

    // 1. 零複製唯讀存取：位址相同，但編譯期禁止修改
    const std::string& name = sam.getName();
#ifdef DEMO_MUTATE_ERROR
    name += "x";  // 編譯失敗：不可修改 const std::string&
#endif
    std::cout << "[唯讀參考] " << name << " is " << sam.getAge() << " years old\n";
    std::cout << "  &name == &sam.getName() ? "
              << (&name == &sam.getName() ? "true（零複製）" : "false") << '\n';

    // 2. 若呼叫端真的需要修改字串，明確複製一份，完全不影響物件原狀態
    std::string localCopy = sam.getName();
    localCopy += "x";
    std::cout << "[明確複製] localCopy = " << localCopy
              << "，原物件 sam.getName() 仍為 " << sam.getName() << '\n';
    return 0;
}
