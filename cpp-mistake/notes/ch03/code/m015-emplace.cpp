// push_back(T(...)) vs emplace_back(...)：數每一次建構、複製、搬移
#include <iostream>
#include <memory>
#include <string>
#include <vector>

struct Resource {
    std::string name;
    static inline int ctor = 0, copy = 0, move = 0;
    Resource(const std::string& n) : name(n) { ++ctor; }
    Resource(const Resource& o) : name(o.name) { ++copy; }
#ifndef NO_MOVE                                   // -DNO_MOVE：只有複製建構子（像 C++03 的類別）
    Resource(Resource&& o) noexcept : name(std::move(o.name)) { ++move; }
#endif
    static void report(const char* tag) {
        std::cout << tag << "：建構 " << ctor << "、複製 " << copy << "、搬移 " << move << '\n';
        ctor = copy = move = 0;
    }
};

int main() {
    {
        std::vector<Resource> r;
        r.reserve(2);                                 // 先排除「擴容」造成的搬移
        r.push_back(Resource("resource 1"));          // 原書 Listing 3.12
        r.push_back(Resource("resource 2"));
        Resource::report("push_back(Resource(...)) ×2");
    }
    {
        std::vector<Resource> r;
        r.reserve(2);
        r.emplace_back("resource 1");                 // 原書 Listing 3.13
        r.emplace_back("resource 2");
        Resource::report("emplace_back(\"...\")     ×2");
    }
    {
        std::vector<Resource> r;
        r.reserve(2);
        Resource a("resource 1");
        r.push_back(a);                               // 具名物件：只能複製
        r.emplace_back(a);                            // emplace 也一樣是複製
        Resource::report("push_back(a) + emplace_back(a)");
    }
    {
        std::vector<Resource> r;                      // 沒 reserve
        for (int i = 0; i < 5; ++i) r.emplace_back("r");
        Resource::report("emplace_back ×5，沒有 reserve");
    }
    // 陷阱：emplace_back 會呼叫 explicit 建構子
    std::vector<std::vector<int>> vv;
    vv.emplace_back(1000000);                         // 一百萬個 0 的 vector，編譯器不吭聲
#ifdef PUSH_EXPLICIT
    vv.push_back(1000000);                            // 編不過：explicit 建構子不做隱含轉換
#endif
    std::cout << "vv.emplace_back(1000000) -> vv[0].size()=" << vv[0].size() << '\n';
}
