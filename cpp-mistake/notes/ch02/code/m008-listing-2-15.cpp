// 原書 Listing 2.15（⚠ 錯誤示範：複製了指標，同一塊 delete 兩次）
struct Buffer {
private:
    int* data;
public:
    Buffer() : data(new int[10]) {}
    ~Buffer() { delete[] data; }
};
int main() {
    Buffer* b1 = new Buffer();
    Buffer* b2 = b1;        // 複製指標：兩個人都以為自己是主人
    if (b1)
        delete b1;
    if (b2)                 // b2 不是 nullptr，檢查擋不住
        delete b2;          // double delete -> 未定義行為
    return 0;
}
