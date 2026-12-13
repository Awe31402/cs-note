// ⚠ 錯誤示範（改寫自原書 Listing 12.3，加入安全護欄避免真的卡死終端機）
// 在 while 迴圈中執行 continue 會直接跳回條件判斷，跳過位於迴圈尾端的 --x
#include <iostream>

int main() {
    int x = 10;
    int iterations = 0; // 僅為示範用的安全護欄，原書 Listing 12.3 沒有此行

    while (x > 0) {
        ++iterations;
        std::cout << "[iter " << iterations << "] x = " << x;
        if (iterations > 5) {
            std::cout << " -> 偵測到無窮迴圈（x 始終卡在 " << x << "），強制中止\n";
            break;
        }
        if (x % 3 != 0) {
            std::cout << " -> 執行 continue（跳過 --x，直接回到 while 條件！）\n";
            continue; // ⚠ 跳過下方的 --x，造成無窮迴圈
        }
        std::cout << " -> " << x << " is divisible by 3\n";
        --x;
    }
    return 0;
}
