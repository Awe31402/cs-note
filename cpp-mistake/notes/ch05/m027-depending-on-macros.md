# Mistake 27：依賴巨集（Depending on macros）

> 原書：Ch5 §5.2（Part 2 Transitional C++ ／ 第 5 章 C idioms）｜分類：正確性、可讀性、有效性，有時影響效能｜最低標準：C++11（`constexpr`）；`std::numbers`、`std::source_location` 要 C++20

`#define` 是在編譯**之前**，由前置處理器（preprocessor）做的純文字替換。它不懂型別、不懂運算順序、不管命名空間。`#define SQUARE(n) n * n` 看起來像函式，但 `SQUARE(n + 1)` 會變成 `n + 1 * n + 1`。`#define FALSE 0` 看起來像布林，其實只是 `int`。C++ 幾乎每一種巨集用法都有替代品：`constexpr` 常數、函式模板、`bool`、`std::source_location`。編譯器看得到它們，出錯時就會講話。

---

## 1. 基本概念

> "The single-most-apparent problem with macros is that they are substituted into the code before any compilation occurs; the preprocessor does a textual substitution where they are found and inserts the literal macro definition at that point." — Ch5 §5.2 Mistake 27 / Analysis

| 巨集的用途 | 巨集寫法 | C++ 替代 |
| --- | --- | --- |
| 有名字的常數 | `#define PI 3.1415927` | `constexpr double PI = std::numbers::pi;` |
| 像函式的計算 | `#define SQUARE(n) n * n` | `template <typename T> constexpr T square(T n)` |
| 少打字 | `#define FOR(a, b) for (i = a; i < b; ++i)` | 直接寫 `for`；或 range-for、`std::views::iota` |
| 布林 | `#define FALSE 0`、`#define TRUE !FALSE` | `bool`、`true`、`false` |
| 檔名／行號 | `__FILE__`、`__LINE__` | `std::source_location::current()`（C++20） |
| 一組常數 | 一串 `#define RED 0` | `enum class`（[Mistake 19](../ch04/m019-using-global-namespace-enums.md)） |

- 巨集**還是合理**的地方：include guard（或 `#pragma once`）、條件編譯（`#ifdef _WIN32`）、`assert`、需要 `#x`（字串化）或 `a##b`（接名字）的時候。
- **看展開結果**：`g++ -E -P x.cpp` 印出前置處理後的程式碼。

---

## 2. 錯誤長什麼樣（全景）

![巨集展開後的樣子](figs/m027-expansion.png)

Listing 5.3 的四個巨集，展開後每一個都跟想像的不一樣。第三列最可怕：`++n * ++n` 在同一個運算式裡改了 `n` 兩次，是未定義行為，**g++ 印 25、clang 印 20**。

**怎麼認出來**：
- `#define` 後面接數字、字串或運算式。
- 名字全大寫、帶參數的 `FOO(x)`，而且參數在定義裡出現不只一次。
- 巨集的結尾有 `;`，或包了半個語法結構（`for (…)`、`if (…) {`）。
- 錯誤訊息指到一行 `#define`，旁邊寫 `note: in expansion of macro`。

### 2.1 相關語言規則地圖

```text
C／C++98  #define、#ifdef、__FILE__／__LINE__、inline 函式、const 常數
C++11     constexpr、enum class、static_assert
C++14     constexpr 函式可以有迴圈和區域變數
C++17     ++ 一個 bool 變成錯誤；inline 變數；if constexpr（取代不少 #ifdef）
C++20     std::numbers、std::source_location、consteval、模組（import 不吃外面的巨集）
```

---

## 3. 判斷與修正流程

入口：想寫一個 `#define`

```text
想寫 #define ->
    是常數？-> constexpr 變數；數學常數用 std::numbers                ## 4.3
    是一組相關的常數？-> enum class
    像函式？-> constexpr 函式／函式模板                               ## 4.4
        一定要用巨集？（重點關注）
            每個參數加括號、整體加括號：((n) * (n))
            參數還是會被算好幾次 -> 不要傳有副作用的東西（++n、f()）  ## 4.4
    少打字？-> 不要；直接寫出來
    要檔名／行號？-> std::source_location                              ## 4.4
    條件編譯、include guard、assert -> 巨集可以，但把不同的程式碼搬進函式
```

---

## 4. 詳細分析

### 4.1 Problem：常數、函式、迴圈、布林都用巨集（Listing 5.3）

> "Further, macros can reduce coding effort by defining a significant portion of the repetitive code in one symbol." — Ch5 §5.2 Mistake 27 / Problem

```cpp
// 原書 Listing 5.3（註解是筆者加的）
// 沒有型別的常數
#define PI 3.1415927
// 參數沒加括號
#define SQUARE(n) n * n
// 結尾多一個分號：迴圈本體是空的
#define FOR(a, b) for (i = a; i < b; ++i);
// 只是 int
#define FALSE 0
#define TRUE !FALSE
int main() {
    int n = 3;
    std::cout << SQUARE(n) << '\n';
    std::cout << SQUARE(n + (n - 1)) << '\n';
    std::cout << SQUARE(++n) << '\n';
    int i;
    FOR(0, 10)
        std::cout << i << '\n';
    int truth = FALSE;
    // 想「切換」真假，其實是 0 → 1 → 2
    ++truth;
    ++truth;
    if (truth == FALSE)
        std::cout << "smooth\n";
    else
        std::cout << "dismay\n";
    return 0;
}
```

### 4.2 Analysis：編譯器看到的不是你寫的

> "What is compiled is different from what was written." — Ch5 §5.2 Mistake 27 / Analysis

```text
$ g++ -E -P m027-listing-5-3.cpp | tail       # 前置處理後（節錄）
    std::cout << n * n << '\n';
    std::cout << n + (n - 1) * n + (n - 1) << '\n';
    std::cout << ++n * ++n << '\n';
    int i;
    for (i = 0; i < 10; ++i);
```

> 📝 **筆者註記**：
> - 原書說 `PI`「has no specific type. It would often default to double」。其實 `3.1415927` 這個字面值**一定**是 `double`（`float` 要寫 `3.14f`）。巨集真正的問題是它沒有範圍、不受命名空間管，而且除錯器裡看不到 `PI` 這個名字。
> - `SQUARE(++n)` 原書說「n is 5 after squaring」。`n` 確實會變成 5，但乘出來的結果**沒有規定**：`++n * ++n` 是未定義行為，本機 g++ 印 25、clang 印 20（4.4）。

### 4.3 Solution：用 C++ 功能取代（Listing 5.4）

> "These errors are resolved using C++ language features, which ensures the compiler is involved at every step and emits an error when usage is wrong." — Ch5 §5.2 Mistake 27 / Solution

```cpp
// 原書 Listing 5.4（註解是筆者加的）
// 有名字、有型別的常數
const double PI = 3.1415927;
// 編譯器推導 T
template <typename T>
T square(T n) {
    return n * n;
}
int main() {
    int n = 3;
    std::cout << square(n) << '\n';
    // 參數先算好（5）再傳進去：25
    std::cout << square(n + (n - 1)) << '\n';
    // n 只加一次：16
    std::cout << square(++n) << '\n';
    // i 只活在迴圈裡
    for( int i = 0; i < 10; ++ i)
        std::cout << i << '\n';
    bool truth = false;
    // 真正的切換
    truth = !truth;
    truth = !truth;
    if (truth == false)
        std::cout << "smooth\n";
    else
        std::cout << "dismay\n";
    return 0;
}
```

> 📝 **筆者註記**：
> - 原書正文說「Modern C++ gives us the constexpr form」，程式碼卻寫 `const double PI = 3.1415927;`，而且 `PI` 從頭到尾沒用到（clang 會出 `-Wunused-const-variable`）。建議寫 `constexpr double PI = std::numbers::pi;`（[Mistake 24](../ch04/m024-using-awkward-constants.md)）。
> - `square` 也可以加 `constexpr`，這樣 `static_assert(square(4) == 16);` 在編譯期就能檢查。

### 4.4 實測

*(筆者補充)* `notes/ch05/code/m027-listing-5-3.cpp`、`m027-listing-5-4.cpp`（原書程式，只加 `#include`）：

```text
$ g++ -std=c++20 -Wall -Wextra m027-listing-5-3.cpp -o x && ./x | tr '\n' ' '    # g++ 11.4
warning: operation on ‘n’ may be undefined [-Wsequence-point]
9 11 25 10 dismay
$ clang++ -std=c++20 -Wall -Wextra m027-listing-5-3.cpp -o x && ./x | tr '\n' ' '  # clang 14
warning: multiple unsequenced modifications to 'n' [-Wunsequenced]
9 11 20 10 dismay
$ g++ -std=c++20 -Wall -Wextra m027-listing-5-4.cpp -o x && ./x | tr '\n' ' '     # 零警告
9 25 16 0 1 2 3 4 5 6 7 8 9 smooth
```

1. **`FOR` 的空迴圈沒有任何警告**：分號藏在巨集裡，g++ 和 clang 都不出聲（`-Wempty-body` 對巨集展開不報）。
2. **加了括號也不夠**（`m027-macros.cpp`）：`#define SQUARE2(n) ((n) * (n))` 修好了運算順序，但參數還是算兩次：

```text
$ g++ -std=c++20 -Wall -Wextra m027-macros.cpp -o x && ./x
SQUARE2(n + (n - 1)) = 25
SQUARE2(next_value()) = 2, calls = 2      # next_value() 被呼叫兩次，1*2
square(next_value())  = 1, calls = 1
PI = 3.14159
LIMIT 不管 namespace：b 裡也看得到 LIMIT = 10
std::max(1, 2) = 2
truth = true
m027-macros.cpp:62 source_location 取代 __FILE__/__LINE__
```

3. **巨集不管命名空間**（`-DSCOPE`）：`namespace a` 裡的 `#define LIMIT 10`，把 `namespace b` 裡的 `int LIMIT = 20;` 換成 `int 10 = 20;`：`error: expected unqualified-id before numeric constant`。
4. **撞名**（`-DMAX_MACRO`，模擬 `<windows.h>` 的 `max` 巨集）：`std::max(1, 2)` 被展開，`error: expected unqualified-id before ‘(’ token`，`note: in expansion of macro ‘max’`。常見的解法是寫 `(std::max)(1, 2)`，或在 include 前 `#define NOMINMAX`。
5. **`++` 一個 `bool`**（`-DBOOL_INC`）：C++17 起是錯誤：`use of an operand of type ‘bool’ in ‘operator++’ is forbidden in C++17`。C++14 只是 `-Wdeprecated` 警告，而且 `++` 兩次還是 `true`，不會切換。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 前置處理器（preprocessor） | 編譯前跑的文字替換程式，處理 `#include`、`#define`、`#ifdef` |
| 類函式巨集（function-like macro） | 帶參數的 `#define F(x) …`，不是真的函式 |
| 未定義行為（UB） | 標準不規定結果；`++n * ++n` 就是一例 |
| `constexpr` | 可以在編譯期算出來的變數或函式 |
| `std::source_location` | C++20，在函式參數預設值拿到呼叫端的檔名、行號 |
| `-E -P` | g++／clang 只做前置處理，印出展開後的程式碼 |

---

## 6. 重點整理

**原書 Recommendations**
- 少用、最好不用巨集，程式才安全、可預測。
- 用 C++ 功能達到巨集想要的效果；編譯器能檢查，也會給看得懂的錯誤訊息。
- 只有既有程式碼需要條件編譯時才用巨集，而且把不同的部分搬進標頭檔的函式，再用條件編譯選函式。

**筆者實務補充**
- 懷疑巨集時就 `g++ -E -P` 看展開結果。
- 不得不寫類函式巨集時，參數和整體都加括號，而且絕不傳 `++n`、`f()` 這種有副作用的參數。
- 巨集不管命名空間：名字全大寫、加專案前綴（`MYLIB_LIMIT`），減少撞名。俗話：巨集是剪刀和漿糊，不是編譯器。

- **See also**：[Mistake 19](../ch04/m019-using-global-namespace-enums.md)（`enum class` 取代一串 `#define`）、[Mistake 24](../ch04/m024-using-awkward-constants.md)（`constexpr`、`std::numbers`）、[Mistake 30](m030-using-integers-for-boolean-values.md)（用 `int` 當布林）。原書本節沒有列 See also。
- **所以呢**：下一篇 [Mistake 28](m028-misunderstanding-null.md)：`NULL` 也是一個巨集，而它的問題要靠 `nullptr` 解決。
