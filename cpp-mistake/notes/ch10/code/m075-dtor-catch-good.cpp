// 正確寫法（改寫自原書 Listing 10.4 並補充明確 finalize/close 兩階段模式）
#include <iostream>
#include <stdexcept>
#include <string>

struct Paragraph {};

// 1. 原書 Listing 10.4 做法：在解構子內部捕獲所有例外，絕不讓例外逃出解構子
class Page {
private:
    std::string title;
    Paragraph* pgph;
public:
    explicit Page(const std::string& title) : title(title), pgph(nullptr) {}
    ~Page() noexcept {
        try {
            if (pgph == nullptr)
                throw std::string("destructor");
            delete pgph;
        } catch (...) {
            // 僅記錄錯誤，絕不重新拋出（rethrow）
            std::cout << "ERROR: exception captured in destructor (" << title << ")\n";
        }
    }
};

// 2. 實務進階模式：提供可拋例外的公開 flush()，解構子只做不拋例外的兜底清理
class Document {
private:
    std::string name;
    bool flushAttempted = false;
public:
    explicit Document(std::string name) : name(std::move(name)) {}

    // 讓呼叫端在正常流程主動處理可能失敗的清理作業
    void flush() {
        flushAttempted = true;
        if (name.empty()) {
            throw std::runtime_error("cannot flush unnamed document");
        }
        std::cout << "[Document] flushed: " << name << "\n";
    }

    // 解構子只負責兜底（noexcept）：若呼叫端忘了 flush()，失敗也只記錄，絕不外洩例外
    ~Document() noexcept {
        if (!flushAttempted) {
            try {
                flush();
            } catch (const std::exception& ex) {
                std::cout << "[Document] fallback log in dtor: " << ex.what() << "\n";
            } catch (...) {
                std::cout << "[Document] unknown error in dtor\n";
            }
        }
    }
};

int main() {
    std::cout << "=== 1. 原書 Listing 10.4：解構子內捕獲，不逃出函式體 ===\n";
    try {
        Page p("Catching Up");
    } catch (const std::string& ex) {
        std::cout << "Exception caught: " << ex << '\n';
    }
    try {
        Page p("Trouble Ahead");
        throw std::string("try block");
    } catch (const std::string& ex) {
        std::cout << "Exception caught: " << ex << '\n';
    }

    std::cout << "\n=== 2. 實務進階：公開 flush() 主動回報錯誤 + 解構子 noexcept 兜底 ===\n";
    try {
        Document badDoc("");
        badDoc.flush(); // 呼叫端可主動攔截並恢復（解構子不會重複嘗試）
    } catch (const std::exception& ex) {
        std::cout << "呼叫端成功攔截 flush() 錯誤：" << ex.what() << "\n";
    }
    {
        Document forgotten(""); // 呼叫端忘了 flush() -> 離開作用域時解構子兜底吞錯記錄
    }
    return 0;
}
