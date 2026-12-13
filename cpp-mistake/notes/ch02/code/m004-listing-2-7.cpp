// 原書 Listing 2.7 原樣（⚠ 少了一個冒號，編不過）
#include <vector>
class Container {
private:
    std::vector<int> values;
    Container& operator=(const Container& o);
public:
    Container() {}
    Container(const Container& o) values(o.values) {}
    void add(int n) { values.push_back(n); }
};
int main() {
    Container c1;
    c1.add(42);
    Container c2(c1);
}
