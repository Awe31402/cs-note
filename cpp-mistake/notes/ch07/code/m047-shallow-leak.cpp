// ⚠ 錯誤示範 1：對應原書 Listing 7.7（淺複製 + 缺解構子 -> 狀態互相汙染 + 記憶體洩漏）
#include <iostream>
#include <string>

struct TextSection {
    std::string text;
    explicit TextSection(std::string t = "default") : text(std::move(t)) {}
};

class Page {
private:
    TextSection* headers; // 共享的公司頁首（非獨佔）
    TextSection* body;    // ⚠ 動態配置、理應獨佔的頁面內文
public:
    explicit Page(TextSection* h, std::string b = "Initial body")
        : headers(h), body(new TextSection(std::move(b))) {}
    // ⚠ 淺複製：兩個 Page 指向同一塊 body 記憶體
    Page(const Page& o) : headers(o.headers), body(o.body) {}
    Page& operator=(const Page&); // ⚠ 只宣告沒定義，漏寫解構子 ~Page()

    void setBody(const std::string& s) { body->text = s; }
    const std::string& getBody() const { return body->text; }
};

int main() {
    TextSection companyHeader("ACME Wiki Header");
    Page p1(&companyHeader, "Page 1 original");
    Page p2 = p1; // 呼叫淺複製建構子

    // 修改複製品 p2，卻連帶改壞原本的 p1！
    p2.setBody("Page 2 edited");
    std::cout << "p1 body = " << p1.getBody() << '\n';
    std::cout << "p2 body = " << p2.getBody() << '\n';
    // 離開作用域：因沒有 ~Page()，new TextSection 永遠不會被 delete -> 記憶體洩漏
    return 0;
}
