// 手寫比對（原書 Listing 4.18）vs 正規表示式（Listing 4.19 修正版）：同一組測資
#include <chrono>
#include <iomanip>
#include <iostream>
#include <regex>
#include <string>

bool handwritten(const std::string& e) {                  // Listing 4.18
    size_t pos_at = e.find('@');
    if (pos_at == std::string::npos) return false;
    if (pos_at == 0) return false;
    size_t pos_period = e.find('.', pos_at);
    if (pos_period == std::string::npos) return false;
    if (pos_at + 1 >= pos_period) return false;
    if (pos_period == e.length() - 1) return false;
    return true;
}

// 修正原書的 [CA}+ → ]+ 和少掉的 )
const std::regex pattern(R"([a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,})");
bool re_search(const std::string& e) { return std::regex_search(e, pattern); }   // 原書用的
bool re_match(const std::string& e) { return std::regex_match(e, pattern); }     // 筆者：整串都要符合

int main() {
    const char* tests[] = {
        "prof@nu.edu", "a@b.c", "a@b.cd", "prof@nu.edu.tw",
        "a b@c.com", "a@b@c.com", "a@b.c.", "a@b..com",
        "hi prof@nu.edu !!", "<script>@x.com", "a@b.com\n",
    };
    std::cout << std::left << std::setw(22) << "輸入" << "手寫  search  match\n";
    for (std::string t : tests) {
        std::string shown = t;
        if (!shown.empty() && shown.back() == '\n') shown = shown.substr(0, shown.size() - 1) + "\\n";
        std::cout << std::setw(22) << ('"' + shown + '"') << handwritten(t) << "     " << re_search(t) << "       " << re_match(t) << '\n';
    }

    // regex 可以順便拆出各部分
    std::smatch m;
    std::string addr = "prof@nu.edu";
    if (std::regex_match(addr, m, std::regex(R"(([^@]+)@(.+)\.([a-zA-Z]{2,}))")))
        std::cout << "user=" << m[1] << " domain=" << m[2] << " tld=" << m[3] << '\n';

    // 速度：每次呼叫都重新建 regex vs 建一次
    auto t0 = std::chrono::steady_clock::now();
    int n1 = 0;
    for (int i = 0; i < 20000; ++i) n1 += std::regex_match(addr, std::regex(R"([a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,})"));
    auto t1 = std::chrono::steady_clock::now();
    int n2 = 0;
    for (int i = 0; i < 20000; ++i) n2 += re_match(addr);
    auto t2 = std::chrono::steady_clock::now();
    int n3 = 0;
    for (int i = 0; i < 20000; ++i) n3 += handwritten(addr);
    auto t3 = std::chrono::steady_clock::now();
    using us = std::chrono::microseconds;
    std::cout << "20000 次：每次建 regex " << std::chrono::duration_cast<us>(t1 - t0).count() / 1000 << " ms，建一次 "
              << std::chrono::duration_cast<us>(t2 - t1).count() / 1000 << " ms，手寫 "
              << std::chrono::duration_cast<us>(t3 - t2).count() << " µs（" << n1 + n2 + n3 << "）\n";
}
