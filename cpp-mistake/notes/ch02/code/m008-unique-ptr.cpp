// 原書 Listing 2.16 的寫法，加上：大小、移動後來源變空、複製編不過
#include <cstdio>
#include <memory>

struct Buffer {
private:
    std::unique_ptr<int[]> data;     // 陣列版：解構時自動 delete[]
public:
    Buffer() : data(std::make_unique<int[]>(10)) {}
    // 不用寫解構子
};

int main() {
    std::printf("sizeof(Buffer*)=%zu  sizeof(unique_ptr<Buffer>)=%zu\n",
                sizeof(Buffer*), sizeof(std::unique_ptr<Buffer>));
    auto b1 = std::make_unique<Buffer>();
    std::printf("move 前：b1=%p\n", (void*)b1.get());
    auto b2 = std::move(b1);         // 轉移所有權
    std::printf("move 後：b1=%p  b2=%p\n", (void*)b1.get(), (void*)b2.get());
#ifdef COPY
    auto b3 = b2;                    // 複製：編譯錯誤
    b1 = b2;                         // 指定：一樣是編譯錯誤
#endif
}   // b2 離開範圍，Buffer 和裡面的陣列自動釋放，各一次
