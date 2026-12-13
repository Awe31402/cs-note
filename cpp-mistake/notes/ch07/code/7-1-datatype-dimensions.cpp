#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>

// ============================================================================
// 第一部分：資料型別的三個語意維度（§7.1.1 解釋、§7.1.2 操作集合、§7.1.3 值域）
// ============================================================================
class SimpleDate {
private:
    int year;
    int month;
    int day;

    static bool isLeapYear(int y) {
        return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    }

    static int daysInMonth(int y, int m) {
        static constexpr int kDays[12] = {
            31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
        };
        if (m < 1 || m > 12) {
            return 0;
        }
        return (m == 2 && isLeapYear(y)) ? 29 : kDays[m - 1];
    }

public:
    // 單一欄位值域檢查：拒絕像 2 月 30 日這種無效日期
    SimpleDate(int y, int m, int d) : year(y), month(m), day(d) {
        int maxDay = daysInMonth(y, m);
        if (y < 1 || maxDay == 0 || d < 1 || d > maxDay) {
            throw std::out_of_range("invalid calendar date: " + toString());
        }
    }

    // 基底操作（basis）：提供字典序比較，讓複合類別能檢查跨欄位關係
    bool operator<(const SimpleDate& rhs) const {
        if (year != rhs.year) return year < rhs.year;
        if (month != rhs.month) return month < rhs.month;
        return day < rhs.day;
    }

    std::string toString() const {
        return std::to_string(year) + "-" + std::to_string(month) + "-" +
               std::to_string(day);
    }
};

// 對應原書 §7.1.3 的 Movie 範例：不只每個日期各自合法，兩者之間也必須滿足組合值域
class MovieSchedule {
private:
    std::string title;
    SimpleDate firstViewing;
    SimpleDate lastViewing;

public:
    MovieSchedule(std::string movieTitle, SimpleDate first, SimpleDate last)
        : title(std::move(movieTitle)), firstViewing(first), lastViewing(last) {
        if (title.empty()) {
            throw std::invalid_argument("movie title must not be empty");
        }
        // 組合值域不變式：下檔日不可早於首映日
        if (lastViewing < firstViewing) {
            throw std::invalid_argument(
                "last viewing date (" + lastViewing.toString() +
                ") cannot precede first viewing date (" +
                firstViewing.toString() + ")");
        }
    }

    void print() const {
        std::cout << title << " [" << firstViewing.toString()
                  << " ~ " << lastViewing.toString() << "]\n";
    }
};

// ============================================================================
// 第二部分：記憶體機制與效能影響（§7.1.4 對齊與填補、§7.1.5 物件佈局）
// ============================================================================
// ⚠ 欄位隨意排列：因對齊需求產生大量未使用填補位元組（padding）
struct PaddedRecord {
    char tag;      // offset 0 (1 byte) + 7 bytes padding
    double score;  // offset 8 (8 bytes)
    int id;        // offset 16 (4 bytes)
    char grade;    // offset 20 (1 byte) + 3 bytes tail padding -> 總計 24 bytes
};

// 依對齊大小由大到小排列：同樣四個欄位，少佔 8 bytes
struct CompactRecord {
    double score;  // offset 0 (8 bytes)
    int id;        // offset 8 (4 bytes)
    char tag;      // offset 12 (1 byte)
    char grade;    // offset 13 (1 byte) + 2 bytes tail padding -> 總計 16 bytes
};

int main() {
    std::cout << "=== 1. 單一與組合值域檢查（MovieSchedule）===\n";
    MovieSchedule ok("Inception", SimpleDate(2025, 3, 1), SimpleDate(2025, 3, 31));
    ok.print();

    try {
        // 違反單一欄位值域：2 月沒有 30 日
        SimpleDate badDate(2025, 2, 30);
        (void)badDate;
    } catch (const std::exception& e) {
        std::cout << "攔截單一欄位違法：" << e.what() << '\n';
    }

    try {
        // 兩個日期本身都合法，但違反組合不變式（結束日早於開始日）
        MovieSchedule badRange("TimeWarp", SimpleDate(2025, 5, 10),
                               SimpleDate(2025, 5, 1));
        badRange.print();
    } catch (const std::exception& e) {
        std::cout << "攔截組合值域違法：" << e.what() << '\n';
    }

    std::cout << "\n=== 2. 記憶體機制：欄位順序對 sizeof 與 padding 的影響 ===\n";
    constexpr std::size_t rawFields =
        sizeof(char) + sizeof(double) + sizeof(int) + sizeof(char);

    std::cout << "實際資料欄位總大小：" << rawFields << " bytes\n";
    std::cout << "PaddedRecord ：sizeof = " << sizeof(PaddedRecord)
              << " bytes, alignof = " << alignof(PaddedRecord)
              << ", padding = " << (sizeof(PaddedRecord) - rawFields)
              << " bytes\n"
              << "  offsets: tag=" << offsetof(PaddedRecord, tag)
              << ", score=" << offsetof(PaddedRecord, score)
              << ", id=" << offsetof(PaddedRecord, id)
              << ", grade=" << offsetof(PaddedRecord, grade) << '\n';

    std::cout << "CompactRecord：sizeof = " << sizeof(CompactRecord)
              << " bytes, alignof = " << alignof(CompactRecord)
              << ", padding = " << (sizeof(CompactRecord) - rawFields)
              << " bytes\n"
              << "  offsets: score=" << offsetof(CompactRecord, score)
              << ", id=" << offsetof(CompactRecord, id)
              << ", tag=" << offsetof(CompactRecord, tag)
              << ", grade=" << offsetof(CompactRecord, grade) << '\n';
    return 0;
}
