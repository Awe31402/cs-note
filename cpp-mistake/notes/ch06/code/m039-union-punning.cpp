// Mistake 39：⚠ 錯誤示範 —— 使用 union 進行型別轉換（節錄自原書 Listing 6.7）
// 編譯：g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch06/code/m039-union-punning.cpp -o /tmp/m039-bad && /tmp/m039-bad
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>

// ⚠ 硬編碼假設 int 永遠是 4 bytes（不同架構／編譯器並不保證）
static const int bytes_per_int = 4;

union mixer {
    char ch[bytes_per_int]; // ⚠ 假設 char[4] 與 int 大小相同
    int n;
};

int main() {
    mixer converter;
    // 寫入 active member（啟動成員）n
    converter.n = 42;

    // ⚠ C++ 標準下讀取非啟動成員 ch 屬於未定義行為（UB），僅因 GCC 擴充看似可運作
    const char* path = "/tmp/m039-union-data.bin";
    {
        std::ofstream out(path, std::ios::binary);
        out.write(converter.ch, bytes_per_int);
    }

    std::cout << "sizeof(int) = " << sizeof(int)
              << ", bytes_per_int = " << bytes_per_int << '\n';
    std::cout << "透過 union.ch 讀出的位元組（hex）：";
    for (int i = 0; i < bytes_per_int; ++i) {
        auto byte_val = static_cast<unsigned int>(static_cast<unsigned char>(converter.ch[i]));
        std::cout << "0x" << std::hex << std::setw(2) << std::setfill('0') << byte_val << ' ';
    }
    std::cout << std::dec << '\n';

    // 讀回檔案確認實際寫入的位元組數與數值
    std::ifstream in(path, std::ios::binary);
    int read_back = 0;
    in.read(reinterpret_cast<char*>(&read_back), sizeof(read_back));
    std::cout << "從二進位檔讀回的 int：" << read_back << '\n';
    return 0;
}
