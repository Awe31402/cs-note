// 正確寫法：重現原書 Listing 6.2（使用 std::istringstream 與 std::cout）
// 並補充修正重複輸出與八進位讀取（std::setbase(8)）示範
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

int main() {
    std::cout << "=== 1. 原書 Listing 6.2（保留 mice 寫兩次的筆誤，觀察型別安全） ===\n";
    {
        std::istringstream str("3.14159 042 boxes .3");
        double pi = 0.0;
        int cats = 0;
        int mice = 0;
        std::string buffer;

        // 逐欄擷取：型別由變數本身決定，不需記憶 %lf / %i / %d
        str >> pi;
        if (str.fail())
            std::cout << "error reading value 1\n";
        str >> cats;
        if (str.fail())
            std::cout << "error reading value 2\n";
        str >> buffer; // std::string 自動配置足夠空間，不會緩衝區溢位
        if (str.fail())
            std::cout << "error reading value 3\n";
        str >> mice; // 讀到 ".3" 時失敗並設 failbit（C++11 起同步歸零 mice）
        if (str.fail())
            std::cout << "error reading value 4\n";

        // 即使誤將 buffer 寫成 mice，<< 仍依 int 型別安全輸出，不會當機
        std::cout << pi << " being eaten by " << cats << " cats in " << mice
                  << " along with " << mice << " mice\n";
    }

    std::cout << "\n=== 2. 修正輸出欄位，並示範明確指定八進位讀取 ===\n";
    {
        std::istringstream str("3.14159 042 boxes 3");
        double pi = 0.0;
        int cats_oct = 0;
        std::string buffer;
        int mice = 0;

        // 若資料確實為八進位，明確用 std::setbase(8)（或 std::oct）表明意圖
        if (str >> pi >> std::setbase(8) >> cats_oct >> std::dec >> buffer >> mice) {
            std::cout << pi << " being eaten by " << cats_oct
                      << " cats (octal 042) in " << buffer
                      << " along with " << mice << " mice\n";
        }
    }
    return 0;
}
