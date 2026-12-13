// Mistake 96: 錯誤示範（對應原書 Listing 12.11）
// 補上標頭檔並修正原書筆誤 size() == 1 -> size == 1，保留多餘的 else if / else 鏈與原始型別
#include <iostream>
#include <stdexcept>
#include <vector>

double mean(const std::vector<double>& values) {
    unsigned int size = values.size();
    if (size == 0)
        throw std::invalid_argument("no values to average");
    else if (size == 1) // 註：原書 Listing 12.11 誤植為 size() == 1，無法編譯
        return values[0];
    else {
        double sum = 0.0;
        // 註：int i 與 unsigned int size 比較會觸發 -Wsign-compare
        for (int i = 0; i < size; ++i)
            sum += values[i];
        return sum / size;
    }
}

int main() {
    std::vector<double> values;
    values.push_back(3.14159);
    values.push_back(2.71828);
    std::cout << mean(values) << '\n';
    return 0;
}
