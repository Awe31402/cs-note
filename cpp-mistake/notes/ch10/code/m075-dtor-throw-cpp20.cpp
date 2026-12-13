// ⚠ 錯誤示範（原書 Listing 10.3 補上標頭檔）
// 實測 C++11/20 隱含 noexcept(true) 解構子與 C++98 行為的關鍵差異
#include <iostream>
#include <string>

struct Paragraph {};

class Page {
private:
    std::string title;
    Paragraph* pgph;
public:
    Page(const std::string& title) : title(title), pgph(0) {}
    // ⚠ C++11 起解構子隱含 noexcept(true)：一旦例外離開函式體，無論有無其他例外都在執行中，立刻呼叫 std::terminate()
    ~Page() {
        if (pgph == 0)
            throw std::string("destructor");
        delete pgph;
    }
};

int main() {
    try {
        Page p("Catching Up"); // C++20 下這第一段就會直接 terminate！
    } catch (const std::string& ex) {
        std::cout << "Exception caught: " << ex << '\n';
    }
    try {
        Page p("Trouble Ahead");
        throw std::string("try block");
    } catch (const std::string& ex) {
        std::cout << "Exception caught: " << ex << '\n';
    }
    return 0;
}
