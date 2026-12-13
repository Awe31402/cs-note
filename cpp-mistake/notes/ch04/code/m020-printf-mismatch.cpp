// printf 的格式和參數對不上：編譯器其實會檢查（-Wformat，含在 -Wall）
#include <cstdio>
#include <string>
int main() {
    std::string name = "Dinah";
    int age = 26;
    double gpa = 3.3;
    std::printf("%s is aged %d, gpa %.2f\n", name.c_str(), gpa, age);   // age 和 gpa 對調
#ifdef PASS_STRING
    std::printf("%s\n", name);                                          // 傳 std::string 給 %s
#endif
}
