# Mistake 14：沒有用統一初始化（Not using uniform initialization）

> 原書：Ch3 §3.5（Part 1 Modern C++ ／ 第 3 章 Better modern C++: General programming）｜分類：正確性、可讀性、有效性（有時影響效能）｜最低標準：C++11（`auto x{…}` 的推導規則要 C++17）

C++ 從 C 繼承了 `int x = 5;`，又自己加了 `int x(5);`，每一種都只適用某些場合。C++11 的「統一初始化」用大括號 `{}`：容器可以一行建好，不用一個一個 `push_back`；而且大括號**不准窄化**（`double` 不能默默塞進 `int`）。不過大括號有一個有名的陷阱：型別有 `initializer_list` 建構子時，`{}` 會優先選它，`std::vector<int>{10}` 是「一個元素 10」，不是「十個元素」。

---

## 1. 基本概念

> "Uniform initialization uses braces to enclose the initialization value." — Ch3 §3.5 Mistake 14 / Solution

| 形式 | 例子 | 名稱 | 會擋窄化？ |
| --- | --- | --- | --- |
| `T x = v;` | `int count = v.size();` | 複製初始化（copy initialization） | 不會 |
| `T x(args);` | `std::vector<int> v(10, 1);` | 直接初始化（direct initialization） | 不會 |
| `T x{args};` | `std::vector<int> v{1, 2, 3};` | 直接串列初始化（direct-list-initialization） | **會** |
| `T x = {args};` | `std::vector<int> v = {1, 2, 3};` | 複製串列初始化（copy-list-initialization） | **會** |
| `T x{.a = 1}` | `Point pt{.x = 1, .y = 2};` | 指定初始化（designated initializer，C++20） | 會 |

- **窄化轉換（narrowing conversion）**：可能丟失資訊的隱含轉換，例如 `double`→`int`、`size_t`→`int`、`long`→`char`。
- **`std::initializer_list<T>`**：`{1, 2, 3}` 這種大括號串列在函式參數裡的型別。`std::vector` 等容器都有接受它的建構子。

---

## 2. 錯誤長什麼樣（全景）

![小括號和大括號，看起來差不多，結果可能完全不同](figs/m014-paren-vs-brace.png)

上半（黃色）是大括號的陷阱：`vector`、`string` 有 `initializer_list` 建構子，`{10, 1}` 就被當成「兩個元素」。中間兩列是大括號的好處：`int i = d;` 默默截斷，`int i{d};` 會被編譯器擋下來。最後兩列是 `auto` 搭配大括號的推導規則。

**怎麼認出來**（原書的問題）：
- 一串 `push_back` 只是為了放幾個固定的值。
- `int count = v.size();` 這種 `=` 初始化，型別不合也照樣編譯。

**怎麼認出來**（筆者補充的陷阱）：
- `std::vector<int> v{n};`：想要 `n` 個元素，結果只有一個。
- `auto x = {1};`：想要 `int`，結果是 `initializer_list<int>`。

### 2.1 相關語言規則地圖

```text
C++98  T x = v;  T x(args);  聚合初始化 T x = {…}（只限陣列和 aggregate）
C++11  統一初始化 T x{args}、initializer_list、窄化檢查          ---- 本篇主角
C++14  aggregate 也可以有 in-class initializer（Mistake 5）
C++17  auto x{42} 推導成 int（以前是 initializer_list），N3922
C++20  指定初始化 {.x = 1}、aggregate 也能用 (args) 初始化
```

---

## 3. 判斷與修正流程

入口：要初始化一個變數或容器

```text
初始化一個變數 ->
    容器、要放幾個固定的值？
        是 -> 大括號一行寫完：std::vector<int> v{0, 1, 2, 33, 42};        ## 4.3
    一般變數？
        是 -> 用 {}，型別不合（窄化）會被編譯器擋                          ## 4.4
            g++ 只給 warning？-> 加 -Werror=narrowing 或 -pedantic-errors   ## 4.4
    容器、要指定「個數」或「個數＋值」？（重點關注）
        是 -> 用小括號 v(10)、v(10, 1)；大括號會變成元素                  ## 4.4
    搭配 auto？
        auto x{v}  -> v 的型別（C++17）
        auto x = {v} -> initializer_list，通常不是你要的                  ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：只有 `push_back`（Listing 3.10）

> "The net result is that C++ code has multiple ways of initializing variables, and it adds a cognitive load to keep track of each in its proper context." — Ch3 §3.5 Mistake 14 / Problem

```cpp
// 原書 Listing 3.10（註解是筆者加的）
int main() {
    std::vector<int> v;
    // 有規律的值可以用迴圈
    for (int i = 0; i < 10; ++i)
        v.push_back(i);
    // 沒規律的值只能一個一個放
    v.push_back(33);
    v.push_back(42);
    // size_t -> int：默默窄化，-Wall -Wextra 都不警告
    int count = v.size();
    std::cout << "the vector has " << count << " elements\n";
    return 0;
}
```

### 4.2 Analysis：工具只有一種，問題看起來都一樣

> "If all you have is a push_back, then as you might guess, every initialization problem looks like a push_back problem." — Ch3 §3.5 Mistake 14 / Analysis

`int count = v.size();` 也是一個小問題：`size()` 回傳 `size_t`（無號、64 位元），塞進 `int` 是窄化。`-Wall -Wextra` 不會警告，要開 `-Wconversion` 才會：

```text
$ g++ -std=c++20 -Wconversion m014-brace-init.cpp      # g++ 11.4
warning: conversion from ‘std::vector<int>::size_type’ {aka ‘long unsigned int’} to ‘int’ may change value [-Wconversion]
```

### 4.3 Solution：大括號（Listing 3.11）

> "Uniform initialization uses one form to initialize any variable. This consistency makes reading and writing code more manageable." — Ch3 §3.5 Mistake 14 / Solution

```cpp
// 原書 Listing 3.11（註解是筆者加的）
int main() {
    // 容器：一行寫完
    std::vector<int> v {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 33, 42};
    // 一般變數：C++17 起推導成 size_t
    auto count {v.size()};
    std::cout << "the vector has " << count << " elements\n";
    return 0;
}
```

原書列出的其他好處：不同型別寫法一致、**擋窄化**、複雜資料結構好初始化（可查 designated initialization）、建構子和容器支援 `initializer_list`。

```text
$ g++ -std=c++20 -Wall -Wextra m014-brace-init.cpp -o x && ./x      # g++ 11.4，零警告
count1=12 count2=12 count2 是 size_t？true
...
Point{.x = 1, .y = 2} -> 1,2
```

> 📝 **筆者註記**：`auto count {v.size()};` 推導成 `size_t` 是 **C++17（N3922）** 的規則；C++11/14 的原始規則會推導成 `std::initializer_list<size_t>`（GCC 5 起把新規則當成缺陷修正，舊模式也套用）。原書沒提這個版本差異。

### 4.4 實測：擋窄化，以及 `initializer_list` 陷阱

**擋窄化**。注意 g++ 和 clang 的反應不一樣 *(筆者補充)*：

```cpp
// notes/ch03/code/m014-brace-init.cpp（-DNARROW 才編）
double d = 3.7;
// 默默變 3
int i1 = d;
// 窄化：標準說不合法
int i2{d};
// size_t -> int 也是窄化
int c3{v2.size()};
```

```text
$ g++ -std=c++20 -Wall -Wextra -DNARROW m014-brace-init.cpp      # g++ 11.4：只有 warning，照樣產生執行檔
warning: narrowing conversion of ‘d’ from ‘double’ to ‘int’ [-Wnarrowing]
warning: narrowing conversion of ‘v2.std::vector<int>::size()’ from ‘std::vector<int>::size_type’ {aka ‘long unsigned int’} to ‘int’ [-Wnarrowing]

$ clang++ -std=c++20 -DNARROW m014-brace-init.cpp      # clang 14：錯誤
error: type 'double' cannot be narrowed to 'int' in initializer list [-Wc++11-narrowing]
error: non-constant-expression cannot be narrowed from type 'std::vector::size_type' (aka 'unsigned long') to 'int' in initializer list [-Wc++11-narrowing]
```

g++ 的規則是：**常數**窄化（`int a{3.7};`）是錯誤，**非常數**窄化只給 warning。要讓 g++ 也當錯誤，加 `-Werror=narrowing` 或 `-pedantic-errors`。

**`initializer_list` 陷阱**：原書說「uniform initialization uses one form to initialize any variable」，但大括號和小括號並不總是等價 *(筆者補充)*：

```cpp
// notes/ch03/code/m014-brace-init.cpp（節錄）
std::vector<int> p(10, 1);   // 10 個 1
std::vector<int> q{10, 1};   // 兩個元素：10 和 1
std::vector<int> r(10);      // 10 個 0
std::vector<int> s{10};      // 一個元素：10
std::string s1(3, 'x');      // "xxx"
std::string s2{3, 'x'};      // 兩個字元：'\3' 和 'x'
auto a = {42};               // std::initializer_list<int>
auto b{42};                  // int
```

```text
auto a = {42} 是 initializer_list<int>？true  auto b{42} 是 int？true
v(10, 1).size()=10  v{10, 1}.size()=2  v(10).size()=10  v{10}.size()=1
string(3,'x')="xxx" size 3  string{3,'x'} size 2
```

規則是：只要型別有 `initializer_list` 建構子，而大括號裡的值能轉成那個元素型別，`{}` **一定先選它**。所以「要放這些值」用大括號，「要指定個數」用小括號。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 統一初始化（uniform initialization） | 用大括號 `{}` 初始化任何變數，C++11 |
| 串列初始化（list initialization） | 標準裡統一初始化的正式名稱 |
| 窄化轉換（narrowing conversion） | 可能丟失資訊的隱含轉換，大括號初始化不允許 |
| `std::initializer_list<T>` | 大括號串列作為參數時的型別 |
| aggregate | 沒有自訂建構子、成員都 public 的簡單 struct／陣列，可直接 `{1, 2}` |
| 指定初始化（designated initializer） | `{.x = 1, .y = 2}`，C++20，照成員宣告順序 |
| `-Wconversion` | 抓 `=` 初始化裡可能改變值的隱含轉換，不在 `-Wall -Wextra` 裡 |

---

## 6. 重點整理

**原書 Recommendations**
- 統一初始化可以用來初始化任何變數，連複雜的也可以；理解之後，寫法一致又簡單。

**筆者實務補充**
- 大括號擋窄化，但 g++ 對非常數只給 warning：加 `-Werror=narrowing`。`=` 初始化的窄化要 `-Wconversion` 才看得到。
- 型別有 `initializer_list` 建構子時 `{}` 優先選它：`vector<int>{10}` 是一個元素，要「十個」寫 `vector<int>(10)`。
- `auto x{v}` 是 `v` 的型別，`auto x = {v}` 是 `initializer_list`。俗話：大括號裝的是「內容」，小括號說的是「怎麼做」。

- **See also**：[Mistake 5](../ch02/m005-not-using-in-class-initializers.md)（類別內初始值也能用 `{}`）、[Mistake 13](m013-writing-common-algorithms.md)（Listing 3.9 的 `vector` 初始化）、[Mistake 11](m011-not-using-type-inference-for-variables.md)（`auto` 推導）。原書本節沒有列 See also。
- **所以呢**：容器建好了，之後要一個一個加元素時，也有比 `push_back(T(…))` 更省的寫法；下一篇 [Mistake 15](m015-failing-to-use-emplacement.md)：`emplace_back`。
