// std::filesystem：原書 Listing 4.12 的做法、TOCTOU、以及不 race 的「只建新檔」
// 用法：./x <實驗用的目錄>（程式只在這個目錄裡建檔、刪檔）
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <system_error>
#include <unistd.h>

namespace fs = std::filesystem;

// 原書 Listing 4.12（精簡）
void createFileIfNotExists(const fs::path& filePath) {
    if (fs::exists(filePath)) {                                   // time of check
        std::cout << "File already exists: " << filePath << '\n';
        return;
    }
    std::ofstream file(filePath);                                 // time of use：已存在就「清空」
    if (!file) {
        std::cerr << "Error creating file: " << filePath << '\n';
        return;
    }
    std::cout << "File created: " << filePath << '\n';
    file << "Hello, world!\n";
}

// 筆者：檢查和建立是同一個動作（O_CREAT | O_EXCL），沒有空檔可以插隊
bool createNewFile(const fs::path& p) {
    int fd = ::open(p.c_str(), O_CREAT | O_EXCL | O_WRONLY, 0644);
    if (fd == -1) {
        std::cout << "createNewFile: " << p.filename() << " → " << std::strerror(errno) << '\n';
        return false;
    }
    const char msg[] = "Hello, world!\n";
    ssize_t n = ::write(fd, msg, sizeof msg - 1);
    ::close(fd);
    std::cout << "createNewFile: " << p.filename() << " 建好了，寫了 " << n << " bytes\n";
    return true;
}

int main(int argc, char** argv) {
    if (argc < 2) { std::cerr << "usage: x <dir>\n"; return 2; }
    fs::path dir = argv[1];
    fs::create_directories(dir / "sub" / "deeper");               // 一次建好多層

    fs::path f = dir / "example_file.txt";                        // operator/ 自動用對的分隔符號
    fs::remove(f);
    createFileIfNotExists(f);
    createFileIfNotExists(f);

    // TOCTOU：check 之後、use 之前，別人寫了重要資料
    fs::path g = dir / "race.txt";
    fs::remove(g);
    bool absent = !fs::exists(g);                                 // check：不存在
    { std::ofstream other(g); other << "IMPORTANT DATA\n"; }      // 另一個行程在這時寫入
    if (absent) { std::ofstream mine(g); mine << "Hello, world!\n"; }   // use：照樣打開 → 清空別人的資料
    std::ifstream in(g); std::string line; std::getline(in, line);
    std::cout << "race.txt 現在的內容：" << line << "（IMPORTANT DATA 不見了）\n";

    createNewFile(dir / "new.txt");
    createNewFile(dir / "new.txt");                               // 第二次：EEXIST

    // path 的拆解
    fs::path p = dir / "sub" / "report.tar.gz";
    std::cout << "filename=" << p.filename() << " stem=" << p.stem() << " extension=" << p.extension()
              << " parent 是 sub？" << (p.parent_path().filename() == "sub") << '\n';
    std::cout << "直接印 path 會加引號：" << p.filename() << "；用 .string()：" << p.filename().string() << '\n';

    // 錯誤處理兩種：丟例外，或給 error_code
    std::error_code ec;
    auto sz = fs::file_size(dir / "nope.txt", ec);
    std::cout << "file_size(不存在, ec) → " << ec.message() << "（回傳 " << static_cast<long long>(sz) << "）\n";
    try {
        (void)fs::file_size(dir / "nope.txt");
    } catch (const fs::filesystem_error& e) {
        std::cout << "file_size(不存在) 丟例外：" << e.what() << '\n';
    }

    // 走訪目錄
    for (const auto& e : fs::recursive_directory_iterator(dir))
        std::cout << "  " << fs::relative(e.path(), dir).string() << (e.is_directory() ? "/" : "") << '\n';
}
