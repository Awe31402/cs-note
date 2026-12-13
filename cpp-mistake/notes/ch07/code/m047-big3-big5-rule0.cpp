// 正確示範：完整演進 —— Classic Big 3 -> Modern Big 5 (noexcept move) -> Rule of 0
#include <iostream>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

struct TextSection {
    std::string text;
    explicit TextSection(std::string t = "default") : text(std::move(t)) {}
};

// 1. Classic C++98 Big 3（修正原書 Listing 7.8 漏右大括號並加入強例外安全）
namespace big3 {
class Page {
private:
    const TextSection* headers; // 共享（不擁有）
    TextSection* body;          // 獨佔動態資源
public:
    explicit Page(const TextSection* h, std::string b = "default")
        : headers(h), body(new TextSection(std::move(b))) {}

    // (1) Copy constructor：配置獨立新資源
    Page(const Page& o)
        : headers(o.headers), body(new TextSection(*o.body)) {}

    // (2) Copy assignment：自我指定保護 + 先配置再釋放（強例外安全）
    Page& operator=(const Page& o) {
        if (this == &o) return *this;
        TextSection* fresh = new TextSection(*o.body); // 若拋例外，原 body 完好
        delete body;
        body = fresh;
        headers = o.headers;
        return *this;
    }

    // (3) Destructor：釋放獨佔資源
    ~Page() { delete body; }

    void setBody(const std::string& s) { body->text = s; }
    const std::string& getBody() const { return body->text; }
};
} // namespace big3

// 2. Modern C++11/14 Big 5（手動管理資源時標明 noexcept 搬移，被搬空物件安全歸零）
namespace big5 {
class Page {
private:
    const TextSection* headers;
    TextSection* body;
public:
    explicit Page(const TextSection* h, std::string b = "default")
        : headers(h), body(new TextSection(std::move(b))) {}

    Page(const Page& o)
        : headers(o.headers),
          body(o.body ? new TextSection(*o.body) : nullptr) {}

    Page& operator=(const Page& o) {
        if (this == &o) return *this;
        TextSection* fresh = o.body ? new TextSection(*o.body) : nullptr;
        delete body;
        body = fresh;
        headers = o.headers;
        return *this;
    }

    // (4) Move constructor：偷指標並中和來源物件，標記 noexcept
    Page(Page&& o) noexcept
        : headers(o.headers), body(std::exchange(o.body, nullptr)) {
        o.headers = nullptr;
    }

    // (5) Move assignment：處理自我搬移、釋放舊資源並中和來源，標記 noexcept
    Page& operator=(Page&& o) noexcept {
        if (this == &o) return *this;
        delete body;
        headers = std::exchange(o.headers, nullptr);
        body = std::exchange(o.body, nullptr);
        return *this;
    }

    ~Page() { delete body; }

    void setBody(const std::string& s) { if (body) body->text = s; }
    std::string getBody() const { return body ? body->text : "<moved-from>"; }
};
} // namespace big5

// 3. Modern C++ Rule of 0：直接用值語意成員與智慧指標，0 個特殊成員函式自己寫
namespace rule0 {
class Page {
private:
    std::shared_ptr<const TextSection> headers; // 共享且自動計數釋放
    TextSection body;                           // 值語意：自動深複製、noexcept 搬移、自動解構
public:
    explicit Page(std::shared_ptr<const TextSection> h, std::string b = "default")
        : headers(std::move(h)), body(std::move(b)) {}

    // 不需手寫 destructor / copy / move，全部交給編譯器正確合成！
    void setBody(const std::string& s) { body.text = s; }
    const std::string& getBody() const { return body.text; }
    const std::string& getHeader() const { return headers->text; }
};
} // namespace rule0

int main() {
    const TextSection sharedHeader("ACME Wiki Header");

    std::cout << "=== 1. Classic Big 3 ===\n";
    big3::Page p1(&sharedHeader, "Page 1");
    big3::Page p2 = p1;  // 深複製建構
    p2.setBody("Page 2 edited");
    big3::Page p3(&sharedHeader, "Temp");
    p3 = p2;             // 深複製指定
    p3 = p3;             // 自我指定安全
    std::cout << "p1=" << p1.getBody() << ", p2=" << p2.getBody()
              << ", p3=" << p3.getBody() << '\n';

    std::cout << "\n=== 2. Modern Big 5 (noexcept move) ===\n";
    std::cout << "is_nothrow_move_constructible = " << std::boolalpha
              << std::is_nothrow_move_constructible_v<big5::Page> << '\n';
    big5::Page m1(&sharedHeader, "Move source");
    big5::Page m2 = std::move(m1); // 搬移建構，m1 中和為空
    std::cout << "after move: m1=" << m1.getBody() << ", m2=" << m2.getBody() << '\n';

    std::cout << "\n=== 3. Modern Rule of 0 ===\n";
    auto hdr = std::make_shared<const TextSection>("ACME Shared Header");
    rule0::Page r1(hdr, "Rule0 original");
    rule0::Page r2 = r1;
    r2.setBody("Rule0 clone");
    rule0::Page r3 = std::move(r1);
    std::cout << "header=" << r2.getHeader() << ", r2=" << r2.getBody()
              << ", r3=" << r3.getBody()
              << ", nothrow_move=" << std::is_nothrow_move_constructible_v<rule0::Page> << '\n';
    return 0;
}
