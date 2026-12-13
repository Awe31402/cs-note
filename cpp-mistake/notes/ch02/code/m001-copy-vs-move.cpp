// 原書 Listing 2.2 的做法，加上 64 MiB 的資料與計時，比較 copy 與 move。
#include <chrono>
#include <cstdio>
#include <utility>   // std::move（原書 Listing 2.2 沒寫這行）
#include <vector>

struct TextSection {
    std::vector<char> text = std::vector<char>(64 << 20, 'x');  // 64 MiB
};

class Page {
    TextSection* headers;
    TextSection* body;
public:
    explicit Page(TextSection* h) : headers(h), body(new TextSection()) {}
    // 複製建構子：深複製 body（headers 是共用、不擁有）
    Page(const Page& o) : headers(o.headers), body(new TextSection(*o.body)) {}
    // 移動建構子：只搬指標，然後把來源清空
    Page(Page&& o) noexcept : headers(o.headers), body(o.body) {
        o.headers = nullptr;
        o.body = nullptr;
    }
    Page& operator=(const Page&) = delete;  // 這個示範用不到，直接禁止
    Page& operator=(Page&&) = delete;
    ~Page() { delete body; }
    const TextSection* b() const { return body; }
};

template <class F> double ms(F f) {
    auto t0 = std::chrono::steady_clock::now();
    f();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

int main() {
    TextSection hdr;
    Page p1(&hdr);
    std::printf("p1.body          = %p\n", (const void*)p1.b());

    // 只量「建構」那一步；解構（釋放 64 MiB）放到計時外面
    Page* p2 = nullptr;
    double t_copy = ms([&] { p2 = new Page(p1); });             // 左值 -> 複製建構子
    std::printf("copy: %8.3f ms   p2.body = %p（新的一塊），p1 還在：%p\n",
                t_copy, (const void*)p2->b(), (const void*)p1.b());

    Page* p3 = nullptr;
    double t_move = ms([&] { p3 = new Page(std::move(p1)); });  // 右值 -> 移動建構子
    std::printf("move: %8.3f ms   p3.body = %p（就是 p1 原本那塊），p1 被清空：%p\n",
                t_move, (const void*)p3->b(), (const void*)p1.b());
    delete p2;
    delete p3;
}
