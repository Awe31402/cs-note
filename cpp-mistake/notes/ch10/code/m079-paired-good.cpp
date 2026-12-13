// 正確寫法：對應原書 Ch10 §10.7 Mistake 79（Listing 10.14）與 Modern C++ 替代方案
#include <iostream>
#include <memory>
#include <numeric>
#include <string>
#include <vector>

struct ScoreItem {
    std::string label;
    ScoreItem() : label("item") {
        std::cout << "  ScoreItem() @" << this << '\n';
    }
    ~ScoreItem() {
        std::cout << "  ~ScoreItem() @" << this << " (" << label << ")\n";
    }
};

void test_paired_raw_array() {
    std::cout << "=== 1. 原書 Listing 10.14：成對使用 new[] 與 delete[] ===\n";
    const int count = 3;
    const double input[count] = {85.0, 92.5, 78.0};

    // 陣列形式配置
    double* scores = new double[count];
    for (int i = 0; i < count; ++i) {
        scores[i] = input[i];
    }

    double sum = 0.0;
    for (int i = 0; i < count; ++i) {
        sum += scores[i];
    }

    // 正確成對使用陣列形式 delete[]
    delete[] scores;

    std::cout << "Average score is " << sum / count << '\n';
}

void test_nontrivial_paired() {
    std::cout << "=== 2. 具解構子類別：new[] 配 delete[] 逆序完整解構 ===\n";
    ScoreItem* items = new ScoreItem[3];
    items[0].label = "quiz1";
    items[1].label = "quiz2";
    items[2].label = "quiz3";

    // 讀取 array cookie（3），逆序呼叫 items[2], items[1], items[0] 解構子再釋放整塊記憶體
    delete[] items;
}

void test_modern_cpp() {
    std::cout << "=== 3. Modern C++：優先用 std::vector，必要時用 std::unique_ptr<T[]> ===\n";
    // 首選：std::vector（自動管理大小與記憶體，完全不用手寫 new/delete）
    std::vector<double> scores = {85.0, 92.5, 78.0};
    double sum = std::accumulate(scores.begin(), scores.end(), 0.0);
    std::cout << "std::vector average is " << sum / scores.size() << '\n';

    // 若確實需要動態陣列：std::unique_ptr<double[]> 預設刪除器會自動呼叫 delete[]
    const std::size_t count = 3;
    auto buf = std::make_unique<double[]>(count);
    buf[0] = 85.0;
    buf[1] = 92.5;
    buf[2] = 78.0;
    std::cout << "std::unique_ptr<double[]> average is "
              << (buf[0] + buf[1] + buf[2]) / count << '\n';
}

int main() {
    test_paired_raw_array();
    test_nontrivial_paired();
    test_modern_cpp();
    return 0;
}
