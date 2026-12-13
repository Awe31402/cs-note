// ⚠ 錯誤示範（改寫自原書 Listing 11.11，補上標頭檔並印出實際比對的元素對）
#include <iostream>
#include <vector>

bool isIncreasing(int a, int b) {
    std::cout << "  compare(" << a << ", " << b << ") -> "
              << (a <= b ? "true" : "false") << '\n';
    return a <= b;
}

void run_test(const char* title, const std::vector<int>& values) {
    std::cout << "=== " << title << " ===\n";
    int loc = 0;
    int last = static_cast<int>(values.size()) - 1;
    while (loc < last) {
        // ⚠ 依賴引數求值順序：C++14 前是 UB（unsequenced），C++17 起為未指定順序（indeterminately sequenced）
        if (!isIncreasing(values[loc], values[++loc]))
            break;
    }
    if (loc == last)
        std::cout << "result: success\n\n";
    else
        std::cout << "result: failure\n\n";
}

int main() {
    // 1. 原書 Listing 11.11 的輸入：{1, 2, 3, 4, 5}（原書為 1..10，此處精簡前 5 筆方便閱讀）
    run_test("Listing 11.11 遞增序列 {1, 2, 3, 4, 5}", {1, 2, 3, 4, 5});

    // 2. 遞減序列：{5, 4, 3, 2, 1}——更能一舉暴露右到左求值的致命錯誤！
    run_test("遞減序列 {5, 4, 3, 2, 1}", {5, 4, 3, 2, 1});
    return 0;
}
