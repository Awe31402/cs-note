// ⚠ 錯誤示範：只把 operator= 移到 private，卻忘了編譯器會自動產生複製建構子
// 改編自原書 Listing 9.4（補上標頭檔）
#include <iostream>
#include <string>

class ArtPiece {
private:
    int id;
    std::string description;

    // 開發者只把複製指定運算子藏進 private，以為就能禁止複製
    ArtPiece& operator=(const ArtPiece& o) {
        this->id = o.id;
        this->description = o.description;
        return *this;
    }

public:
    ArtPiece(int id, std::string d) : id(id), description(d) {}
    std::string getDesc() const { return description; }
};

int main() {
    ArtPiece ml(333, "Mona Lisa");
    ArtPiece ts(444, "The Scream");
    std::cout << ml.getDesc() << '\n';

    // ⚠ 編譯器偷偷產生預設複製建構子，直接偽造出一幅蒙娜麗莎！
    ArtPiece dup(ml);
    std::cout << dup.getDesc() << '\n';

    // dup = ts; // 這行會被 private operator= 擋下
    (void)ts;
    return 0;
}
