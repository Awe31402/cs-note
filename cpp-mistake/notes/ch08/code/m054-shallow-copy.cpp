// ⚠ 錯誤示範（對應原書 Ch8 §8.5 Mistake 54 Listing 8.8，補齊標頭檔以便編譯）
// 展示未實作複製建構子／複製指定運算子時，預設淺層複製造成的資料互相覆寫與雙重釋放（double-free）
#include <iostream>
#include <stdexcept>
#include <string>

class InputReader {
private:
    std::string* filenames; // 裸指標持有動態陣列（未實作 copy ctor / copy assign）
    int count;
public:
    InputReader() : filenames(new std::string[5]), count(0) {}
    ~InputReader() { delete[] filenames; } // 三個物件解構時會對同一位址連續 delete[]！
    void addFileName(const std::string& n) {
        if (count == 5)
            throw std::runtime_error("too many files specified");
        filenames[count++] = n;
    }
    int getCount() const { return count; }
    const std::string& operator[](int index) const {
        return filenames[index];
    }
};

int main() {
    InputReader ir1;
    ir1.addFileName("statistics.txt");
    InputReader ir2(ir1);    // 呼叫編譯器預設複製建構子（淺層複製 filenames 指標）
    ir2.addFileName("numbers.txt");
    InputReader ir3 = ir2;   // 注意：這是 copy-initialization，呼叫的同樣是複製建構子！
    ir3.addFileName("categories.txt");
    ir1.addFileName("questions.txt"); // 寫入共用陣列的索引 [1]，直接覆蓋 numbers.txt！

    std::cout << "--- ir1 ---\n";
    for (int i = 0; i < ir1.getCount(); ++i)
        std::cout << ir1[i] << '\n';
    std::cout << "--- ir2 ---\n";
    for (int i = 0; i < ir2.getCount(); ++i)
        std::cout << ir2[i] << '\n';
    std::cout << "--- ir3 ---\n";
    for (int i = 0; i < ir3.getCount(); ++i)
        std::cout << ir3[i] << '\n';
    return 0; // 離開作用域時 ir3, ir2, ir1 依序 delete[] 同一個位址 -> double-free (UB)
}
