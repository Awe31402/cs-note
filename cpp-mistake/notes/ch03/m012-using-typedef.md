# Mistake 12：還在用 `typedef`（Using typedef）

> 原書：Ch3 §3.3（Part 1 Modern C++ ／ 第 3 章 Better modern C++: General programming）｜分類：可讀性、有效性｜最低標準：C++11

幫型別取別名本來是為了好讀，但 `typedef` 的語法是從 C 繼承來的：**新名字夾在定義中間**，函式指標的時候尤其難找。C++11 的 `using 新名字 = 原本型別;` 把名字固定放在最左邊，讀起來像指定運算。而且 `using` 能做 `typedef` 做不到的事：樣板別名。

---

## 1. 基本概念

> "This keyword follows a more intuitive approach, where the alias name is on the left-hand side and its definition is on the right-hand side." — Ch3 §3.3 Mistake 12 / Solution

| 寫法 | 例子 | 能當樣板？ | 標準 |
| --- | --- | --- | --- |
| `typedef 原型別 新名字;` | `typedef unsigned int age;` | **不能** | C／C++98 |
| `using 新名字 = 原型別;`（別名宣告） | `using age = unsigned int;` | 能 | C++11 |
| 樣板別名（alias template） | `template <class V> using Dict = std::map<std::string, V>;` | 本身就是樣板 | C++11 |
| `using namespace X;`（using 指示詞，**不同的東西**） | `using namespace std;` | — | C++98 |

`using` 這個關鍵字有好幾種用法，本篇推薦的是「別名宣告」；原書在本篇結尾順便警告的 `using namespace std;` 是完全不同的功能（4.4）。

---

## 2. 錯誤長什麼樣（全景）

![新名字在哪裡？typedef 把它藏在中間，using 固定放在最左邊](figs/m012-typedef-vs-using.png)

紅色是新的型別名字。`typedef` 的寫法裡，它的位置跟著原型別的語法跑：一般型別在最右邊，函式指標在括號中間。`using` 永遠在 `=` 左邊。最後一組是樣板別名：`typedef` 根本寫不出來（4.3 實測）。

**怎麼認出來**：
- 程式碼裡出現 `typedef`，特別是函式指標：`typedef int (*MathFunction)(int, int);`
- 為了做「帶參數的別名」，包一層 `struct` 再取 `::type`：`template <class V> struct OldDict { typedef std::map<std::string, V> type; };`
- 檔案開頭有 `using namespace std;`（另一個問題，4.4）。

### 2.1 相關語言規則地圖

```text
C／C++98  typedef                           ---- Listing 3.6
C++98     using namespace / using 宣告       ---- 跟別名無關的另一種 using
C++11     別名宣告 using X = …、樣板別名      ---- 本篇主角
C++14     標準函式庫大量提供 _t 別名（std::remove_reference_t<T>）
```

---

## 3. 判斷與修正流程

入口：看到 `typedef`

```text
看到 typedef ->
    改寫成 using 名字 = 原型別;（行為完全一樣）                     ## 4.3
    這個 typedef 是包在 struct 裡、為了做「帶參數的別名」嗎？（重點關注）
        是 -> 改成樣板別名 template <class T> using X = …;           ## 4.3
            使用端的 typename …::type 也可以一起拿掉
看到 using namespace std; ->
    在標頭檔裡？-> 一定拿掉（會傳染給所有 include 它的檔案）          ## 4.4
    在 .cpp 的全域範圍？-> 拿掉，寫 std:: 或只 using 需要的名字       ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：名字藏在定義裡（Listing 3.6）

> "What is not apparent is that the alias name is embedded in the definition. This situation is neither obvious nor intuitive." — Ch3 §3.3 Mistake 12 / Problem

```cpp
// 原書 Listing 3.6（節錄，註解是筆者加的）
// 新名字 MathFunction 夾在 int (* 和 )(int, int) 中間
typedef int (*MathFunction)(int, int);
int add(int a, int b) { return a + b; }
int sub(int a, int b) { return a - b; }
int main() {
    // 用起來就跟一般型別一樣
    MathFunction f = add;
    std::cout << "Result of addition: " << f(5, 3) << std::endl;
    f = sub;
    std::cout << "Result of subtraction: " << f(5, 3) << std::endl;
}
```

### 4.2 Analysis：從 C 繼承來的怪語法

> "If the new type were to be based on a built-in type (e.g., an int), the readability would still be strange, as the source type precedes the target type, which is the opposite of what we intuitively expect." — Ch3 §3.3 Mistake 12 / Analysis

`typedef unsigned int age;`：先寫原型別、最後才寫新名字。這跟一般「宣告變數」的語法是一樣的（`unsigned int age;` 加上 `typedef` 就變成型別別名），所以函式指標的別名就跟函式指標變數一樣難讀。

### 4.3 Solution：`using 新名字 = 原型別;`（Listing 3.7）

> "This similarity suggests two things: first, using an aliased type is the same as a typedef version, and second, there is no reason to continue using typedef aliases." — Ch3 §3.3 Mistake 12 / Solution

```cpp
// 原書 Listing 3.7（節錄，註解是筆者加的）
// 名字在左、定義在右，像指定運算
using MathFunction = int (*)(int, int);
// main 完全不用改
```

> 📝 **筆者註記（原書勘誤）**：Listing 3.7 的標題寫 "Using typedef to alias a type"，應為 "Using using"；`add` 裡多了一個字元：`return a + b;q`，原樣編不過。

實測兩種寫法產生的是**同一個型別**，以及只有 `using` 能做的樣板別名 *(筆者補充)*：

```cpp
// notes/ch03/code/m012-using.cpp（節錄）
typedef int (*MathFunction1)(int, int);
using MathFunction2 = int (*)(int, int);

// 樣板別名：typedef 寫不出來
template <typename V>
using Dict = std::map<std::string, V>;

// C++11 以前只能這樣繞：包在 struct 裡，用的時候要寫 ::type
template <typename V>
struct OldDict { typedef std::map<std::string, V> type; };
```

```text
$ g++ -std=c++20 -Wall -Wextra m012-using.cpp -o x && ./x      # g++ 11.4
Result of addition: 8
Result of subtraction: 2
MathFunction1 和 MathFunction2 是同一型別？true
age1 和 age2 是同一型別？true
Dict<int> 和 OldDict<int>::type 一樣？true

$ g++ -std=c++20 -DTYPEDEF_TEMPLATE m012-using.cpp      # template <typename V> typedef …
error: template declaration of ‘typedef’
```

這就是原書說的「沒有任何情況 `using` 比較差」：一般別名兩者等價，樣板別名只有 `using` 做得到。

### 4.4 順帶：不要 `using namespace std;`

> "The std (standard) namespace is rather large and includes many identifiers. If global inclusion is used, the chances of your code having an identically named identifier are high." — Ch3 §3.3 Mistake 12 / Solution

*(筆者補充)* 一個很常見的撞名：自己定義一個全域的 `count`。

```cpp
// notes/ch03/code/m012-using-namespace.cpp
#include <algorithm>
using namespace std;
// 自己的全域計數器……但 <algorithm> 裡有 std::count
int count = 0;
int main() {
    ++count;
}
```

```text
$ g++ -std=c++20 m012-using-namespace.cpp      # g++ 11.4
error: reference to ‘count’ is ambiguous
note: candidates are: ‘… std::count(_ExecutionPolicy&&, …)’
note:                 ‘… std::count(_IIter, _IIter, const _Tp&)’
note:                 ‘int count’
```

> 📝 **筆者註記**：原書說撞名「might result in undefined behavior」。比較常見的結果是像上面這樣**編譯錯誤**（ambiguous），或是多載決議**悄悄選到另一個函式**（行為改變，但不是標準意義上的 UB）。更麻煩的是：今天編得過，換一版標準函式庫多了一個同名函式，明天就編不過了。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 型別別名（type alias） | 幫既有型別取的另一個名字，兩者是同一個型別 |
| `typedef` | C 繼承來的型別別名語法 |
| 別名宣告（alias declaration） | `using X = T;`，C++11 |
| 樣板別名（alias template） | `template <class T> using X = …;`，帶參數的型別別名 |
| using 指示詞（using directive） | `using namespace X;`，把整個命名空間的名字搬進來 |
| 函式指標（function pointer） | 指向函式的指標，例如 `int (*)(int, int)` |

---

## 6. 重點整理

**原書 Recommendations**
- 一律用 `using` 取代 `typedef`；沒有任何情況 `using` 比較差。
- 既有程式碼裡的 `typedef` 也換成 `using`。
- 讀程式碼的人值得你多花這點力氣。
- 不要在程式碼裡寫全域的 `using namespace std;`。

**筆者實務補充**
- `using` 能寫樣板別名（`template <class V> using Dict = …`），`typedef` 寫不出來，只能包 `struct` 取 `::type`。
- `using namespace std;` 的撞名多半是**編譯錯誤**或**悄悄換了函式**；在標頭檔裡寫最糟，會傳染給每個 include 它的檔案。俗話：名字掛在門口，一眼就找得到。

- **See also**：[Mistake 11](m011-not-using-type-inference-for-variables.md)（`auto`：連別名都不用取）、[Mistake 19](../ch04/m019-using-global-namespace-enums.md)（命名空間與 `enum` 撞名）。原書本節沒有列 See also。
- **所以呢**：型別名字整理好了；下一篇 [Mistake 13](m013-writing-common-algorithms.md) 叫你連常見的演算法都不要自己寫。
