// 用了被禁止／被藏起來的賦值，比較錯誤訊息
class OldStyle {
    int v = 0;
    OldStyle& operator=(const OldStyle&);
public:
    OldStyle() {}
    void self_assign(const OldStyle& o) { *this = o; }   // 類別自己用得到（private），連結時才爆
};
class NewStyle {
    int v = 0;
public:
    NewStyle() = default;
    NewStyle& operator=(const NewStyle&) = delete;
};
int main() {
#ifdef OUTSIDE
    OldStyle a, b; a = b;
    NewStyle c, d; c = d;
#else
    OldStyle a, b; a.self_assign(b);
#endif
}
