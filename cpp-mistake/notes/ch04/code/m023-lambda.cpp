// 獨立函式 vs functor vs lambda vs ranges 投影（projection）
#include <algorithm>
#include <functional>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

class Student {
    std::string name;
    int age;
    double gpa;
public:
    static inline int name_copies = 0;
    Student(const std::string& n, int a, double g) : name(n), age(a), gpa(g) {}
    std::string getName() const { ++name_copies; return name; }   // 原書：回傳副本
    const std::string& nameRef() const { return name; }          // 筆者：回傳參考
    int getAge() const { return age; }
    double getGpa() const { return gpa; }
};

bool by_name(const Student& s1, const Student& s2) { return s1.getName() < s2.getName(); }   // Listing 4.13

template <typename T>
struct Maximum {                                                  // Listing 4.14 的 functor
    T operator()(const std::vector<T>& vals) {
        T max = vals[0];                                          // ⚠ 空 vector：未定義行為
        for (const auto& v : vals)
            if (v > max) max = v;
        return max;
    }
};

void show(const char* tag, const std::vector<Student>& s) {
    std::cout << tag << "：";
    for (const auto& x : s) std::cout << x.nameRef() << ' ';
    std::cout << '\n';
}

int main() {
    std::vector<Student> s{{"Susan", 23, 3.85}, {"James", 24, 3.35}, {"Annette", 25, 3.75}, {"Wilson", 26, 3.8}};

    std::sort(s.begin(), s.end(), by_name);
    show("by_name 函式  ", s);
    std::cout << "  getName() 複製字串 " << Student::name_copies << " 次\n";

    std::sort(s.begin(), s.end(), [](const Student& a, const Student& b) { return a.getAge() > b.getAge(); });
    show("lambda 年齡大到小", s);

    // ranges + 投影：不用寫比較函式，只說「用哪個欄位比」
    std::ranges::sort(s, {}, &Student::getGpa);
    show("ranges 投影 GPA", s);
    std::ranges::sort(s, std::ranges::greater{}, &Student::nameRef);
    show("投影 名字 Z→A ", s);

    std::vector<int> book{3, 9, 6, 2 -1, 0, 8};                  // 原書原樣：2 -1 少了逗號
    std::cout << "原書 v 有 " << book.size() << " 個元素（第 4 個是 " << book[3] << "）\n";
    Maximum<int> f;
    std::cout << "functor 最大值=" << f(book)
              << "  accumulate+lambda=" << std::accumulate(book.begin(), book.end(), book[0], [](auto a, auto b) { return std::max(a, b); })
              << "  max_element=" << *std::max_element(book.begin(), book.end())
              << "  ranges::max=" << std::ranges::max(book) << '\n';

    // lambda 就是一個物件：捕捉的東西存在裡面
    int threshold = 5;
    auto above = [threshold](int x) { return x > threshold; };
    auto none = [](int x) { return x > 5; };
    std::cout << "sizeof(有捕捉一個 int 的 lambda)=" << sizeof(above) << "  sizeof(沒捕捉)=" << sizeof(none)
              << "  count_if(>5)=" << std::ranges::count_if(book, above) << '\n';
}
