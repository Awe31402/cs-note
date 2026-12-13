# Mistake 16：沒有用 tuple（Failing to use tuples）

> 原書：Ch3 §3.7（Part 1 Modern C++ ／ 第 3 章 Better modern C++: General programming）｜分類：有效性｜最低標準：C++11（`std::get<型別>` 要 C++14，結構化繫結要 C++17）

要把「名字、年齡、GPA」綁在一起，傳統做法是寫一個 `struct`。原書認為對只在少數地方用到的小資料包來說，寫 `struct` 太重了，`using Student = std::tuple<std::string, int, double>;` 一行就好，連建構子都不用寫。代價是欄位**沒有名字**，只能用索引 `std::get<0>(s)` 取。原書自己也點出一個嚴重缺點：欄位一樣的兩個 tuple 別名**是同一個型別**，編譯器分不出學生和員工。

---

## 1. 基本概念

> "The std::tuple template provides a means for declaring a structure with multiple instance variables of differing types by enumerating their types; they have no user-supplied names." — Ch3 §3.7 Mistake 16 / Solution

| 工具 | 欄位數 | 取值 | 標準 |
| --- | --- | --- | --- |
| `std::pair<A, B>` | 2 | `.first`、`.second` | C++98 |
| `std::tuple<A, B, C…>` | 任意 | `std::get<索引>(t)` | C++11 |
| `std::get<型別>(t)` | — | 型別在 tuple 裡只出現一次時可用 | C++14 |
| `std::tie(a, b) = t;` | — | 拆到已經存在的變數 | C++11 |
| `auto [a, b, c] = t;` | — | 結構化繫結（Mistake 17） | C++17 |

- **POD（plain old data）**：原書用來指「只有資料、沒有行為的簡單結構」。嚴格來說，C++ 的 POD 是「trivial 且 standard-layout」的型別；有 `std::string` 成員或自訂建構子的 `Student` 都不算 POD（4.1 註記）。

---

## 2. 錯誤長什麼樣（全景）

![小資料包：struct 還是 std::tuple？](figs/m016-struct-vs-tuple.png)

對照表左欄是 `struct`，右欄是 `tuple`。tuple 省掉的主要是定義那一行（綠色），代價是取值沒有名字、寫錯索引不一定被擋、兩個同樣欄位的別名變成同一個型別（紅色）。大小一樣，拆開的寫法也一樣。

**怎麼認出來**（原書的問題）：
- 很多只在一兩個地方用到、只有幾個欄位的小 `struct`。
- 為了回傳兩三個值，用了輸出參數（`void f(int& out1, int& out2)`），見 Mistake 85。

**怎麼認出來**（筆者補充：tuple 用過頭）：
- 程式碼裡到處是 `std::get<2>(x)`，讀的人得回頭查第 2 欄是什麼。
- 好幾個 `using X = std::tuple<…>` 欄位型別完全一樣。

### 2.1 相關語言規則地圖

```text
C++98  std::pair
C++11  std::tuple、std::tie、std::make_tuple          ---- 本篇主角
C++14  std::get<型別>(t)
C++17  結構化繫結 auto [a, b] = t；CTAD：std::tuple t{1, 2.0}   ---- Mistake 17
C++20  aggregate 的指定初始化 {.name = …}：struct 也變得很好寫
```

---

## 3. 判斷與修正流程

入口：要把幾個值綁在一起

```text
要把幾個值綁在一起 ->
    是函式回傳多個值？
        是 -> 回傳 tuple（或 pair），呼叫端用 auto [a, b] = f(); 拆開      ## 4.3
    資料會在很多函式之間傳來傳去、欄位有明確意義？（重點關注）
        是 -> 寫 struct；aggregate 不用寫建構子，成本很低                   ## 4.4
            有另一種資料欄位型別一模一樣嗎？
                有 -> 一定要 struct，tuple 別名會變成同一型別               ## 4.4
    只在函式內部、或在泛型程式碼裡暫時打包？
        是 -> tuple 很適合
    用 tuple 了，取值到處是 get<N>？-> 改用結構化繫結（Mistake 17）
```

---

## 4. 詳細分析

### 4.1 Problem：每個小資料包都寫一個 struct（Listing 3.14）

> "This approach has worked for years, but in the case of plain old data (POD) in particular, it is often overkill, primarily when the structure is used in only a few places." — Ch3 §3.7 Mistake 16 / Problem

```cpp
// 原書 Listing 3.14（註解是筆者加的）
struct Student {
    std::string name;
    int age;
    double gpa;
    // 原書覺得建構子是必要的負擔
    Student(const std::string& n, int a, double g) : name(n), age(a), gpa(g) {}
};
// 其他類似的資料包
struct Employee {};
struct Teacher {};
struct Admin{};
int main() {
    Student s("Susan", 23, 3.85);
    // 用欄位名字取值：原書也承認這是優點
    std::cout << "student " << s.name << ", " << s.age << " years old, carries a "
          << s.gpa << '\n';
    return 0;
}
```

> 📝 **筆者註記**：`Student` 有 `std::string` 成員和自訂建構子，不是 C++ 標準意義上的 POD（`std::is_pod` 會是 `false`）。原書的 POD 應理解成「只有資料的簡單結構」。另外，建構子其實**不必要**：拿掉它，`Student` 就是 aggregate，可以直接寫 `Student s{"Susan", 23, 3.85};`（4.4）。

### 4.2 Analysis：重複又分散

> "However, the duplication of similar code and the burden of writing each new POD makes this approach tedious and error-prone." — Ch3 §3.7 Mistake 16 / Analysis

### 4.3 Solution：`std::tuple`（Listing 3.15）

> "The initialization of an instance looks precisely like the structure version but without having to provide a constructor—another time and clutter savings device." — Ch3 §3.7 Mistake 16 / Solution

```cpp
// 原書 Listing 3.15（註解是筆者加的）
// 一行定義，不用建構子
using Student = std::tuple<std::string, int, double>;
int main() {
    Student s("Susan", 23, 3.85);
    // 缺點：沒有名字，用索引取值
    std::cout << "student " << std::get<0>(s) << ", " << std::get<1>(s)
        << " years old, carries a " << std::get<2>(s) << '\n';
    return 0;
}
```

原書另外提到兩種用法：

- 把 tuple 做成樣板別名：`template <typename T1, typename T2, typename T3> using Student = std::tuple<T1, T2, T3>;`
- **回傳多個值**：用 tuple 取代輸出參數。

> "There is one significant caveat here: if a Student and an Employee are defined identically, they are the same type." — Ch3 §3.7 Mistake 16 / Solution

> 📝 **筆者註記**：樣板化的 `Student<T1, T2, T3>` 只是 `std::tuple<T1, T2, T3>` 換個名字，任何三欄 tuple 都是「Student」，名字反而誤導。筆者不建議這樣用。

### 4.4 實測：tuple 的代價

*(筆者補充)*

```cpp
// notes/ch03/code/m016-tuple.cpp（節錄）
// aggregate：不寫建構子
struct StudentS2 { std::string name; int age; double gpa; };
StudentS2 s2{"Susan", 23, 3.85};
// C++20 指定初始化
StudentS2 s3{.name = "Susan", .age = 23, .gpa = 3.85};

using Student  = std::tuple<std::string, int, double>;
using Employee = std::tuple<std::string, int, double>;
void enroll(const Student& s) { /* … */ }
Employee boss("Bob", 50, 0.0);
// 編譯器不擋：老闆被註冊成學生
enroll(boss);

// 回傳多個值：tuple 真正好用的地方
std::tuple<int, int> divmod(int a, int b) { return {a / b, a % b}; }
auto [q, r] = divmod(17, 5);
```

```text
$ g++ -std=c++20 -Wall -Wextra m016-tuple.cpp -o x && ./x      # g++ 11.4
struct: Susan 23 3.85
tuple : Susan 23 3.85
tuple : Susan（C++14：用型別取）
Student 和 Employee 同型別？true
enroll Bob
sizeof(StudentS2)=48 sizeof(Student tuple)=48
divmod(17, 5) = 3, 2
```

再看三種寫錯的情況：

```text
$ g++ -std=c++20 -DOVERLOAD m016-tuple.cpp      # 想為 Employee 另寫一個 enroll 多載
error: redefinition of ‘void enroll(const Employee&)’

$ g++ -std=c++20 -Wall -Wextra -DWRONG_INDEX m016-tuple.cpp && ./x | tail -1
gpa?=23                                         # int gpa = std::get<1>(t); 想拿 gpa 卻拿到 age，零警告

$ g++ -std=c++20 -DOUT_OF_RANGE m016-tuple.cpp  # std::get<3>(t)
error: static assertion failed: tuple index must be in range
```

索引**超出範圍**會被擋，但索引**寫錯成另一個合法值**不會；欄位名字（`s.agee`）寫錯則一定會被擋。結論：tuple 適合「回傳多個值」和函式內部的暫時打包；會到處傳的資料，aggregate `struct` 的成本其實很低，又有名字和獨立的型別。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| `std::tuple` | 固定個數、各自型別的值打包在一起，欄位沒有名字 |
| `std::get<N>(t)` | 取 tuple 的第 N 欄（從 0 開始），N 要在編譯期知道 |
| `std::pair` | 只有兩欄的 tuple，欄位叫 `first`、`second` |
| `std::tie` | 建一個參考組成的 tuple，用來把 tuple 拆到既有變數 |
| aggregate | 沒有自訂建構子、成員都 public 的 struct，可用 `{…}` 直接初始化 |
| POD | 嚴格定義是 trivial 且 standard-layout 的型別；原書泛指「只有資料的結構」 |
| 強型別（strong type） | 欄位一樣但意義不同的資料，用不同型別讓編譯器分辨 |

---

## 6. 重點整理

**原書 Recommendations**
- 簡單的結構（通常是 POD）用 `std::tuple`，寫起來和讀起來都簡單。
- 可以考慮把 tuple 做成樣板，讓它更通用。
- 用 tuple 回傳多個值。

**筆者實務補充**
- 欄位一樣的 tuple 別名是同一個型別：學生、員工會被混用，連多載都寫不出來。這種資料用 `struct`。
- aggregate `struct` 不用寫建構子，`{…}` 或 C++20 `{.name = …}` 就能初始化，成本跟 tuple 差不多，還有欄位名字。
- `get<1>` 寫成 `get<2>` 不一定被擋。俗話：沒寫名字的便當盒，拿錯了也不知道。

- **See also**：[Mistake 85](../ch11/m085-using-output-parameters.md)（不要用輸出參數）、[Mistake 12](m012-using-typedef.md)（`using` 別名）、[Mistake 17](m017-not-using-structured-binding.md)（結構化繫結）。
- **所以呢**：`std::get<0>(s)` 很難讀；下一篇 [Mistake 17](m017-not-using-structured-binding.md) 用 `auto [name, age, gpa] = s;` 幫每一欄取名字。
