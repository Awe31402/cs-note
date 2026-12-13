// ⚠ 錯誤示範：只為了重用 move/offset 程式碼而讓 Horse 公開繼承 Square
// 對應原書 Ch7 §7.7 Mistake 48 Listing 7.11（補上標頭檔以便編譯）
#include <iostream>
#include <vector>

class Square {
private:
    double side;
    double offset;
public:
    Square(double side) : side(side), offset(0) {}
    virtual void move(int n) { offset += n * side; }
    double getOffset() { return offset; }
    double area() { return side * side; }
};

// ⚠ Horse 並非 Square，僅為重用 Square 的成員與 move() 而繼承
class Horse : public Square {
public:
    // ⚠ 把馬的身高 height 塞進 Square::side
    Horse(double height) : Square(height) {}
};

int main() {
    std::vector<Square*> squares;
    squares.push_back(new Square(1));
    squares.push_back(new Horse(15));

    // 注意：int 與 size_t 比較在 -Wall -Wextra 會觸發 -Wsign-compare
    for (int i = 0; i < squares.size(); ++i) {
        squares[i]->move(2);
        // ⚠ code smell：必須用 dynamic_cast 區分型別，避免對 Horse 呼叫無意義的 area()
        Horse* h = dynamic_cast<Horse*>(squares[i]);
        if (h) {
            std::cout << "Horse moved " << h->getOffset()
                << " meters ahead\n";
            // 語意荒謬的介面依然存在：Horse 竟可呼叫 area()
            std::cout << "  (absurd inherited Horse::area() = " << h->area() << ")\n";
        } else {
            std::cout << "Square moved to (" << squares[i]->getOffset()
                << ", " << squares[i]->getOffset() << ")\n";
            std::cout << "Square area is " << squares[i]->area() << '\n';
        }
    }
    // ⚠ 同原書 Listing 7.11 註記 ❺：動態配置物件未釋放（會洩漏記憶體）
    return 0;
}
