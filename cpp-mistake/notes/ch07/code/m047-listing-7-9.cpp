// 原書 Listing 7.9（補 #include <memory>；-DCOPY_MOVED 示範複製被搬空的物件）
#include <memory>
#include <utility>
class TextSection {
    // assume a clever implementation
};

class Page {
private:
    TextSection* headers;
    std::unique_ptr<TextSection> body;
public:
    Page(TextSection* h) : headers(h),
body(std::make_unique<TextSection>()) {}
    Page(const Page& o) : headers(o.headers),
body(std::make_unique<TextSection>(*o.body)) {}
    Page& operator=(const Page& o) {
        headers = o.headers;
        body = std::make_unique<TextSection>(*o.body);
        return *this;
    }
    Page(Page&&) = default;
    Page &operator=(Page&&) = default;
};

int main() {
    Page p1(new TextSection());
    Page p2 = p1;
#ifdef COPY_MOVED
    Page p3 = std::move(p1);
    Page p4 = p1;   // p1.body 已經是 nullptr，*o.body 解參考空指標
#endif
    return 0;
}
