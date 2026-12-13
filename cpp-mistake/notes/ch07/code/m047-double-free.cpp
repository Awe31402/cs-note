// ⚠ 錯誤示範 2：只補了 ~Page() 卻漏寫深複製（半套 Big 3）-> ASan 立刻抓出 double-free
#include <iostream>
#include <string>

struct TextSection {
    std::string text;
    explicit TextSection(std::string t = "default") : text(std::move(t)) {}
};

class Page {
private:
    TextSection* headers;
    TextSection* body;
public:
    explicit Page(TextSection* h, std::string b = "Initial body")
        : headers(h), body(new TextSection(std::move(b))) {}
    // ⚠ 未自訂複製建構子與複製指定運算子，編譯器產生逐成員淺複製
    ~Page() { delete body; } // ⚠ 兩物件共享同一塊 body，解構時二次釋放（UB）

    const std::string& getBody() const { return body->text; }
};

int main() {
    TextSection companyHeader("ACME Wiki Header");
    Page p1(&companyHeader, "Hello");
    Page p2 = p1; // 編譯器合成的淺複製：p2.body == p1.body
    std::cout << "p1=" << p1.getBody() << ", p2=" << p2.getBody() << '\n';
    // 離開作用域：先 ~p2() delete body，接著 ~p1() 再次 delete 同一塊位址 -> double-free!
    return 0;
}
