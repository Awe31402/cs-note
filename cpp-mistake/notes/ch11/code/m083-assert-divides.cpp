// 正確示範（對應原書 Listing 11.4，補上 #include <cassert> 與 #include <iostream>）
// 同時示範：Debug 斷言中止、-DNDEBUG 編譯期移除、static_assert、以及「斷言內含副作用」的反例

#include <cassert>
#include <cstdlib>
#include <iostream>

// 編譯期斷言（C++11 static_assert）：不受 NDEBUG 影響，失敗即阻止編譯
static_assert(sizeof(int) >= 4, "int must be at least 32-bit");

// 透過定義 NDEBUG 可在正式版完全移除執行期 assert
// a 是否整除 b
bool divides(int a, int b) {
    assert(a != 0); // 前置條件（precondition）：除數必不為 0
    return b % a == 0;
}

int main(int argc, char* argv[]) {
    // 預設以 0 觸發原書 Listing 11.4 情境；傳入非零引數（如 6）可測試正常路徑
    int x = (argc > 1) ? std::atoi(argv[1]) : 0;
    int y = 42;

    // 示範原書 Recommendation #3：絕不在 assert 內放副作用
    int counter = 0;
    // ⚠ 若誤寫成 assert(++counter > 0);，在 -DNDEBUG 下 ++counter 會被整行蒸發！
    ++counter;
    assert(counter > 0);
    std::cout << "counter (safe side-effect outside assert) = " << counter << '\n';

    if (divides(x, y)) {
        std::cout << x << " divides " << y << '\n';
    } else {
        std::cout << x << " does not divide " << y << '\n';
    }

    return 0;
}
