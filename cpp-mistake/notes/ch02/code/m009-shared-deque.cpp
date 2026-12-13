// 原書 Listing 2.18（prev、next 都是 shared_ptr）vs 筆者修正版（prev 改 weak_ptr）
#include <cstdio>
#include <cstdlib>
#include <memory>

static int alive = 0;   // 目前還活著的 Node 數

namespace book {            // 原書 Listing 2.18
struct Node {
    Node(int value) : data(value) { ++alive; }
    ~Node() { --alive; }
    int data;
    std::shared_ptr<Node> prev;
    std::shared_ptr<Node> next;
};
class Deque {
    std::shared_ptr<Node> front, back;
public:
    void push_back(int value) {
        auto newNode = std::make_shared<Node>(value);
        if (back == nullptr) front = back = newNode;
        else { newNode->prev = back; back->next = newNode; back = newNode; }
    }
    long front_use_count() const { return front.use_count(); }
};
}

namespace fixed {           // prev 改成 weak_ptr：不算主人
struct Node {
    Node(int value) : data(value) { ++alive; }
    ~Node() { --alive; }
    int data;
    std::weak_ptr<Node> prev;
    std::shared_ptr<Node> next;
};
class Deque {
    std::shared_ptr<Node> front, back;
public:
    void push_back(int value) {
        auto newNode = std::make_shared<Node>(value);
        if (back == nullptr) front = back = newNode;
        else { newNode->prev = back; back->next = newNode; back = newNode; }
    }
    int back_prev_data() const {
        if (auto p = back->prev.lock()) return p->data;   // weak_ptr 要先 lock() 才能用
        return -1;
    }
    long front_use_count() const { return front.use_count(); }
};
}

int main(int argc, char** argv) {
    std::printf("sizeof(Node*)=%zu sizeof(unique_ptr)=%zu sizeof(shared_ptr)=%zu sizeof(weak_ptr)=%zu\n",
                sizeof(void*), sizeof(std::unique_ptr<int>), sizeof(std::shared_ptr<int>), sizeof(std::weak_ptr<int>));
    {
        book::Deque d;
        d.push_back(1); d.push_back(2); d.push_back(3);
        std::printf("[原書] front.use_count()=%ld，Deque 解構前 alive=%d\n", d.front_use_count(), alive);
    }
    std::printf("[原書] Deque 解構後 alive=%d  ← 應該是 0\n", alive);
    alive = 0;
    {
        fixed::Deque d;
        d.push_back(1); d.push_back(2); d.push_back(3);
        std::printf("[修正] front.use_count()=%ld，back->prev.lock()->data=%d\n", d.front_use_count(), d.back_prev_data());
    }
    std::printf("[修正] Deque 解構後 alive=%d\n", alive);

    if (argc > 1) {         // 很長的串列：解構是一層叫一層的遞迴
        long n = std::atol(argv[1]);
        { fixed::Deque d; for (long i = 0; i < n; ++i) d.push_back(int(i)); }
        std::printf("[修正] %ld 個節點解構完成\n", n);
    }
}
