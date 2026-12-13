// 正確示範：以 Modern C++ (C++11) = delete 在編譯期徹底禁止複製（改編自原書 Listing 9.6）
// 另示範「唯一物件可透過 move 轉移所有權」的現代設計
#include <iostream>
#include <string>
#include <utility>

class ArtPiece {
private:
    int id;
    std::string description;
public:
    ArtPiece(int id, std::string d) : id(id), description(std::move(d)) {}

    // 明確刪除複製建構子與複製指定運算子（建議放 public 以獲得最清楚的編譯錯誤訊息）
    ArtPiece(const ArtPiece&) = delete;
    ArtPiece& operator=(const ArtPiece&) = delete;

    const std::string& getDesc() const { return description; }

#ifdef TEST_DELETE_ERROR
    // 若開啟 -DTEST_DELETE_ERROR，即使在類別內部呼叫也會在「編譯期」立刻報錯！
    void badMethod() { ArtPiece a = *this; (void)a; }
#endif
};

// 進階示範：唯一物件不可複製，但允許轉移所有權（move 後來源物件清空）
class MovableArtPiece {
private:
    int id;
    std::string description;
public:
    MovableArtPiece(int id, std::string d) : id(id), description(std::move(d)) {}

    // 禁止複製
    MovableArtPiece(const MovableArtPiece&) = delete;
    MovableArtPiece& operator=(const MovableArtPiece&) = delete;

    // 允許移動：轉移所有權並把來源清空，維持系統內唯一性
    MovableArtPiece(MovableArtPiece&& other) noexcept
        : id(std::exchange(other.id, 0)),
          description(std::move(other.description)) {}

    MovableArtPiece& operator=(MovableArtPiece&& other) noexcept {
        if (this != &other) {
            id = std::exchange(other.id, 0);
            description = std::move(other.description);
        }
        return *this;
    }

    int getId() const { return id; }
    const std::string& getDesc() const { return description; }
};

int main() {
    ArtPiece ml(333, "Mona Lisa");
    ArtPiece ts(444, "The Scream");
    std::cout << ml.getDesc() << '\n';
    (void)ts;

#ifdef TEST_DELETE_ERROR
    ArtPiece dup(ml);
    ts = ml;
    ts.badMethod();
#endif

    // 轉移所有權（move）：來源被清空，畫作仍只有一份
    MovableArtPiece orig(555, "Starry Night");
    MovableArtPiece moved = std::move(orig);
    std::cout << "moved: id=" << moved.getId() << ", desc=\"" << moved.getDesc() << "\"\n";
    std::cout << "orig after move: id=" << orig.getId() << ", desc=\"" << orig.getDesc() << "\"\n";
    return 0;
}
