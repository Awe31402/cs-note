// Mistake 35：vector 的幾個實測（筆者補充）
// -DRESIZE  : 沒有預設建構子時呼叫 resize
// -DDANGLE  : 擴充後還用舊指標
#include <array>
#include <iostream>
#include <string>
#include <vector>

struct Person {
    std::string name;
    int age;
    Person(const std::string& n, int a) : name(n), age(a) {}
};

int count_reallocs(std::size_t n, bool reserve) {
    std::vector<int> v;
    if (reserve) v.reserve(n);
    int reallocs = 0;
    const int* last = v.data();
    for (std::size_t i = 0; i < n; ++i) {
        v.push_back(static_cast<int>(i));
        if (v.data() != last) { ++reallocs; last = v.data(); }
    }
    return reallocs;
}

int main() {
    std::vector<Person> people;
    people.push_back({"Susan", 25});
    people.emplace_back("Annette", 32);
    std::cout << "back().name = " << people.back().name << ", size = " << people.size() << '\n';

    // 刪掉一個元素：不用自己做「無效」標記
    std::erase_if(people, [](const Person& p) { return p.age > 30; });
    std::cout << "erase_if 之後 size = " << people.size() << '\n';

    // capacity 怎麼長
    std::vector<int> v;
    std::cout << "capacity：";
    std::size_t cap = v.capacity();
    for (int i = 0; i < 100; ++i) {
        v.push_back(i);
        if (v.capacity() != cap) { cap = v.capacity(); std::cout << cap << ' '; }
    }
    std::cout << '\n';
    std::cout << "push_back 100 萬次，沒 reserve 換了 " << count_reallocs(1'000'000, false)
              << " 次記憶體；reserve 之後換了 " << count_reallocs(1'000'000, true) << " 次\n";

    // 大小固定、編譯期就知道：std::array
    std::array<int, 3> a{1, 2, 3};
    std::cout << "std::array size = " << a.size() << '\n';
    try {
        std::cout << a.at(3);
    } catch (const std::out_of_range& e) {
        std::cout << "a.at(3) → out_of_range\n";
    }

    std::vector<Person> others;
    others.reserve(5);
    std::cout << "reserve(5)：size = " << others.size() << ", capacity = " << others.capacity() << '\n';
#ifdef RESIZE
    others.resize(5);       // 要預設建構子
#endif
#ifdef DANGLE
    std::vector<int> w{1, 2, 3};
    int* p = &w[0];
    w.push_back(4);         // 可能換了一塊記憶體
    std::cout << "*p = " << *p << '\n';
#endif
    return 0;
}
