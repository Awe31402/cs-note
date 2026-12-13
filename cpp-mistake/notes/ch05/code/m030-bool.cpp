// Mistake 30：用整數當布林
// -DBOOK511 : 原書 Listing 5.11（++ 一個 bool）
// -DBADBYTE : 用 memcpy 塞 2 到 bool 的位元組裡（真正的 UB）
#include <cctype>
#include <cstring>
#include <iostream>

const int TRUE = 1;
const int FALSE = 0;

int main() {
    // 1. 整數「真」不只 1：isalpha 回傳非 0，不一定是 1
    volatile char ch = 'a';
    int r = std::isalpha(ch);
    std::cout << "isalpha('a') = " << r << '\n';
    std::cout << "isalpha('a') == TRUE ? " << (r == TRUE ? "是" : "否") << '\n';
    std::cout << "if (isalpha('a'))    ? " << (r ? "是" : "否") << '\n';

    // 2. bool 收到 42：轉成 true（值是 1），完全合法
    bool truth = false;
    truth = 42;
    std::cout << "bool truth = 42 → " << truth << '\n';
    std::cout << "sizeof(bool) = " << sizeof(bool) << '\n';

    // 3. bool 跟 bool 比，一定只有兩種值
    bool d = std::isalpha(ch);
    std::cout << "bool d = isalpha('a') → " << d << ", d == true ? " << (d == true) << '\n';

#ifdef BOOK511
    ++truth;
#endif

#ifdef BADBYTE
    bool bad;
    unsigned char two = 2;
    std::memcpy(&bad, &two, 1);       // bool 的位元組變成 2：UB
    std::cout << "bad = " << bad << ", !bad = " << !bad
              << ", bad == true ? " << (bad == true) << '\n';
#endif
    return 0;
}
