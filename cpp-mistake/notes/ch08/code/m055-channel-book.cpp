// ⚠ 錯誤示範：還原原書 Listing 8.11（補上標頭檔），展示獨佔資源 socket 被淺拷貝共用
// 以及原書 Listing 8.11 內部的迴圈與記憶體釋放問題

#include <iostream>
#include <queue>
#include <string>

int createSocket() {
    // 僅作範例用途，模擬每次建立唯一的 socket 編號
    static int sock_num = 0;
    return ++sock_num;
}

class Message {
private:
    std::string payload;
public:
    Message(const std::string& msg) : payload(msg) {}
    const std::string& getMessage() const { return payload; }
};

class Channel {
private:
    std::queue<Message*> messages;
    int socket;
public:
    Channel(int sock) : socket(sock) {}
    void setMessage(std::string msg) { messages.push(new Message(msg)); }
    int getSocket() const { return socket; }
    std::size_t pendingCount() const { return messages.size(); }
    std::string getMessage() {
        std::string msg = messages.front()->getMessage();
        messages.pop(); // ⚠ 未 delete，會洩漏 Message
        return msg;
    }
    Channel& operator=(Channel& o) {
        // ⚠ 問題 1：messages.size() 在 pop() 時遞減，i 遞增，只會清掉一半元素且未 delete
        for (int i = 0; i < messages.size(); ++i)
            messages.pop();
        // ⚠ 問題 2：同上，且只轉移一半指標（且未處理自身指定）
        for (int i = 0; i < o.messages.size(); ++i) {
            messages.push(o.messages.front());
            o.messages.pop();
        }
        // ⚠ 原書核心錯誤：獨佔資源 socket 直接淺拷貝，one 與 two 共用同一個 socket！
        socket = o.socket;
        return *this;
    }
};

int main() {
    Channel one(createSocket());
    one.setMessage("M1");
    one.setMessage("M2");
    one.setMessage("M3");
    one.setMessage("M4");

    Channel two(createSocket());
    two = one;

    std::cout << "one.socket = " << one.getSocket()
              << ", two.socket = " << two.getSocket() << '\n';
    std::cout << "one.pending = " << one.pendingCount()
              << ", two.pending = " << two.pendingCount() << '\n';
    return 0;
}
