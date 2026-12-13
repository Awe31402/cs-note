// ⚠ 筆者補充示範：對暫時物件呼叫回傳 const std::string& 的存取子，造成懸空參考（dangling reference）
// 編譯並開啟 ASan：g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined ...
#include <iostream>
#include <string>

class Person {
private:
    std::string name;
public:
    explicit Person(std::string n) : name(std::move(n)) {}
    const std::string& getName() const { return name; }
};

Person makeLongNamedPerson() {
    // 超過 SSO（Small String Optimization）長度，確保資料在 heap 上，方便 ASan 立即抓出 use-after-free
    return Person("Samantha-Elizabeth-Montgomery-III");
}

int main() {
    // ⚠ 暫時物件在此分號結束後立即解構！const std::string& 不會延長其生命週期
    const std::string& dangling = makeLongNamedPerson().getName();
    // ⚠ 未定義行為（UB）：存取已解構物件的成員
    std::cout << dangling << '\n';
    return 0;
}
