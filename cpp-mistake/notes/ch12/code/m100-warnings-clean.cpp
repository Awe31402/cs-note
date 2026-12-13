// 正確寫法：對照原書 Listing 12.20（通過最嚴格編譯警告旗標且零警告）
#include <iostream>

int compute(const int* x, int y) {
    if (x == nullptr)
        return 0;
    if (*x > 0)
        return *x + y;
    return *x;
}

int main() {
    int n = 42;
    int* x = &n;
    int res = compute(x, 0);
    std::cout << res << " hello, world\n";
    return 0;
}
