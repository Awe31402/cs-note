// ⚠ 錯誤示範（對應原書 Listing 11.5，補上 #include <iostream> 與 <string> 以便編譯）
// 回傳區域物件的參考或指標，函式結束後即成為懸垂參考／懸垂指標（未定義行為）

#include <iostream>
#include <string>

const std::string& catenateByRef(const std::string& a, const std::string& b) {
    std::string combined(a);
    combined += b;
    // ⚠ 錯誤：combined 是區域變數，離開函式即解構並回收堆疊框架
    return combined;
}

const std::string* catenateByPtr(const std::string& a, const std::string& b) {
    std::string combined(a);
    combined += b;
    // ⚠ 同樣錯誤：回傳指向已銷毀區域變數的位址
    return &combined;
}

// 輔助函式：原樣轉發參考，讓編譯器無法靜態偵測 -Wreturn-local-addr
const std::string& forwardRef(const std::string& s) {
    return s;
}

const std::string& catenateIndirect(const std::string& a, const std::string& b) {
    std::string combined(a);
    combined += b;
    // ⚠ 更隱蔽的懸垂參考：逃過編譯器靜態檢查，但執行期仍指向已回收堆疊
    return forwardRef(combined);
}

int main(int argc, char* argv[]) {
    std::string msg1 = "Hello, ";
    std::string msg2 = "world!";

    if (argc > 1 && std::string(argv[1]) == "ptr") {
        const std::string* p = catenateByPtr(msg1, msg2);
        std::cout << *p << '\n'; // ⚠ 未定義行為：解參考懸垂指標
    } else if (argc > 1 && std::string(argv[1]) == "indirect") {
        std::cout << catenateIndirect(msg1, msg2) << '\n'; // ⚠ 逃過警告的堆疊釋放後使用
    } else {
        std::cout << catenateByRef(msg1, msg2) << '\n'; // ⚠ 未定義行為：存取懸垂參考
    }
    return 0;
}
