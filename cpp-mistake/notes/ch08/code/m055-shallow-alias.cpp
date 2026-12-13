// ⚠ 錯誤示範：淺拷貝導致指標別名（pointer aliasing）與雙重釋放（double free）
// 搭配 Mistake 55 示範編譯器預設 copy constructor / operator= 對裸指標成員的危害

#include <iostream>
#include <string>

class MessageBox {
private:
    std::string* payload; // 動態配置的資源

public:
    explicit MessageBox(const std::string& text)
        : payload(new std::string(text)) {}

    // 未自訂 copy constructor 與 copy assignment operator：
    // 編譯器自動產生「淺拷貝」，只複製 payload 指標位址本身！

    ~MessageBox() {
        std::cout << "~MessageBox() delete " << static_cast<const void*>(payload) << '\n';
        delete payload;
    }

    void setText(const std::string& text) { *payload = text; }
    const std::string& getText() const { return *payload; }
    const void* address() const { return static_cast<const void*>(payload); }
};

int main() {
    MessageBox a("Hello");
    MessageBox b = a; // ⚠ 淺拷貝：b.payload 與 a.payload 指向同一塊 heap 記憶體

    std::cout << "a 位址 = " << a.address() << ", b 位址 = " << b.address() << '\n';

    // 修改 b 會悄悄改到 a（別名汙染）
    b.setText("Corrupted");
    std::cout << "修改 b 後：a = " << a.getText() << ", b = " << b.getText() << '\n';

    // 離開作用域時：先呼叫 ~b() delete payload，再呼叫 ~a() 再次 delete 同一位址 -> Double Free (UB)！
    return 0;
}
