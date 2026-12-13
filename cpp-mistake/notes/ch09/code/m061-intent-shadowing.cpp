// 示範「意圖遮蔽（shadowing of intent）」：改編自原書 Listing 9.2
// 補齊排序、二分搜尋與陣列配置函式以便實測；透過編譯旗標 -DFIX_BUG 切換錯誤／修正版
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>

constexpr int SIZE = 1000;

int* createArray(int size) {
    int* arr = new int[size];
    for (int i = 0; i < size; ++i)
        arr[i] = std::rand() % (size * 2);
    return arr;
}

void selection_sort(int* arr, int size) {
    for (int i = 0; i < size - 1; ++i) {
        int minIdx = i;
        for (int j = i + 1; j < size; ++j) {
            if (arr[j] < arr[minIdx])
                minIdx = j;
        }
        std::swap(arr[i], arr[minIdx]);
    }
}

bool binary_search(const int* arr, int target, int size) {
    int low = 0, high = size - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (arr[mid] == target)
            return true;
        if (arr[mid] < target)
            low = mid + 1;
        else
            high = mid - 1;
    }
    return false;
}

class Analyzer {
protected:
    static int* cloneValues(const int* a, int size) {
        int* arr = new int[size];
        for (int i = 0; i < size; ++i)
            arr[i] = a[i];
        return arr;
    }
    int* array;
    int size;
public:
    Analyzer(int* values, int sz) : array(values), size(sz) {}
    virtual std::string analyze() = 0;
    virtual ~Analyzer() { delete[] array; }
};

class SearchAnalyzer : public Analyzer {
public:
    SearchAnalyzer(int* values, int sz)
        : Analyzer(cloneValues(values, sz), sz) {
#ifdef FIX_BUG
        // 正確：排序的是複製出來並存進成員 array 的那份陣列
        selection_sort(array, size);
#else
        // ⚠ 錯誤：不小心排序了外部傳入的 values，成員 array 仍是亂序！
        selection_sort(values, size);
#endif
    }

    std::string analyze() override {
        int count = 0;
        for (int i = 0; i < 100; ++i) {
            // 對 array 做二分搜尋（錯誤版中 array 根本沒排序，幾乎找不到）
            if (binary_search(array, std::rand() % (SIZE * 2), size))
                ++count;
        }
        std::stringstream ss;
        ss << "There were " << count << " random values found.";
        return ss.str();
    }
};

int main() {
    // 固定亂數種子，讓錯誤版與修正版跑在同一組資料上方便對照
    std::srand(42);
    int* numbers = createArray(SIZE);
    SearchAnalyzer searcher(numbers, SIZE);
    std::cout << searcher.analyze() << '\n';
    // 釋放主程式配置的原始陣列（原書 Listing 9.2 漏掉這行）
    delete[] numbers;
    return 0;
}
