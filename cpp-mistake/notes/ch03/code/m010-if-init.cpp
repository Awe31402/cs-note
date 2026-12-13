// 原書 Listing 3.1 vs 3.2，加上：舊寫法的變數「漏」到後面被誤用
#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <vector>

int main() {
    std::vector<int> values;
    for (int i = 0; i < 10; ++i)
        values.push_back(i * 2);

    // 舊寫法：it 一直活到函式結束
    int key = 4;
    std::vector<int>::iterator it = std::find(values.begin(), values.end(), key);
    if (it != values.end())
        std::cout << key << " was found\n";
    else
        std::cout << key << " was not found\n";

    // 幾十行後，又要找另一個值；複製貼上時忘了改 it 那一行……
    int key2 = 7;
    std::vector<int>::iterator it2 = std::find(values.begin(), values.end(), key2);
    if (it != values.end())                     // ⚠ 應該是 it2，但 it 還在，編譯照過
        std::cout << key2 << " was found（錯！7 不在裡面）\n";
    (void)it2;

    // 新寫法（C++17）：變數只活在 if / else 裡
    if (auto it3 = std::find(values.begin(), values.end(), key); it3 != values.end())
        std::cout << key << " was found at index " << (it3 - values.begin()) << '\n';
    else
        std::cout << key << " was not found\n";   // else 裡也看得到 it3
#ifdef USE_AFTER
    std::cout << *it3;                          // if 結束後就看不到了：編譯錯誤
#endif

    // 筆者補充：map 查找、switch 也能帶初始化
    std::map<std::string, int> ages{{"Ann", 30}};
    if (auto pos = ages.find("Bob"); pos == ages.end())
        std::cout << "Bob not found\n";
    switch (auto n = values.size(); n % 3) {
        case 1: std::cout << n << " % 3 == 1\n"; break;
        default: std::cout << n << " % 3 != 1\n";
    }
}
