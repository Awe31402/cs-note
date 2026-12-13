// 實測比較：std::endl（每行強制 flush）vs '\n'（緩衝滿才寫出，最後再 flush 一次）
// 寫入 100,000 行到 /tmp/ 暫存檔並於結束前清理暫存檔
// 可加參數 --only-endl 或 --only-nl 單獨跑單一模式（方便搭配 strace -e write -c 觀察系統呼叫次數）
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

double run_endl(const fs::path& path, int lines) {
    auto t0 = std::chrono::steady_clock::now();
    {
        std::ofstream out(path);
        for (int i = 0; i < lines; ++i) {
            // ⚠ 錯誤示範（對照原書 Listing 6.3）：每行都寫入 '\n' 並強制 flush()
            out << i << std::endl;
        }
        out << "finished!" << std::endl;
    }
    auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

double run_newline(const fs::path& path, int lines) {
    auto t0 = std::chrono::steady_clock::now();
    {
        std::ofstream out(path);
        for (int i = 0; i < lines; ++i) {
            // 正確寫法（對照原書 Listing 6.4）：只寫入 '\n'，由緩衝區累積成大區塊再寫出
            out << i << '\n';
        }
        // 最後一筆再視需求以 std::endl（或 std::flush）清空緩衝區
        out << "finished!" << std::endl;
    }
    auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

int main(int argc, char* argv[]) {
    constexpr int kLines = 100000;
    const fs::path path_endl = "/tmp/m037_bench_endl.txt";
    const fs::path path_nl = "/tmp/m037_bench_nl.txt";

    std::string mode = (argc > 1) ? argv[1] : "both";

    if (mode == "--only-endl") {
        double ms = run_endl(path_endl, kLines);
        std::cout << "std::endl (" << kLines << " lines): "
                  << std::fixed << std::setprecision(2) << ms << " ms\n";
        fs::remove(path_endl);
        return 0;
    }
    if (mode == "--only-nl") {
        double ms = run_newline(path_nl, kLines);
        std::cout << "'\\n'      (" << kLines << " lines): "
                  << std::fixed << std::setprecision(2) << ms << " ms\n";
        fs::remove(path_nl);
        return 0;
    }

    double ms_endl = run_endl(path_endl, kLines);
    double ms_nl = run_newline(path_nl, kLines);

    auto size_endl = fs::file_size(path_endl);
    auto size_nl = fs::file_size(path_nl);

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "寫入行數：   " << kLines << " 行（含結尾 finished!）\n";
    std::cout << "std::endl：  " << ms_endl << " ms（檔案大小 " << size_endl << " bytes）\n";
    std::cout << "'\\n' 緩衝：  " << ms_nl << " ms（檔案大小 " << size_nl << " bytes）\n";
    std::cout << "速度倍數：   " << (ms_endl / ms_nl) << "x\n";

    // 清理暫存檔
    fs::remove(path_endl);
    fs::remove(path_nl);
    return 0;
}
