// 正確示範（對應原書 Listing 11.6，補上 #include <iostream> 與 <string>；並附 NRVO 觀測）
// 以傳值（return by value）回傳區域物件，安全無 UB 且編譯器可自動套用 NRVO／隱式移動

#include <iostream>
#include <string>

// 原書 Listing 11.6：傳值回傳區域物件
std::string catenate(const std::string& a, const std::string& b) {
    std::string combined(a);
    combined += b;
    return combined; // NRVO 可直接建構於呼叫端空間；即使未省略也會優先觸發 move 而非 copy
}

// 觀測用小類別：追蹤建構、複製、移動與解構次數，驗證 NRVO
struct TrackedText {
    std::string value;
    explicit TrackedText(std::string s) : value(std::move(s)) {
        std::cout << "  [ctor]  " << value << '\n';
    }
    TrackedText(const TrackedText& o) : value(o.value) {
        std::cout << "  [copy]  " << value << '\n';
    }
    TrackedText(TrackedText&& o) noexcept : value(std::move(o.value)) {
        std::cout << "  [move]  " << value << '\n';
    }
    ~TrackedText() {
        std::cout << "  [dtor]  " << (value.empty() ? "(moved-from)" : value) << '\n';
    }
};

TrackedText makeGreeting(const std::string& a, const std::string& b) {
    TrackedText combined(a);
    combined.value += b;
    return combined;
}

int main() {
    std::cout << "=== 1. 原書 Listing 11.6：安全傳值回傳 ===\n";
    std::string msg1 = "Hello, ";
    std::string msg2 = "world!";
    std::cout << catenate(msg1, msg2) << '\n';

    std::cout << "=== 2. 觀測 NRVO（傳值回傳不代表一定有複製開銷）===\n";
    {
        TrackedText result = makeGreeting(msg1, msg2);
        std::cout << "  result = " << result.value << '\n';
    }
    return 0;
}
