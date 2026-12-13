// ⚠ 錯誤示範：對應原書 Ch10 §10.7 Mistake 79（Listing 10.13）
// 示範 new[] 搭配單一物件 delete（未定義行為），並可選擇測試具非平凡解構子的類別
#include <cstring>
#include <iostream>
#include <string>

struct ScoreItem {
    int id;
    std::string label;
    ScoreItem() : id(0), label("item") {
        std::cout << "  ScoreItem() @" << this << '\n';
    }
    ~ScoreItem() {
        std::cout << "  ~ScoreItem() @" << this << " (" << label << ")\n";
    }
};

void test_double_mismatch() {
    std::cout << "=== 測試 1：Listing 10.13（new double[3] 誤配 delete）===\n";
    const int count = 3;
    const double input[count] = {85.0, 92.5, 78.0};

    // 以陣列形式配置動態記憶體
    double* scores = new double[count];
    for (int i = 0; i < count; ++i) {
        scores[i] = input[i];
    }

    double sum = 0.0;
    for (int i = 0; i < count; ++i) {
        sum += scores[i];
    }

    // ⚠ 錯誤：以非陣列形式 delete 釋放 new[] 配置的記憶體 -> 未定義行為（UB）
    delete scores;

    if (count > 0) {
        std::cout << "Average score is " << sum / count << '\n';
    } else {
        std::cout << "No items to average\n";
    }
}

void test_nontrivial_mismatch() {
    std::cout << "=== 測試 2：具解構子類別（new ScoreItem[3] 誤配 delete）===\n";
    // Itanium ABI 會在回傳指標前額外配置 8 bytes array cookie 記錄元素個數 3
    ScoreItem* items = new ScoreItem[3];
    items[0].label = "quiz1";
    items[1].label = "quiz2";
    items[2].label = "quiz3";

    // ⚠ 錯誤：只呼叫 items[0].~ScoreItem()，且將偏移 +8 的指標交給 operator delete！
    delete items;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::strcmp(argv[1], "class") == 0) {
        test_nontrivial_mismatch();
    } else {
        test_double_mismatch();
    }
    return 0;
}
