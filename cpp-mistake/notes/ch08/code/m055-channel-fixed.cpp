// 正確寫法：區分「深拷貝（copy assignment）」與「所有權轉移（move assignment）」
// 以 std::unique_ptr 管理動態 Message，並以明確無效值（kInvalidSocket = 0）歸零來源獨佔資源

#include <iostream>
#include <memory>
#include <queue>
#include <string>
#include <utility>

int createSocket() {
    static int sock_num = 0;
    return ++sock_num;
}

class Message {
private:
    std::string payload;
public:
    explicit Message(std::string msg) : payload(std::move(msg)) {}
    const std::string& getMessage() const { return payload; }
};

class Channel {
public:
    // 0 代表「未持有有效 socket」的哨兵值（確保不與 createSocket() 回傳的 1, 2, ... 衝突）
    static constexpr int kInvalidSocket = 0;

private:
    std::queue<std::unique_ptr<Message>> messages;
    int socket = kInvalidSocket;

public:
    explicit Channel(int sock) : socket(sock) {}

    // 獨佔資源類別禁止意外淺拷貝（只允許明確移動）
    Channel(const Channel&) = delete;
    Channel& operator=(const Channel&) = delete;

    // 移動建構子：轉移訊息佇列與獨佔 socket，並將來源歸零為無效值
    Channel(Channel&& o) noexcept
        : messages(std::move(o.messages)), socket(o.socket) {
        o.socket = kInvalidSocket;
    }

    // 移動指定運算子（對應原書 Listing 8.12「轉移訊息並更換新端點」語意，零洩漏）
    Channel& operator=(Channel&& o) noexcept {
        if (this == &o)
            return *this;

        // 1. 清空目標既有訊息（std::unique_ptr 自動釋放記憶體，無需手動 delete）
        std::queue<std::unique_ptr<Message>> empty;
        messages.swap(empty);

        // 2. 用 while (!empty()) 完整轉移所有動態訊息，不留殘餘
        while (!o.messages.empty()) {
            messages.push(std::move(o.messages.front()));
            o.messages.pop();
        }

        // 3. 獨佔資源：目標取得新端點（或接管原端點），來源一律設回無效哨兵值
        socket = createSocket();
        o.socket = kInvalidSocket;
        return *this;
    }

    ~Channel() = default;

    void setMessage(std::string msg) {
        messages.push(std::make_unique<Message>(std::move(msg)));
    }

    int getSocket() const { return socket; }
    std::size_t pendingCount() const { return messages.size(); }

    std::string getMessage() {
        std::string msg = messages.front()->getMessage();
        messages.pop(); // unique_ptr 自動 delete Message
        return msg;
    }
};

// 補充：同時支援「深拷貝（獨立 heap 記憶體）」的簡易版本
class DeepMessageBox {
private:
    std::unique_ptr<std::string> payload;

public:
    explicit DeepMessageBox(const std::string& text)
        : payload(std::make_unique<std::string>(text)) {}

    // 深拷貝建構子：配置全新 std::string，徹底消除指標別名
    DeepMessageBox(const DeepMessageBox& o)
        : payload(o.payload ? std::make_unique<std::string>(*o.payload) : nullptr) {}

    // 深拷貝指定運算子（copy-and-swap 風格，天然安全處理 self-assignment）
    DeepMessageBox& operator=(const DeepMessageBox& o) {
        if (this == &o)
            return *this;
        payload = o.payload ? std::make_unique<std::string>(*o.payload) : nullptr;
        return *this;
    }

    void setText(const std::string& text) { *payload = text; }
    const std::string& getText() const { return *payload; }
    const void* address() const { return static_cast<const void*>(payload.get()); }
};

int main() {
    std::cout << "=== 1. 深拷貝（獨立動態記憶體，互不干擾） ===\n";
    DeepMessageBox a("Hello");
    DeepMessageBox b = a;
    b.setText("Updated");
    std::cout << "a 位址 != b 位址？ " << (a.address() != b.address() ? "是" : "否") << '\n';
    std::cout << "a = " << a.getText() << ", b = " << b.getText() << '\n';

    std::cout << "=== 2. 獨佔資源轉移（std::move，清空來源端點，零洩漏） ===\n";
    Channel one(createSocket());
    one.setMessage("M1");
    one.setMessage("M2");
    one.setMessage("M3");
    one.setMessage("M4");

    Channel two(createSocket());
    two.setMessage("Old");

    two = std::move(one); // 明確表達資源所有權轉移

    std::cout << "one.socket = " << one.getSocket()
              << ", two.socket = " << two.getSocket() << '\n';
    std::cout << "one.pending = " << one.pendingCount()
              << ", two.pending = " << two.pendingCount() << '\n';
    std::cout << "two 依序取出：";
    while (two.pendingCount() > 0) {
        std::cout << two.getMessage() << (two.pendingCount() > 0 ? ", " : "\n");
    }
    return 0;
}
