// Mistake 39：正確與現代 C++ 替代寫法（reinterpret_cast + sizeof、std::memcpy、C++20 std::bit_cast、C++17 std::variant）
// 編譯：g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch06/code/m039-safe-conversions.cpp -o /tmp/m039-good && /tmp/m039-good
#include <array>
#include <bit>      // C++20 std::bit_cast
#include <cstddef>  // std::byte
#include <cstdint>
#include <cstring>  // std::memcpy
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <variant>  // C++17 std::variant

int main() {
    std::cout << "=== 1. 原書 Listing 6.8：reinterpret_cast + sizeof（二進位串流 I/O）===\n";
    {
        int n = 42;
        const char* path = "/tmp/m039-reinterp-data.bin";
        {
            std::ofstream out(path, std::ios::binary);
            // 由編譯器決定 sizeof(n)，且 C++ 標準允許以 char* 檢視物件位元組表示
            out.write(reinterpret_cast<const char*>(&n), sizeof(n));
        }
        int restored = 0;
        {
            std::ifstream in(path, std::ios::binary);
            in.read(reinterpret_cast<char*>(&restored), sizeof(restored));
        }
        std::cout << "寫入並讀回的 int：" << restored << "（大小：" << sizeof(n) << " bytes）\n";
    }

    std::cout << "\n=== 2. C++98–17 標準合規位元重解釋：std::memcpy ===\n";
    {
        float f = 3.1415926f;
        static_assert(sizeof(float) == sizeof(std::uint32_t), "大小必須相等");
        std::uint32_t bits = 0;
        // 標準保證合法，且最佳化後通常只剩單一暫存器搬移指令
        std::memcpy(&bits, &f, sizeof(bits));
        std::cout << "float " << f << " 的 IEEE-754 位元：0x"
                  << std::hex << std::setw(8) << std::setfill('0') << bits << std::dec << '\n';
    }

    std::cout << "\n=== 3. C++20 推薦方案：constexpr std::bit_cast ===\n";
    {
        constexpr float f = 3.1415926f;
        // 編譯期強制檢查大小相同且雙方皆為 trivially copyable，無 UB
        constexpr auto bits = std::bit_cast<std::uint32_t>(f);
        std::cout << "bit_cast<uint32_t>(3.1415926f) = 0x"
                  << std::hex << std::setw(8) << std::setfill('0') << bits << std::dec << '\n';

        // 也可安全轉成位元組陣列供序列化檢查
        constexpr int n = 42;
        constexpr auto bytes = std::bit_cast<std::array<std::byte, sizeof(int)>>(n);
        std::cout << "bit_cast<array<byte, sizeof(int)>>(42) = ";
        for (std::byte b : bytes) {
            std::cout << "0x" << std::hex << std::setw(2) << std::setfill('0')
                      << std::to_integer<unsigned int>(b) << ' ';
        }
        std::cout << std::dec << '\n';
    }

    std::cout << "\n=== 4. C++17 若只是要「同位置存不同型別」：std::variant ===\n";
    {
        // std::variant 會追蹤目前的 active member，讀錯型別立刻拋出例外而非靜默 UB
        std::variant<int, double, std::string> v = 42;
        std::cout << "目前存放 int：" << std::get<int>(v) << '\n';
        try {
            std::cout << std::get<double>(v) << '\n';
        } catch (const std::bad_variant_access& e) {
            std::cout << "讀錯型別被即時攔截：" << e.what() << '\n';
        }
    }
    return 0;
}
