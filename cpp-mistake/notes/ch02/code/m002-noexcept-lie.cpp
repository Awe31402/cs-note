// 標了 noexcept 卻丟例外：std::terminate，而且解構子不會跑
#include <cstdio>
#include <stdexcept>

struct Guard {
    const char* name;
    ~Guard() { std::printf("  ~Guard(%s) 解構子有跑\n", name); }
};

void liar() noexcept {              // 說好不丟……
    Guard g{"liar 裡面"};
    throw std::runtime_error("騙你的");   // ……結果丟了
}

void honest() {
    Guard g{"honest 裡面"};
    throw std::runtime_error("老實丟");
}

int main(int argc, char**) {
    Guard outer{"main"};
    try {
        if (argc > 1) liar(); else honest();
    } catch (const std::exception& e) {
        std::printf("  catch 到：%s\n", e.what());
    }
    std::puts("  main 正常結束");
}
