// 正確寫法：對照原書 Listing 6.6（含驗證原書遺漏 delete val 的小坑）與 Modern C++ RAII 解法
#include <cstring>
#include <iostream>
#include <memory>
#include <string>

struct Buffer {
    char* str;
    explicit Buffer(int size) : str(new char[size + 1]) { str[0] = '\0'; }
    ~Buffer() { delete[] str; }

    // 遵循 Rule of Three/Five：禁止淺複製（避免 double-free）
    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
};

int main(int argc, char* argv[]) {
    bool run_book_leak = (argc > 1 && std::string(argv[1]) == "--listing6-6");

    if (run_book_leak) {
        // 忠實重現原書 Listing 6.6：雖然改成 new/delete，但原書仍忘了 delete val;
        double* val = new double(3.14);
        std::cout << "val addr=" << val << ", *val=" << *val << '\n';
        Buffer* buf = new Buffer(25);
        std::cout << "buf=\"" << buf->str << "\", size " << std::strlen(buf->str) << '\n';
        delete buf;
        // ⚠ 原書 Listing 6.6 漏了 delete val; -> LeakSanitizer 會回報 8 bytes 洩漏
        return 0;
    }

    std::cout << "=== 1. 修正原書 Listing 6.6（成對 new/delete，補上 delete val） ===\n";
    {
        // double* bad = new int; // 編譯期即擋下：型別安全保證
        double* val = new double(3.14);
        std::cout << "*val=" << *val << '\n';
        Buffer* buf = new Buffer(25);
        std::cout << "buf=\"" << buf->str << "\", size " << std::strlen(buf->str) << '\n';
        delete buf;
        delete val; // 成對釋放，避免洩漏
    }

    std::cout << "\n=== 2. Modern C++：std::unique_ptr + std::string（RAII 自動釋放） ===\n";
    {
        auto val = std::make_unique<double>(3.14);
        auto buf = std::make_unique<Buffer>(25);
        std::string text; // 多數情況連手寫 Buffer 都不需要，直接用 std::string（Rule of Zero）
        std::cout << "*val=" << *val
                  << ", buf size=" << std::strlen(buf->str)
                  << ", text size=" << text.size() << '\n';
    } // 離開作用域自動依序釋放 text、buf（呼叫 ~Buffer()）、val，零洩漏
    return 0;
}
