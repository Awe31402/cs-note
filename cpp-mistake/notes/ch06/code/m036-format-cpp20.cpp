// Modern C++20 寫法：以 std::format 兼顧可讀性與型別安全
// 本機編譯（clang 14 + libc++ 14 實驗性 <format>）：
//   scripts/cxx_format.sh notes/ch06/code/m036-format-cpp20.cpp -o /tmp/m036-fmt && /tmp/m036-fmt
#include <format>
#include <iostream>
#include <string>

int main() {
    double pi = 3.14159;
    int cats = 42;
    std::string container = "boxes";
    int mice = 3;

    // 編譯期檢查型別與格式規格，不需要 %lf / %d / .c_str()
    std::cout << std::format("{:.5f} being eaten by {} cats in {} along with {} mice\n",
                             pi, cats, container, mice);

    // 支援位置索引，不必為了重複使用變數而重傳參數
    std::cout << std::format("cats={0}, mice={1}, total={2}\n",
                             cats, mice, cats + mice);

    // 順帶呼應 Mistake 20：固定兩位小數要用 {:.2f}，不可誤用置中對齊的 {:0^4}
    double gpa = 4.0;
    std::cout << std::format("正確小數 {{:.2f}} -> {:.2f}；誤用 {{:0^4}} -> {:0^4}\n",
                             gpa, gpa);
    return 0;
}
