// ⚠ 實測浮點轉整數陷阱：-Wconversion 隱式截斷、大括號窄化編譯錯誤、std::round vs std::lround 與溢位 UB
#include <cmath>
#include <iostream>

int main() {
    double neg = -3.9;
    // ⚠ 隱式截斷：預設 -Wall -Wextra 不警告！加 -Wconversion 才會警告
    // 負數是「朝 0 截斷」變成 -3，而非 -4
    int implicit_trunc = neg;
    std::cout << "implicit double(-3.9) -> int: " << implicit_trunc << '\n';

    // ⚠ std::round 回傳型別是 double，直接指派給 int 仍會觸發 -Wfloat-conversion
    int from_round = std::round(neg);
    // 正確：std::lround 直接回傳 long（若範圍確定可再安全轉為 int）
    long from_lround = std::lround(neg);
    std::cout << "std::round(-3.9) -> int:      " << from_round << '\n';
    std::cout << "std::lround(-3.9) -> long:    " << from_lround << '\n';

#ifdef TEST_NARROWING
    // C++11 大括號初始化（list-initialization）會在編譯期直接擋下窄化轉換
    int braced{neg};
    std::cout << braced << '\n';
#endif

#ifdef TEST_OVERFLOW_UB
    // ⚠ 超出 int 範圍的浮點轉換屬未定義行為（UB），UBSan 會立刻回報 float-cast-overflow
    double huge = 1e20;
    int bad = static_cast<int>(huge);
    std::cout << "static_cast<int>(1e20): " << bad << '\n';
#endif
    return 0;
}
