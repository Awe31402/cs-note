// 0、NULL、nullptr 遇到多載和樣板時的差別
#include <cstddef>
#include <cstdio>
#include <memory>

void f(int)   { std::puts("  -> f(int)"); }
void f(char*) { std::puts("  -> f(char*)"); }

struct Widget { explicit Widget(int*) {} };

int main() {
    std::puts("f(0):");       f(0);
#ifdef USE_NULL
    std::puts("f(NULL):");    f(NULL);   // NULL 在 GCC 是 __null：跟 int、char* 都一樣好，編譯器選不出來
#endif
    std::puts("f(nullptr):"); f(nullptr);

    std::printf("sizeof(nullptr)=%zu，型別是 std::nullptr_t\n", sizeof(nullptr));

#ifdef FORWARD
    // 經過樣板轉手之後，0 只剩下「int」，不再能當空指標
    auto w1 = std::make_unique<Widget>(0);
#endif
    auto w2 = std::make_unique<Widget>(nullptr);   // nullptr 轉手後還是空指標
    (void)w2;
}
