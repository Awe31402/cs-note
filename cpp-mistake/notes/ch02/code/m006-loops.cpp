// 原書 Listing 2.11 vs 2.12，加上：差一錯誤、range-for 的複製成本
#include <cstdio>
#include <string>
#include <vector>

// Listing 2.11：索引迴圈（⚠ int 跟 size_t 比較）
template <typename T>
T sum_index(const std::vector<T>& values) {
    T sum = (T)0;
    for (int i = 0; i < values.size(); ++i)
        sum += values[i];
    return sum;
}

// Listing 2.12：range-based for
template <typename T>
T sum_range(const std::vector<T>& values) {
    T sum{};
    for (const T& value : values)
        sum += value;
    return sum;
}

// 差一錯誤：<= 多跑一圈
int sum_off_by_one(const std::vector<int>& values) {
    int sum = 0;
    for (std::size_t i = 0; i <= values.size(); ++i)
        sum += values[i];          // 最後一圈讀到 values[size()]：越界
    return sum;
}

// 計算複製次數的元素型別
struct Score {
    static inline int copies = 0;
    std::string name;
    int value;
    Score(std::string n, int v) : name(std::move(n)), value(v) {}
    Score(const Score& o) : name(o.name), value(o.value) { ++copies; }
};

int main(int argc, char**) {
    std::vector<int> values;
    for (int i = 0; i < 10; ++i)
        values.push_back(10 * i + i);
    std::printf("sum_index=%d sum_range=%d\n", sum_index(values), sum_range(values));

    std::vector<Score> scores;
    scores.reserve(1000);
    for (int i = 0; i < 1000; ++i) scores.emplace_back("student", i);

    int total = 0;
    Score::copies = 0;
    for (auto s : scores) total += s.value;            // 每圈複製一次
    std::printf("for (auto s : scores)        copies=%d\n", Score::copies);
    Score::copies = 0;
    for (const auto& s : scores) total += s.value;     // 只拿參考
    std::printf("for (const auto& s : scores) copies=%d\n", Score::copies);

    // 拿副本來改，容器不會變
    for (auto s : scores) s.value = 0;
    std::printf("用副本改完 scores[5].value=%d\n", scores[5].value);
    for (auto& s : scores) s.value = 0;
    std::printf("用參考改完 scores[5].value=%d\n", scores[5].value);

    if (argc > 1) std::printf("off by one: %d\n", sum_off_by_one(values));
    (void)total;
}
