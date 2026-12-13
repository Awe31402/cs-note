// ⚠ 錯誤示範（節錄自原書 Listing 12.1，補上 #include <iostream>）
// 整數除以零（包含 % 取餘數）屬於未定義行為，在 Linux x86_64 會觸發 SIGFPE 而非 C++ 例外
#include <iostream>

bool divides(int b, int a) {
    // 若 b == 0，CPU 執行除法指令時觸發硬體錯誤 -> 作業系統送出 SIGFPE
    return a % b == 0;
}

int main() {
    int x = 0;
    int y = 42;
    try {
        if (divides(x, y))
            std::cout << x << " divides " << y << '\n';
    } catch (...) {
        // ⚠ 這裡完全抓不到 SIGFPE，因為訊號不是 C++ 例外
        std::cout << "probably divide by zero issue\n";
    }
    return 0;
}
