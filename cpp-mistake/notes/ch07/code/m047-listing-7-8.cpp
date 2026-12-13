// 原書 Listing 7.8（原樣；-DFIX_BRACE 補上 operator= 漏掉的右大括號）
class TextSection {
    // assume a clever implementation
};

class Page {
private:
    TextSection* headers;
    TextSection* body;
public:
    Page(TextSection* h) : headers(h), body(new TextSection()) {}
    Page(const Page& o) : headers(o.headers), body(new TextSection(*(o.body))) {}
    Page& operator=(const Page&);
    ~Page() { delete body; }
};
Page& Page::operator=(const Page& o) {
    if (this == &o)
        return *this;
    headers = o.headers;
    delete body;
    body = new TextSection(*(o.body));
    return *this;
#ifdef FIX_BRACE
}
#endif

int main() {
    Page p1(new TextSection());
    Page p2 = p1;
    return 0;
}
