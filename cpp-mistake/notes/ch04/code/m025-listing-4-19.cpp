// 原書 Listing 4.19 原樣（加上 include）
#include <iostream>
#include <regex>
#include <string>
bool isValidEmail(const std::string& e) {
    std::regex pattern(
        R"([a-zA-Z0-9._%+-][CA}+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,})";
    return std::regex_search(e, pattern);
}
int main() {
    std::cout << isValidEmail("prof@nu.edu") << '\n';
    return 0;
}
