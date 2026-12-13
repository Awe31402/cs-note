// Mistake 32：atoi vs istringstream vs stoi vs from_chars
// 用法：./x 字串...   每個字串用四種方法轉成 int，印出結果
#include <charconv>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>

std::string by_atoi(const std::string& s) {
    return std::to_string(std::atoi(s.c_str()));
}

// 原書 Listing 5.15 的做法：只看 fail()
std::string by_stream(const std::string& s) {
    std::istringstream is(s);
    int v = -1;   // 看看失敗時有沒有被改
    is >> v;
    if (is.fail()) return "fail（v=" + std::to_string(v) + "）";
    return std::to_string(v) + (is.eof() ? "" : "（後面還有字）");
}

// 原書 Listing 5.16 的 stoi：只抓 invalid_argument
std::string by_stoi(const std::string& s) {
    try {
        std::size_t pos = 0;
        int v = std::stoi(s, &pos);
        return std::to_string(v) + (pos == s.size() ? "" : "（只用了 " + std::to_string(pos) + " 字）");
    } catch (const std::invalid_argument&) {
        return "invalid_argument";
    } catch (const std::out_of_range&) {
        return "out_of_range（原書沒抓）";
    }
}

std::string by_from_chars(const std::string& s) {
    int v = -1;
    auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
    if (ec == std::errc::invalid_argument) return "invalid_argument";
    if (ec == std::errc::result_out_of_range) return "result_out_of_range";
    return std::to_string(v) + (ptr == s.data() + s.size() ? "" : "（ptr 沒到結尾）");
}

int main(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        std::string s = argv[i];
        std::cout << "\"" << s << "\"\n"
                  << "  atoi       : " << by_atoi(s) << '\n'
                  << "  stream     : " << by_stream(s) << '\n'
                  << "  stoi       : " << by_stoi(s) << '\n'
                  << "  from_chars : " << by_from_chars(s) << '\n';
    }
}
