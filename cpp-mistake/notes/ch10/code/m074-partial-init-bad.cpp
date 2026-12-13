// ⚠ 錯誤示範（改寫自原書 Listing 10.1，補上標頭檔以便編譯）
// 展示：部分初始化建構子（未初始化 age）與依賴 isValid() 檢查容易漏檢的問題
#include <iostream>
#include <string>

class Person {
private:
    std::string name;
    int age;
public:
    // ⚠ 錯誤 1：只初始化 name，把內建型別 age 留在未初始化狀態（垃圾值）
    Person(const std::string& name) : name(name) {}
    // ⚠ 錯誤 2：未驗證 age 合法性，允許負數進入物件狀態
    Person(const std::string& name, int age) : name(name), age(age) {}
    int getAge() const { return age; }
    const std::string& getName() const { return name; }
    bool isValid() const { return age > -1; }
};

int main() {
    // sally 的 age 未初始化：讀取它是未定義行為（UB）
    Person sally("Sally");
    std::cout << sally.getName() << " is " << sally.getAge()
              << " years old (isValid=" << std::boolalpha << sally.isValid() << ")\n";

    // brian 帶入非法資料 -1，但建構子沒有拒絕它
    Person brian("Brian", -1);
    std::cout << brian.getName();
    if (brian.isValid()) // 呼叫端這次記得檢查
        std::cout << " is " << brian.getAge() << " years old\n";
    else
        std::cout << " is invalid\n";

    // ⚠ 呼叫端下一次忘了檢查 isValid()，直接印出非法狀態
    std::cout << brian.getName() << " is " << brian.getAge()
              << " years old\n";
    return 0;
}
