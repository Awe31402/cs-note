// ⚠ 錯誤示範：集中實測 malloc/free 在 C++ 中的五種典型缺陷
// 編譯（建議開 ASan/UBSan）：
//   g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m038-malloc-bugs.cpp -o /tmp/m038-bad
// 用法：/tmp/m038-bad <skip-ctor|size-overflow|string-crash|new-free-mismatch|malloc-delete-mismatch>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

struct Tracked {
    inline static int ctors = 0;
    inline static int dtors = 0;
    int id;
    Tracked() : id(42) { ++ctors; }
    ~Tracked() { ++dtors; }
};

struct Record {
    std::string name;
};

// 對照原書 Listing 6.5：建構子用 new char[]，解構子卻誤用 free()
struct BadBuffer {
    char* str;
    explicit BadBuffer(int size) : str(new char[size + 1]) { str[0] = '\0'; }
    ~BadBuffer() { std::free(str); } // ⚠ 混用 new[] 與 free -> 未定義行為
};

int main(int argc, char* argv[]) {
    std::string mode = (argc > 1) ? argv[1] : "skip-ctor";

    if (mode == "skip-ctor") {
        // 1. malloc/free 完全不呼叫建構子與解構子
        Tracked* p = static_cast<Tracked*>(std::malloc(sizeof(Tracked)));
        std::cout << "[malloc/free] ctors=" << Tracked::ctors
                  << ", dtors=" << Tracked::dtors << '\n';
        std::free(p);
        std::cout << "[after free]  ctors=" << Tracked::ctors
                  << ", dtors=" << Tracked::dtors << '\n';

        Tracked* q = new Tracked();
        std::cout << "[new]         ctors=" << Tracked::ctors
                  << ", dtors=" << Tracked::dtors << ", id=" << q->id << '\n';
        delete q;
        std::cout << "[after delete]ctors=" << Tracked::ctors
                  << ", dtors=" << Tracked::dtors << '\n';
        return 0;
    }

    if (mode == "size-overflow") {
        // 2. 對照 Listing 6.5 錯誤一：幫 double* 只配置 sizeof(int)（4 bytes）
        double* val = static_cast<double*>(std::malloc(sizeof(int)));
        *val = 3.14159; // ⚠ 寫入 8 bytes 到 4 bytes 空間 -> heap-buffer-overflow
        std::cout << *val << '\n';
        std::free(val);
        return 0;
    }

    if (mode == "string-crash") {
        // 3. malloc 配置含 std::string 的物件：string 建構子未執行，內部指標全是垃圾值
        Record* r = static_cast<Record*>(std::malloc(sizeof(Record)));
        // ⚠ 對未建構的 std::string 賦值（且故意超過 SSO 長度強制走 heap 路徑）-> SEGV / UB
        r->name = "a long string that definitely exceeds small-string optimization";
        std::cout << r->name << '\n';
        std::free(r);
        return 0;
    }

    if (mode == "new-free-mismatch") {
        // 4. 對照 Listing 6.5 錯誤五：建構子 new[] 配解構子 free()
        BadBuffer buf(16);
        std::cout << "buf allocated\n";
        return 0; // 離開作用域執行 ~BadBuffer() -> alloc-dealloc-mismatch
    }

    if (mode == "malloc-delete-mismatch") {
        // 5. malloc 配置卻用 delete 釋放 -> alloc-dealloc-mismatch
        int* p = static_cast<int*>(std::malloc(sizeof(int)));
        *p = 7;
        delete p; // ⚠ 混用 malloc 與 delete -> 未定義行為
        return 0;
    }

    std::cerr << "Unknown mode: " << mode << '\n';
    return 1;
}
