// typedef vs using：一般別名一樣，樣板別名只有 using 做得到
#include <iostream>
#include <map>
#include <string>
#include <type_traits>
#include <vector>

typedef int (*MathFunction1)(int, int);        // 原書 Listing 3.6：名字夾在中間
using MathFunction2 = int (*)(int, int);       // 原書 Listing 3.7：名字在左、定義在右

typedef unsigned int age1;
using age2 = unsigned int;

// 樣板別名：typedef 寫不出來
template <typename V>
using Dict = std::map<std::string, V>;

// C++11 以前只能這樣繞：包在 struct 裡
template <typename V>
struct OldDict { typedef std::map<std::string, V> type; };

#ifdef TYPEDEF_TEMPLATE
template <typename V> typedef std::map<std::string, V> Dict2;   // typedef 不能是樣板：編不過
#endif

int add(int a, int b) { return a + b; }
int sub(int a, int b) { return a - b; }

int main() {
    MathFunction2 f = add;
    std::cout << "Result of addition: " << f(5, 3) << '\n';
    f = sub;
    std::cout << "Result of subtraction: " << f(5, 3) << '\n';

    std::cout << std::boolalpha
              << "MathFunction1 和 MathFunction2 是同一型別？" << std::is_same_v<MathFunction1, MathFunction2> << '\n'
              << "age1 和 age2 是同一型別？" << std::is_same_v<age1, age2> << '\n';

    Dict<int> ages{{"Ann", 30}};
    OldDict<int>::type ages_old{{"Bob", 40}};      // 舊寫法：要多寫 ::type（在樣板裡還要加 typename）
    std::cout << "Dict<int> 和 OldDict<int>::type 一樣？" << std::is_same_v<Dict<int>, OldDict<int>::type> << '\n';
}
