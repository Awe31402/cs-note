// 正確寫法：以 helper function 封裝遞迴細節，並修正原書二分搜尋的演算法缺陷
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <vector>

namespace detail {
// 內部遞迴實作：放進 detail 命名空間，不直接暴露給呼叫端
// 修正 1：補上 start > end 終止條件（找不到回傳 false，亦安全處理空向量）
// 修正 2：縮小範圍為 mid + 1 / mid - 1，維持真正 O(log n) 複雜度
bool bin_search_impl(const std::vector<int>& values, int key,
                     std::ptrdiff_t start, std::ptrdiff_t end, int& calls) {
    if (start > end)
        return false;

    ++calls;
    std::ptrdiff_t mid = start + (end - start) / 2;
    if (values[static_cast<std::size_t>(mid)] == key)
        return true;
    if (values[static_cast<std::size_t>(mid)] < key)
        return bin_search_impl(values, key, mid + 1, end, calls);
    return bin_search_impl(values, key, start, mid - 1, calls);
}
} // namespace detail

// 對外 helper 函式：呼叫端只需傳入「容器」與「目標值」兩個必要參數
bool bin_search(const std::vector<int>& values, int key, int* out_calls = nullptr) {
    int calls = 0;
    // 用 std::ssize（C++20）或有號型別避免空容器 size()-1 發生無號下溢
    const auto last = static_cast<std::ptrdiff_t>(values.size()) - 1;
    bool found = detail::bin_search_impl(values, key, 0, last, calls);
    if (out_calls)
        *out_calls = calls;
    return found;
}

int main() {
    std::vector<int> values;
    for (int i = 0; i < 100; ++i)
        values.push_back(i);

    int calls = 0;
    // 呼叫端完全不必知道起始/結束索引，也不必擔心容器大小變動
    bool r1 = bin_search(values, 55, &calls);
    std::cout << "find 55  (n=100): " << std::boolalpha << r1
              << " (calls = " << calls << ")\n";

    bool r2 = bin_search(values, 105, &calls);
    std::cout << "find 105 (n=100): " << r2
              << " (calls = " << calls << ")\n";

    std::vector<int> empty_vec;
    bool r3 = bin_search(empty_vec, 42, &calls);
    std::cout << "find 42  (empty): " << r3
              << " (calls = " << calls << ")\n";

    // 實務上更可直接以標準演算法取代自寫遞迴，對外介面完全不變
    bool r4 = std::binary_search(values.begin(), values.end(), 55);
    std::cout << "std::binary_search 55: " << r4 << '\n';
    return 0;
}
