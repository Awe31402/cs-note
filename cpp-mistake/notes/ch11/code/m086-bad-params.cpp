// ⚠ 錯誤示範（節錄自原書 Listing 11.9，補上標頭檔並印出呼叫前後的原始字串）
#include <iostream>
#include <string>

// ⚠ 參數 1 傳值浪費複製；參數 2 非 const 參考與參數 3 非 const 指標容易誤改呼叫端資料
const std::string catenate(std::string a, std::string& b, std::string* c) {
    std::string combined(a);
    b[0] = '-';     // ⚠ 筆誤：靜默改掉呼叫端的 msg2[0]
    combined += b;
    c[0] = 'z';     // ⚠ 更隱蔽的指標陷阱：c 是 std::string*，c[0] 等同 *c，會把整個 msg3 覆寫成 "z"！
    combined += *c;
    return combined;
}

int main() {
    std::string msg1 = "Hello";
    std::string msg2 = ", ";
    std::string msg3 = "world!";

    std::cout << "Before: msg1=\"" << msg1
              << "\", msg2=\"" << msg2
              << "\", msg3=\"" << msg3 << "\"\n";

    std::cout << "Result: " << catenate(msg1, msg2, &msg3) << '\n';

    std::cout << "After:  msg1=\"" << msg1
              << "\", msg2=\"" << msg2
              << "\", msg3=\"" << msg3 << "\"\n";
    return 0;
}
