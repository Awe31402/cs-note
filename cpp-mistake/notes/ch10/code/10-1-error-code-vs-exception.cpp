// 10.1 Using exceptions：對照傳統錯誤碼（回傳哨兵值）與例外處理的執行路徑與型別轉換
#include <iostream>
#include <stdexcept>
#include <string>

// --- 1. 傳統錯誤碼做法：正常路徑與錯誤檢查交錯，且須借用哨兵值（sentinel value）---
int parseAgeErrorCode(const std::string& text) {
    if (text.empty()) {
        return -1; // 哨兵值：空字串
    }
    int value = 0;
    for (char ch : text) {
        if (ch < '0' || ch > '9') {
            return -2; // 哨兵值：非數字字元
        }
        value = value * 10 + (ch - '0');
    }
    if (value > 150) {
        return -3; // 哨兵值：超出合理範圍
    }
    return value; // 正常值與錯誤碼共用同一個 int 型別
}

int loadUserAgeErrorCode(const std::string& rawField) {
    int age = parseAgeErrorCode(rawField);
    if (age < 0) {
        return age; // 每層都得手動檢查並層層往上轉傳錯誤碼
    }
    return age;
}

// --- 2. 例外處理做法：正常路徑與恢復路徑分離，且可在傳遞途中轉換例外型別 ---
class RecordError : public std::runtime_error {
public:
    explicit RecordError(const std::string& msg) : std::runtime_error(msg) {}
};

// 錯誤偵測點（error detection site）：無法滿足後置條件時拋出底層例外
int parseAgeException(const std::string& text) {
    if (text.empty()) {
        throw std::invalid_argument("age field is empty");
    }
    int value = 0;
    for (char ch : text) {
        if (ch < '0' || ch > '9') {
            throw std::invalid_argument("non-digit character in age: '" + text + "'");
        }
        value = value * 10 + (ch - '0');
    }
    if (value > 150) {
        throw std::out_of_range("age exceeds 150: " + text);
    }
    return value; // 回傳型別 int 永遠只代表合法年齡，無需哨兵值
}

// 中介層：捕獲底層細節例外，補上業務脈絡並轉換為較高層級的 RecordError（§10.1.8）
int loadUserAgeException(int recordId, const std::string& rawField) {
    try {
        return parseAgeException(rawField);
    } catch (const std::logic_error& ex) {
        throw RecordError("record #" + std::to_string(recordId) +
                          " invalid age (" + ex.what() + ")");
    }
}

int main() {
    std::cout << "=== 1. 傳統錯誤碼：容易漏檢，錯誤碼會被當成正常數值 ===\n";
    int ageBad = loadUserAgeErrorCode("2a");
    // 模擬呼叫端忘記檢查負數哨兵值（編譯器不會阻止）
    std::cout << "忘記檢查時的年齡輸出：" << ageBad << " 歲（其實是錯誤碼 -2！）\n";

    std::cout << "\n=== 2. 例外處理：正常路徑乾淨，無法被靜默忽略 ===\n";
    // 呼叫端（calling site）與恢復點（recovery site）各自獨立
    try {
        int okAge = loadUserAgeException(101, "27");
        std::cout << "record #101 讀取成功，年齡 = " << okAge << "\n";

        int failAge = loadUserAgeException(102, "2a");
        std::cout << "這行不會被執行：" << failAge << "\n";
    } catch (const RecordError& ex) {
        // 恢復點收到已轉換為領域語意的例外
        std::cout << "恢復點捕獲例外：" << ex.what() << "\n";
    }
    return 0;
}
