// 11.1 示範：純函式（pure function）與純副作用函式（side-effect-only function）分離
// 對應原書 Ch11 §11.1 Design considerations

#include <iostream>
#include <vector>

// ⚠ 反面示範：把計算邏輯、全域狀態與 I/O 副作用混在同一個函式裡
int g_totalProcessed = 0;

void badAnalyzeAndPrint(const std::vector<int>& values) {
    if (values.empty()) {
        std::cout << "[bad] no data\n";
        return;
    }
    int sum = 0;
    int maxVal = values[0];
    for (int v : values) {
        sum += v;
        if (v > maxVal) {
            maxVal = v;
        }
    }
    g_totalProcessed += static_cast<int>(values.size()); // 隱性修改全域狀態
    std::cout << "[bad] count=" << values.size()
              << ", sum=" << sum
              << ", max=" << maxVal
              << " (global processed=" << g_totalProcessed << ")\n";
}

// 正面示範：用結構體回傳多個計算結果，隔離輸入與輸出
struct Stats {
    std::size_t count;
    int sum;
    int maxVal;
};

// 純函式（pure function）：只依賴參數、不讀寫外部狀態、不做 I/O
Stats computeStats(const std::vector<int>& values) {
    Stats result{values.size(), 0, values.empty() ? 0 : values[0]};
    for (int v : values) {
        result.sum += v;
        if (v > result.maxVal) {
            result.maxVal = v;
        }
    }
    return result;
}

// 純副作用函式（side-effect-only）：不做計算、邏輯極簡，只負責輸出
void printStats(std::ostream& os, const Stats& s) {
    if (s.count == 0) {
        os << "[good] no data\n";
        return;
    }
    os << "[good] count=" << s.count
       << ", sum=" << s.sum
       << ", max=" << s.maxVal << '\n';
}

int main() {
    const std::vector<int> scores{12, 35, 28, 40};

    std::cout << "=== 1. 混合計算與副作用（難以重用與測試）===\n";
    badAnalyzeAndPrint(scores);

    std::cout << "=== 2. 分離純函式與副作用函式（易命名、易測試、可重用）===\n";
    const Stats s = computeStats(scores); // 引數（argument）scores 綁定至參數（parameter）values
    printStats(std::cout, s);

    return 0;
}
