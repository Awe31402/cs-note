// Mistake 34：exit、例外、return 各會跑哪些解構子
// -DMODE_EXIT      : 原書 Listing 5.20（exit(-1)）
// -DMODE_RETHROW   : 原書 Listing 5.21（catch (...) { throw; }）
// -DMODE_UNCAUGHT  : 丟例外但完全沒有 try
// -DMODE_RETURN    : 筆者建議：catch 之後 return 錯誤碼
// -DMODE_QUICK     : std::quick_exit
// -DMODE_ABORT     : std::abort
#include <cstdlib>
#include <iostream>
#include <string>

struct Noisy {
    std::string name;
    explicit Noisy(std::string n) : name(std::move(n)) {}
    ~Noisy() { std::cerr << "  ~" << name << '\n'; }
};

Noisy g("全域物件");

struct TerminatedEmployee {
    std::string message;
};

void process() {
    Noisy c("Connection（區域）");
#if defined(MODE_EXIT)
    std::exit(-1);
#elif defined(MODE_QUICK)
    std::quick_exit(2);
#elif defined(MODE_ABORT)
    std::abort();
#else
    throw TerminatedEmployee{"Employee was terminated"};
#endif
}

int main() {
    std::atexit([] { std::cerr << "  atexit 處理函式\n"; });
    std::at_quick_exit([] { std::cerr << "  at_quick_exit 處理函式\n"; });
    static Noisy s("main 裡的 static");
    std::cout << "stdout 還沒 flush 的一行";   // 故意不換行
#if defined(MODE_RETHROW)
    try {
        process();
    } catch (...) {
        throw;
    }
#elif defined(MODE_RETURN)
    try {
        process();
    } catch (const TerminatedEmployee& e) {
        std::cerr << "\n  錯誤：" << e.message << '\n';
        return 1;
    }
#else
    process();
#endif
    return 0;
}
