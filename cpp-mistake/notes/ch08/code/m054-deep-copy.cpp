// 正確示範（對應原書 Ch8 §8.5 Mistake 54 Listing 8.9、8.10 與現代 C++ Rule of 5 / copy-and-swap）
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

// === 1. 對應 Listing 8.9（加上呼叫追蹤，並額外示範真正呼叫 operator= 的寫法）===
class InputReader {
private:
    std::string* filenames;
    int count;
public:
    InputReader() : filenames(new std::string[5]), count(0) {
        std::cout << "[default ctor] 新建物件\n";
    }
    ~InputReader() { delete[] filenames; }

    // 複製建構子：目標物件尚未初始化，必須配置全新陣列再複製元素
    InputReader(const InputReader& r)
        : filenames(new std::string[5]), count(r.count) {
        std::cout << "[copy ctor] 配置新陣列並深層複製\n";
        for (int i = 0; i < r.count; ++i)
            filenames[i] = r.filenames[i];
    }

    // 複製指定運算子：目標物件已初始化，已有獨立陣列；加入自我指定保護
    InputReader& operator=(const InputReader& r) {
        std::cout << "[copy assign operator=] 覆寫既有物件內容\n";
        if (this == &r)
            return *this;
        for (int i = 0; i < r.count; ++i)
            filenames[i] = r.filenames[i];
        count = r.count;
        return *this;
    }

    // C++11 移動建構子（加上 noexcept 讓標準容器擴容可安心使用移動）
    InputReader(InputReader&& r) noexcept
        : filenames(r.filenames), count(r.count) {
        std::cout << "[move ctor] 轉移資源所有權\n";
        r.filenames = nullptr;
        r.count = 0;
    }

    // C++11 移動指定運算子
    InputReader& operator=(InputReader&& r) noexcept {
        std::cout << "[move assign operator=] 釋放舊資源並接管新資源\n";
        if (this != &r) {
            delete[] filenames;
            filenames = r.filenames;
            count = r.count;
            r.filenames = nullptr;
            r.count = 0;
        }
        return *this;
    }

    void addFileName(const std::string& n) {
        if (count == 5)
            throw std::runtime_error("too many files specified");
        filenames[count++] = n;
    }
    int getCount() const { return count; }
    const std::string& operator[](int index) const { return filenames[index]; }
};

// === 2. 對應 Listing 8.10 改良版：可變容量 + copy-and-swap（同時滿足自我指定與強例外安全）===
class ResizableInputReader {
private:
    std::string* filenames;
    int capacity;
    int count;
public:
    explicit ResizableInputReader(int cap = 5)
        : filenames(new std::string[cap]), capacity(cap), count(0) {}
    ~ResizableInputReader() { delete[] filenames; }

    ResizableInputReader(const ResizableInputReader& r)
        : filenames(new std::string[r.capacity]), capacity(r.capacity), count(r.count) {
        for (int i = 0; i < r.count; ++i)
            filenames[i] = r.filenames[i];
    }

    // copy-and-swap：先以值複製產生暫時副本（若 new 拋例外，原物件不受損），再交換指標
    ResizableInputReader& operator=(ResizableInputReader other) noexcept {
        swap(*this, other);
        return *this;
    }

    friend void swap(ResizableInputReader& a, ResizableInputReader& b) noexcept {
        using std::swap;
        swap(a.filenames, b.filenames);
        swap(a.capacity, b.capacity);
        swap(a.count, b.count);
    }

    void addFileName(const std::string& n) {
        if (count == capacity)
            throw std::runtime_error("too many files specified");
        filenames[count++] = n;
    }
    int getCount() const { return count; }
    int getCapacity() const { return capacity; }
    const std::string& operator[](int index) const { return filenames[index]; }
};

int main() {
    std::cout << "=== 1. 驗證複製建構子與 operator= 的真實呼叫時機 ===\n";
    InputReader ir1;
    ir1.addFileName("statistics.txt");

    InputReader ir2(ir1);     // 呼叫 copy ctor
    ir2.addFileName("numbers.txt");

    InputReader ir3 = ir2;    // 注意：呼叫的是 copy ctor，而非 operator=！
    ir3.addFileName("categories.txt");
    ir1.addFileName("questions.txt");

    InputReader ir4;          // 先預設建構出已初始化的物件
    ir4 = ir3;                // 這一行才真正呼叫 copy assignment operator=！
    ir4 = ir4;                // 自我指定測試

    InputReader ir5(std::move(ir4)); // 移動建構子測試

    auto printReader = [](const char* label, const InputReader& r) {
        std::cout << label << " (" << r.getCount() << "):";
        for (int i = 0; i < r.getCount(); ++i)
            std::cout << ' ' << r[i];
        std::cout << '\n';
    };
    printReader("ir1", ir1);
    printReader("ir2", ir2);
    printReader("ir3", ir3);
    printReader("ir5 (moved from ir4)", ir5);

    std::cout << "=== 2. 可變容量 + copy-and-swap 測試 ===\n";
    ResizableInputReader small(2);
    small.addFileName("a.txt");
    ResizableInputReader large(10);
    large.addFileName("x.txt");
    large.addFileName("y.txt");
    large.addFileName("z.txt");

    small = large; // 容量由 2 安全擴張為 10
    std::cout << "small capacity=" << small.getCapacity()
              << ", count=" << small.getCount()
              << ", last=" << small[2] << '\n';
    return 0;
}
