// ⚠ 錯誤示範（改寫自原書 Listing 9.32，補齊標頭檔並列印位址證明別名效應）
// 回傳非 const 參考 std::string&，讓外部呼叫端繞過 private 封裝直接竄改內部資料
#include <iostream>
#include <string>

class Person {
private:
    std::string name;
    int age;
public:
    Person(const std::string& name, int age) : name(name), age(age) {}

    // ⚠ 錯誤：為了省複製回傳可變參考，把私有成員門戶大開
    std::string& getName() { return name; }
    int getAge() { return age; }
};

int main() {
    Person sam("Samantha", 26);

    // name 是 sam.name 的別名（alias），而非複本
    std::string& name = sam.getName();
    std::cout << "修改前 sam.getName() = " << sam.getName() << '\n';
    std::cout << "&name          = " << &name << '\n';
    std::cout << "&sam.getName() = " << &sam.getName() << "（位址完全相同！）\n";

    // ⚠ 呼叫端以為在改區域變數，實際上直接竄改了 sam 的私有成員
    name += "x";
    std::cout << "修改後: " << sam.getName() << " is " << sam.getAge() << " years old\n";
    return 0;
}
