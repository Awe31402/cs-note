// 原書 Listing 2.1（⚠ 錯誤示範），只加了 #include 與觀察用的 printf。
#include <cstdio>

struct TextSection {
    TextSection() { std::puts("  TextSection()  建立"); }
    TextSection(const TextSection&) { std::puts("  TextSection(const&)  複製！"); }
};

class Page {
private:
    TextSection* headers;
    TextSection* body;
public:
    Page(TextSection* h) : headers(h), body(new TextSection()) {}
    Page(Page& o);                     // 非 const 參考：要改動來源
    ~Page() { if (body) delete body; }
    const TextSection* b() const { return body; }
};

Page::Page(Page& o) {
    if (this == &o)                    // 建構子裡自我檢查沒有意義（見筆記 4.1）
        return;
    body = new TextSection(*o.body);   // 深複製：多一份資料
    delete o.body;                     // 再把來源那份刪掉
    o.body = 0;
    headers = o.headers;
    o.headers = 0;
}

int main() {
    std::puts("Page p1(new TextSection());");
    Page p1(new TextSection());
    std::printf("  p1.body = %p\n", (const void*)p1.b());
    std::puts("Page p2 = p1;");
    Page p2 = p1;
    std::printf("  p1.body = %p, p2.body = %p\n", (const void*)p1.b(), (const void*)p2.b());
    return 0;
}
