// Mistake 29：FILE* vs std::ifstream
// 用法：./x <模式> <檔案>
//   fgets   : 原書 Listing 5.7 的迴圈，每次 fgets 印 [長度]
//   getline : 原書 Listing 5.8 的迴圈，每行印 [長度]
//   leak    : 開檔不關，看第幾次 fopen 失敗
//   raii    : 用 ifstream 開同樣次數
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>

const int SIZE = 100;

int read_fgets(const char* path) {
    FILE* file = fopen(path, "r");
    if (!file) {
        std::cerr << "Error opening file: " << std::strerror(errno) << '\n';
        return 1;
    }
    char buffer[SIZE];
    int calls = 0;
    while (!feof(file)) {
        if (!fgets(buffer, SIZE, file))
            break;
        ++calls;
        std::size_t len = std::strlen(buffer);
        bool nl = len && buffer[len - 1] == '\n';
        std::cout << "fgets #" << calls << " [" << len << "]" << (nl ? " 有\\n" : " 沒\\n") << '\n';
    }
    // 原書沒有 fclose
    return 0;
}

int read_getline(const char* path) {
    std::ifstream file(path);
    if (file.fail()) {
        std::cerr << "Error opening file: " << std::strerror(errno) << '\n';
        return 1;
    }
    std::string line;
    int n = 0;
    while (std::getline(file, line)) {
        ++n;
        bool cr = !line.empty() && line.back() == '\r';
        std::cout << "line #" << n << " [" << line.size() << "]" << (cr ? " 結尾有 \\r" : "") << '\n';
    }
    return 0;
}

int leak(const char* path) {
    for (int i = 1; i <= 5000; ++i) {
        FILE* f = fopen(path, "r");
        if (!f) {
            std::cout << "第 " << i << " 次 fopen 失敗：" << std::strerror(errno) << '\n';
            return 1;
        }
        // 忘了 fclose(f)
    }
    std::cout << "5000 次都成功\n";
    return 0;
}

int raii(const char* path) {
    for (int i = 1; i <= 5000; ++i) {
        std::ifstream f(path);
        if (!f) {
            std::cout << "第 " << i << " 次開檔失敗\n";
            return 1;
        }
    }   // 每圈結束 f 的解構子自動關檔
    std::cout << "5000 次都成功\n";
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc != 3) { std::cerr << "usage: x fgets|getline|leak|raii FILE\n"; return 2; }
    std::string mode = argv[1];
    if (mode == "fgets") return read_fgets(argv[2]);
    if (mode == "getline") return read_getline(argv[2]);
    if (mode == "leak") return leak(argv[2]);
    if (mode == "raii") return raii(argv[2]);
    return 2;
}
