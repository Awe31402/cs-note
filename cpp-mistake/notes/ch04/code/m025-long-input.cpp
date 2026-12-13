// libstdc++ 的 std::regex 用遞迴回溯：輸入很長時可能把堆疊用光
#include <cstdlib>
#include <iostream>
#include <regex>
#include <string>
int main(int argc, char** argv) {
    std::size_t n = argc > 1 ? std::strtoul(argv[1], nullptr, 10) : 1000;
    std::string e(n, 'a');
    e += "@x.com";
    const std::regex pattern(R"([a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,})");
    std::cout << "username " << n << " 個字元：match=" << std::regex_match(e, pattern) << std::endl;
}
