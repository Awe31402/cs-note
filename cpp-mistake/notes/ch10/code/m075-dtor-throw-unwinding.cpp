// ⚠ 錯誤示範：以 noexcept(false) 重現原書 Analysis 的「堆疊展開期間雙重例外」崩潰
#include <iostream>
#include <string>

struct Paragraph {};

class Page {
private:
    std::string title;
    Paragraph* pgph;
public:
    Page(const std::string& title) : title(title), pgph(nullptr) {}
    // ⚠ 即使刻意宣告 noexcept(false) 允許解構子拋例外，在堆疊展開期間拋出第二個例外仍會立刻 std::terminate()
    ~Page() noexcept(false) {
        if (pgph == nullptr)
            throw std::string("destructor");
        delete pgph;
    }
};

int main() {
    // 第一段：離開作用域時沒有其他例外進行中 -> 勉強「碰巧」被 catch 接住
    try {
        Page p("Catching Up");
    } catch (const std::string& ex) {
        std::cout << "Exception caught: " << ex << '\n';
    }

    // 第二段：try 區塊先拋出 "try block"，堆疊展開呼叫 ~Page() 又拋出 "destructor" -> 雙重例外 -> std::terminate()
    try {
        Page p("Trouble Ahead");
        throw std::string("try block");
    } catch (const std::string& ex) {
        std::cout << "Exception caught: " << ex << '\n';
    }
    return 0;
}
