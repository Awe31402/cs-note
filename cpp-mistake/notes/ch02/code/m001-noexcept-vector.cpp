// 筆者補充：move 建構子沒標 noexcept 時，vector 擴容會改用「複製」。
#include <cstdio>
#include <vector>

static int copies, moves;

template <bool NoExcept>
struct Item {
    Item() = default;
    Item(const Item&) { ++copies; }
    Item(Item&&) noexcept(NoExcept) { ++moves; }
};

template <bool NoExcept> void run(const char* name) {
    copies = moves = 0;
    std::vector<Item<NoExcept>> v;
    for (int i = 0; i < 1000; ++i) v.emplace_back();   // 會擴容好幾次
    std::printf("%-22s 擴容時 copy=%4d  move=%4d\n", name, copies, moves);
}

int main() {
    run<false>("Item(Item&&)");
    run<true>("Item(Item&&) noexcept");
}
