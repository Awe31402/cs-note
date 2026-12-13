// ⚠ C++98 傳統解法與其缺口：private 且不實作（改編自原書 Listing 9.5）
// 外部複製會在編譯期失敗，但類別內部（或 friend）複製會在編譯期靜默通過，直到連結期才報錯！
#include <iostream>
#include <string>

class ArtPiece {
private:
    int id;
    std::string description;
    // C++98 慣用法：宣告在 private 且不提供定義
    ArtPiece(const ArtPiece&);
    ArtPiece& operator=(const ArtPiece&);

public:
    ArtPiece(int id, std::string d) : id(id), description(d) {}
    std::string getDesc() const { return description; }

    // ⚠ 類別內部成員函式有權存取 private 複製建構子：
    // 編譯期（-c）完全沒有任何錯誤或警告，直到連結期才會報 undefined reference！
    // 注意：ArtPiece a = *this; 呼叫的是「複製建構子」，不是 operator=
    void badMethod() {
        ArtPiece a = *this;
        (void)a;
    }
};

int main() {
    ArtPiece ml(333, "Mona Lisa");
    ArtPiece ts(444, "The Scream");
    // ArtPiece dup(ml); // 編譯期失敗：ArtPiece(const ArtPiece&) 是 private
    // ts = ml;          // 編譯期失敗：operator= 是 private
    std::cout << ml.getDesc() << '\n';
    ts.badMethod();      // 編譯期通過，連結期才失敗！
    return 0;
}
