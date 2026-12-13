# Mistake 10：沒有用帶初始化的 `if`（Failing to use if with initialization）

> 原書：Ch3 §3.1（Part 1 Modern C++ ／ 第 3 章 Better modern C++: General programming）｜分類：有效性（某些人覺得可讀性稍差）｜最低標準：C++17

`for` 一直都能在括號裡宣告迴圈變數，迴圈結束變數就消失。`if` 以前不行：為了判斷而建立的變數（例如搜尋結果）只能宣告在 `if` 前面，於是一路活到函式結束。後面的程式碼就可能誤用它，尤其是複製貼上的時候。C++17 讓 `if` 也能帶初始化，變數只活在 `if`／`else` 裡。

---

## 1. 基本概念

> "Modern C++ has enhanced the if statement to permit initialization, limiting any variables to the statement much like the for statement. This feature is called an if statement with initializer." — Ch3 §3.1 Mistake 10 / Solution

| 寫法 | 變數活多久 | 標準 |
| --- | --- | --- |
| `auto it = f(); if (it != end) …` | 到所在區塊結束（常常是整個函式） | C++98 |
| `for (int i = 0; …; …)` | 迴圈結束 | C++98 |
| `if (auto p = get()) …` | `if`／`else` 結束；條件就是 `p` 本身轉成 `bool` | C++98 |
| `if (auto it = f(); it != end) …` | `if`／`else` 結束；條件可以是任何運算式 | **C++17** |
| `switch (auto n = f(); n % 3) …` | `switch` 結束 | **C++17** |
| `for (auto v = get(); auto& x : v)` | range-for 結束 | C++20 |

---

## 2. 錯誤長什麼樣（全景）

![變數的有效範圍：舊寫法活到函式結束，if 帶初始化只活在 if／else 裡](figs/m010-scope.png)

紅條是舊寫法的 `it`：它在 `if` 用完之後還一直存在，幾十行後的程式碼還能拿到它。綠條是 C++17 寫法的 `it3`：`if`／`else` 一結束就消失，之後再用就是編譯錯誤。

**怎麼認出來**：
- `if` 前面一行宣告了變數，而且這個變數**只在下一個 `if` 用到**。
- 同一個函式裡有 `it`、`it2`、`pos`、`pos2`……一堆只用一次的搜尋結果。
- 為了限制範圍，額外加一層 `{ }` 把宣告和 `if` 包起來（舊式技巧）。

### 2.1 相關語言規則地圖

```text
C++98  for 的 init-statement；if (T x = …) 以 x 本身為條件
C++17  if / switch 的 init-statement   ---- 本篇主角
C++17  if constexpr                      ---- 也能帶初始化
C++20  range-for 的 init-statement
```

---

## 3. 判斷與修正流程

入口：`if` 前面一行剛宣告了一個變數

```text
if 前面剛宣告了變數 x ->
    x 在這個 if／else 之後還會用到嗎？
        會 -> 保持原樣
        不會 -> 搬進 if：if (auto x = …; 條件)                        ## 4.3
            同一個函式還有另一個類似的 x2？（重點關注）               ## 4.2
                有 -> 兩個都搬進各自的 if，誤用舊變數會變成編譯錯誤
            if 那一行變得太長、太難讀？
                是 -> 可以換行，或抽成一個有名字的函式（原書也提到可讀性見仁見智）
    是 switch？-> 同樣可以 switch (auto n = …; n)                      ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：先宣告、再判斷（Listing 3.1）

> "In this case, a Boolean is not returned, but an iterator is. The iterator needs to be tested to determine whether it is valid." — Ch3 §3.1 Mistake 10 / Problem

```cpp
// 原書 Listing 3.1（節錄，註解是筆者加的）
int key = 4;
// 為了判斷而宣告的變數，宣告在 if 外面
std::vector<int>::iterator it =
    std::find(values.begin(), values.end(), key);
// 判斷迭代器是不是 end()
if (it != values.end())
    std::cout << key << " was found\n";
else
    std::cout << key << " was not found\n";
// it 到這裡還活著，一直到 main 結束
```

> 📝 **筆者註記**：Listing 3.1 的標題是 "A typical index-based search"，但程式碼用的是 `std::find`，不是索引迴圈。原書正文也說「用標準演算法比較好」，標題應該是沿用舊稿。

### 4.2 Analysis：囉嗦，而且變數活太久

> "The code necessary to set up a search, for the search itself, and handle the result returned from the search is verbose and heavy on keywords and structure." — Ch3 §3.1 Mistake 10 / Analysis

原書在 Analysis 只講囉嗦，在 Solution 才點出更重要的一點：舊寫法會「引入一個之後可能被誤用的變數」。筆者把它做出來 *(筆者補充)*：

```cpp
// notes/ch03/code/m010-if-init.cpp（節錄）
// 幾十行後，又要找另一個值；複製貼上時忘了改 it 那一行……
int key2 = 7;
std::vector<int>::iterator it2 = std::find(values.begin(), values.end(), key2);
// ⚠ 應該是 it2，但 it 還在，編譯照過
if (it != values.end())
    std::cout << key2 << " was found（錯！7 不在裡面）\n";
```

```text
$ g++ -std=c++20 -Wall -Wextra m010-if-init.cpp -o x && ./x      # g++ 11.4，零警告
4 was found
7 was found（錯！7 不在裡面）
```

`values` 是 0, 2, 4, …, 18，根本沒有 7。但 `it` 還指著上一次找到的 4，所以判斷成立。編譯器沒辦法知道你「本來想寫 `it2`」。

### 4.3 Solution：`if (初始化; 條件)`（Listing 3.2）

> "It is significant since it takes fewer lines of code and does not introduce a variable that might be accidentally reused later in the function. Further, the logic is contained in the conditional, allowing the reader to see it in context more clearly." — Ch3 §3.1 Mistake 10 / Solution

```cpp
// 原書 Listing 3.2（節錄，註解是筆者加的）
int key = 4;
// 分號前：初始化（宣告 it）；分號後：條件
if (auto it = std::find(values.begin(),
        values.end(),key); it != values.end())
    std::cout << key << " was found\n";
else
    // else 裡也看得到 it
    std::cout << key << " was not found\n";
// 到這裡 it 已經不存在
```

用新寫法之後，4.2 的錯誤就不可能發生：

```text
$ g++ -std=c++20 -DUSE_AFTER m010-if-init.cpp      # 在 if 之後用 it3
error: ‘it3’ was not declared in this scope; did you mean ‘it2’?
```

原書順手用了 `auto`（下一篇 Mistake 11 的主題），讓迭代器型別不用寫出來。

### 4.4 實測：不只 `vector`，`map`、`switch` 也適用

*(筆者補充)*

```cpp
// notes/ch03/code/m010-if-init.cpp（節錄）
std::map<std::string, int> ages{{"Ann", 30}};
// map::find 的結果只在這個 if 裡用
if (auto pos = ages.find("Bob"); pos == ages.end())
    std::cout << "Bob not found\n";
// switch 也能帶初始化
switch (auto n = values.size(); n % 3) {
    case 1: std::cout << n << " % 3 == 1\n"; break;
    default: std::cout << n << " % 3 != 1\n";
}
```

```text
4 was found at index 2
Bob not found
10 % 3 == 1
```

用舊標準編譯，GCC 會直接告訴你需要 C++17：

```text
$ g++ -std=c++14 m010-if-init.cpp
warning: init-statement in selection statements only available with ‘-std=c++17’ or ‘-std=gnu++17’
```

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 帶初始化的 if（if statement with initializer） | `if (init; cond)`，C++17 |
| init-statement | 括號裡分號前的那段宣告 |
| 有效範圍（scope） | 變數名稱能被使用的程式碼區段 |
| 迭代器（iterator） | 指向容器元素的物件；`std::find` 找不到時回傳 `end()` |
| `std::find` | `<algorithm>` 裡的線性搜尋演算法 |

---

## 6. 重點整理

**原書 Recommendations**
- 用帶初始化的 `if`，減少準備判斷所需的程式碼行數。
- 變數的範圍只要涵蓋用到它的地方就好；帶初始化的 `if` 最大的好處就是限制範圍。

**筆者實務補充**
- 範圍小不只是整潔：舊變數還活著，複製貼上忘了改名時**編譯器不會幫你抓**（4.2 實測 7 被誤判為找到）。
- `switch` 也能帶初始化；用之前確認專案至少是 C++17。俗話：用完就收，桌上才不會拿錯杯子。

- **See also**：[Mistake 13](m013-writing-common-algorithms.md)（用標準演算法，不要自己寫搜尋）、[Mistake 11](m011-not-using-type-inference-for-variables.md)（`auto`）、[Mistake 26](../ch05/m026-always-declaring-variables-at-the-top-of.md)（變數不要全宣告在函式開頭）。
- **所以呢**：`if` 裡的 `auto it = …` 省掉了一長串迭代器型別；下一篇 [Mistake 11](m011-not-using-type-inference-for-variables.md) 專門談 `auto`，以及它在倒數迴圈裡的陷阱。
