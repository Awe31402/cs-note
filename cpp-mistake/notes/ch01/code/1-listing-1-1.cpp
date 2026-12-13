// 原書 Listing 1.1（補上 #include 和 … 的部分；原書第三個 if 用了彎引號 “ ”，這裡改成 "）
#include <cstdio>
#include <cstring>

int cleanup() {
    std::puts("cleanup() 被呼叫了");
    return 0;
}

int main() {
    cleanup;

    if (!(cleanup)) {
        std::puts("if (!(cleanup)) 成立");
    }
    const char* message = "Hello, world";
    if (message == "Hello, world") {
        std::puts("message == \"Hello, world\" 成立");
    }
#ifdef FIXED
    cleanup();
    if (!cleanup()) std::puts("if (!cleanup()) 成立");
    if (std::strcmp(message, "Hello, world") == 0) std::puts("strcmp == 0 成立");
#endif
    return 0;
}
