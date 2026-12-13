// 正確寫法：比較原書 Listing 12.4、建議改寫的 for 迴圈、無 continue 的 while，以及 do-while 的 continue 跳轉目標
#include <iostream>

int main() {
    std::cout << "=== 1. 原書 Listing 12.4：while 中於 continue 前補上 --x ===\n";
    {
        int x = 10;
        while (x > 0) {
            if (x % 3 != 0) {
                --x; // 必須在 continue 之前更新迴圈控制變數
                continue;
            }
            std::cout << x << " is divisible by 3\n";
            --x;
        }
    }

    std::cout << "\n=== 2. 推薦寫法：改用 for 迴圈（continue 自動執行 --x）===\n";
    for (int x = 10; x > 0; --x) {
        if (x % 3 != 0)
            continue; // 直接跳到更新區 --x，再檢查 x > 0
        std::cout << x << " is divisible by 3\n";
    }

    std::cout << "\n=== 3. 若堅持用 while：反轉條件避免 continue 與重複更新 ===\n";
    {
        int x = 10;
        while (x > 0) {
            if (x % 3 == 0)
                std::cout << x << " is divisible by 3\n";
            --x; // 更新區只出現一次，無遺漏風險
        }
    }

    std::cout << "\n=== 4. 驗證 do-while 的 continue 跳往底端 while(cond) 而非頂端 do ===\n";
    {
        int runs = 0;
        do {
            ++runs;
            std::cout << "do-while body run #" << runs << " -> continue\n";
            continue; // 標準 [stmt.cont] 規定跳到尾端 while (false) 判斷
        } while (false);
        std::cout << "do-while exited cleanly after " << runs << " run(s)\n";
    }
    return 0;
}
