// ⚠ 錯誤示範：重現原書 Listing 6.1（補上 <cstdio> 與 <iostream>）
// 同時展示四個 scanf/printf 陷阱：
//   1. %i 將 "042" 解讀為八進位 34，而非十進位 42
//   2. %s 寫入 "boxes\0"（6 bytes）到 char buffer[5]，造成堆疊緩衝區溢位
//   3. %d 遇到 ".3" 失敗，count 回傳 3，mice 維持未初始化
//   4. printf 的 %s 誤傳入 int mice，觸發 -Wformat 警告與執行期未定義行為（SIGSEGV）
#include <cstdio>
#include <iostream>

int main() {
    const char* str = "3.14159 042 boxes .3";
    double pi = 0.0;
    int cats = 0;
    int mice = 99; // 原書未初始化；因 ".3" 解析失敗，sscanf 不會寫入 mice，保留原值 99
    char buffer[5];

    // 一次用複雜格式字串解析四個欄位：%*c 吃掉空白、%i 吃八進位、%s 寫爆 buffer[5]
    int count = std::sscanf(str, "%lf%*c%i%s%d", &pi, &cats, buffer, &mice);
    if (count != 4)
        std::cout << "error reading value " << count + 1 << '\n';

    // 先印出 cats（已被 %i 讀成八進位 34）再執行原書有 bug 的 printf
    std::cout << "[debug] pi=" << pi << ", cats=" << cats << ", mice=" << mice << '\n';

    // ⚠ 第三個格式規格 %s 期望 const char*，卻誤傳 int mice（應為 buffer）
    std::printf("%f being eaten by %d cats in %s along with %d mice\n",
                pi, cats, mice, mice);
    return 0;
}
