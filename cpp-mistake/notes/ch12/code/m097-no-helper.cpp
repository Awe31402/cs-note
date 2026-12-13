// ⚠ 錯誤示範：對照原書 Listing 12.13（將遞迴實作細節 start / end 暴露給呼叫端）
// 另附實測計數，觀察原書遞迴式 start+1 / end-1 實際退化為 O(n)，且缺終止條件
#include <iostream>
#include <vector>

static int call_count = 0;

// ⚠ 原書 Listing 12.13：未隱藏 start/end，且存在兩處演算法缺陷（見筆記 §4.5）
bool bin_search_book(const std::vector<int>& values, int key, int start, int end) {
    ++call_count;
    int mid = start + (end - start) / 2;
    if (values[mid] == key)
        return true;
    else if (values[mid] < key)
        return bin_search_book(values, key, start + 1, end); // ⚠ 應為 mid + 1
    else
        return bin_search_book(values, key, start, end - 1); // ⚠ 應為 mid - 1
}

int main() {
    std::vector<int> values;
    for (int i = 0; i < 100; ++i)
        values.push_back(i);

    // 呼叫端被迫自行填入起始索引 0 與結束索引 99（容器大小一改就可能寫錯）
    call_count = 0;
    bool found = bin_search_book(values, 55, 0, 99);
    std::cout << "find 55 (0..99): " << found
              << " (recursive calls = " << call_count << ")\n";

    // 若輸入不存在的 key（如 105）或空向量，原書缺少 if (start > end) return false;
    // 會越界存取並造成無限遞迴 / 崩潰（可加 -DTEST_BOOK_BUG 搭配 ASan 驗證）
#ifdef TEST_BOOK_BUG
    std::cout << "find 105 (0..99): "
              << bin_search_book(values, 105, 0, 99) << '\n';
#endif
    return 0;
}
