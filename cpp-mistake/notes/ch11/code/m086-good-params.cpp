// 正確寫法（含原書 Listing 11.10 的 const std::string&、C++17 std::string_view 與配置次數實測）
#include <cstdlib>
#include <iostream>
#include <new>
#include <string>
#include <string_view>

// 簡易全域 new 計數器，用來觀察不同傳參方式的堆積配置（heap allocation）次數
static int g_alloc_count = 0;

void* operator new(std::size_t size) {
    ++g_alloc_count;
    if (void* p = std::malloc(size)) {
        return p;
    }
    throw std::bad_alloc();
}

void operator delete(void* p) noexcept {
    std::free(p);
}

void operator delete(void* p, std::size_t) noexcept {
    std::free(p);
}

// 1. 原書 Listing 11.10 風格（移除不建議的回傳值 const，以免抑制移動語意）
std::string catenate_cref(const std::string& a,
                          const std::string& b,
                          const std::string& c) {
    std::string combined(a);
    // b[0] = '-'; // 編譯錯誤：const 參考禁止修改呼叫端資料
    combined += b;
    // c[0] = 'z'; // 編譯錯誤：const 參考禁止修改呼叫端資料
    combined += c;
    return combined;
}

// 2. C++17 現代寫法：std::string_view 傳值（不擁有資料、接收字串字面值零配置）
std::string catenate_sv(std::string_view a,
                        std::string_view b,
                        std::string_view c) {
    std::string combined;
    combined.reserve(a.size() + b.size() + c.size());
    combined.append(a);
    combined.append(b);
    combined.append(c);
    return combined;
}

// 只讀取長度的三個對照函式，用來純粹量測「傳參本身」的堆積配置成本
std::size_t len_by_value(std::string s) { return s.size(); }
std::size_t len_by_cref(const std::string& s) { return s.size(); }
std::size_t len_by_sv(std::string_view s) { return s.size(); }

// 額外實測：回傳 const std::string 會抑制移動賦值
const std::string make_const_str() {
    return std::string("a very long string exceeding SSO buffer threshold 123456");
}

std::string make_nonconst_str() {
    return std::string("a very long string exceeding SSO buffer threshold 123456");
}

int main() {
    std::cout << "sizeof(int)              = " << sizeof(int) << " bytes\n";
    std::cout << "sizeof(std::string*)     = " << sizeof(std::string*) << " bytes\n";
    std::cout << "sizeof(std::string_view) = " << sizeof(std::string_view) << " bytes\n";
    std::cout << "sizeof(std::string)      = " << sizeof(std::string) << " bytes\n\n";

    std::string msg1 = "Hello";
    std::string msg2 = ", ";
    std::string msg3 = "world!";
    std::cout << "[const std::string&] " << catenate_cref(msg1, msg2, msg3) << '\n';
    std::cout << "[std::string_view]   " << catenate_sv(msg1, msg2, msg3) << "\n\n";

    // 長字串（超過 libstdc++ SSO 15 bytes 門檻）測試傳參堆積配置次數
    std::string long_str = "This string is definitely longer than SSO buffer!";
    const char* long_lit = "This C-string literal is also longer than SSO buffer!";

    g_alloc_count = 0;
    auto n1 = len_by_value(long_str);
    std::cout << "len_by_value(std::string)       -> len=" << n1 << ", heap allocs=" << g_alloc_count << '\n';

    g_alloc_count = 0;
    auto n2 = len_by_cref(long_str);
    std::cout << "len_by_cref(std::string)        -> len=" << n2 << ", heap allocs=" << g_alloc_count << '\n';

    g_alloc_count = 0;
    auto n3 = len_by_sv(long_str);
    std::cout << "len_by_sv(std::string)          -> len=" << n3 << ", heap allocs=" << g_alloc_count << '\n';

    g_alloc_count = 0;
    auto n4 = len_by_cref(long_lit); // 會隱式建立暫時 std::string！
    std::cout << "len_by_cref(const char*)        -> len=" << n4 << ", heap allocs=" << g_alloc_count << '\n';

    g_alloc_count = 0;
    auto n5 = len_by_sv(long_lit);   // 零暫時物件、零堆積配置！
    std::cout << "len_by_sv(const char*)          -> len=" << n5 << ", heap allocs=" << g_alloc_count << "\n\n";

    // 驗證回傳 const std::string 賦值給既有物件時會退化成複製
    std::string target;
    g_alloc_count = 0;
    target = make_const_str();
    int allocs_const = g_alloc_count; // 1 次建構 + 1 次 copy assignment（無法 move）

    std::string target2;
    g_alloc_count = 0;
    target2 = make_nonconst_str();
    int allocs_nonconst = g_alloc_count; // 1 次建構 + 0 次額外配置（move assignment）

    std::cout << "assign from const std::string   -> heap allocs=" << allocs_const << '\n';
    std::cout << "assign from std::string         -> heap allocs=" << allocs_nonconst << '\n';
    return 0;
}
