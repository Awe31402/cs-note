// ⚠ 錯誤示範：示範原書筆誤 std:cout（-Wunused-label）以及進階旗標才抓得到的警告
#include <iostream>
using namespace std;

int main() {
    int total = 100;
    {
        // -Wshadow：內層區域變數遮蔽外層同名變數
        int total = 42;
        cout << "inner total = " << total << '\n';
    }

    // -Wconversion：double 隱式轉為 int 遺失小數部分
    double ratio = 3.75;
    int truncated = ratio;
    cout << "truncated = " << truncated << ", outer total = " << total << '\n';

    // -Wpedantic：C99 變長陣列（VLA）非 ISO C++ 標準，GCC 預設擴充放行
    int n = 3;
    int vla[n];
    vla[0] = 7;
    cout << "vla[0] = " << vla[0] << '\n';

    // ⚠ 單冒號筆誤：搭配 using namespace std; 時竟可合法編譯！
    // 編譯器會把 std: 當作 goto 標籤，僅在 -Wall 下發出 [-Wunused-label] 警告
    std:cout << "hello from label trap\n";
    return 0;
}
