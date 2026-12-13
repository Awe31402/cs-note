// sprintf vs stringstream vs std::format；以及原書 {:0^4} 的問題
#include <cstdio>
#include <format>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

struct Student {
    std::string name;
    int age;
    double gpa;
};

int main() {
    Student dinah{"Dinah", 26, 3.3};

    // 原書 Listing 4.5：sprintf
    char buffer[256];
    std::snprintf(buffer, sizeof buffer, "%s is a student aged %d carrying a gpa of %.2f",
                  dinah.name.c_str(), dinah.age, dinah.gpa);
    std::cout << "sprintf : " << buffer << '\n';

    // stringstream：std::fixed + setprecision 就能補零
    std::ostringstream ss;
    ss << dinah.name << " is a student aged " << dinah.age << " carrying a gpa of "
       << std::fixed << std::setprecision(2) << dinah.gpa;
    std::cout << "sstream : " << ss.str() << '\n';

    // 原書 Listing 4.7：{:0^4}（置中、用 0 填滿、寬度 4）
    // 筆者：{:.2f}（小數點後 2 位）
    std::cout << "GPA   {:0^4}  {:.2f}\n";
    for (double g : {3.3, 3.85, 3.5, 4.0, 2.0})
        std::cout << std::format("{:<5} {:>6}  {:>5}\n", g, std::format("{:0^4}", g), std::format("{:.2f}", g));

    // 位置參數、對齊
    std::cout << std::format("[{1}] [{0}] [{0:>8}] [{0:*<8}]\n", dinah.name, dinah.age);

#ifdef BAD_SPEC
    std::cout << std::format("{:d}", dinah.name);    // 字串配 d：C++20 在編譯期就該擋（libc++ 14 只在執行期丟例外）
#endif
}
