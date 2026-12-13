# Mistake 6：濫用索引迴圈（Overusing index-based loops）

> 原書：Ch2 §2.6（Part 1 Modern C++ ／ 第 2 章 Better modern C++: Classes and types）｜分類：有效性、可讀性，可能影響效能｜最低標準：C++11

只是想「把容器裡每個元素都看一遍」，傳統寫法卻要自己管一個索引：從幾開始、到哪停、每次加多少。這些都跟要解決的問題無關，而且每多打一個字就多一個出錯機會，最經典的就是 `<=` 寫成多跑一圈。C++11 的 range-based for 把這些機械細節全部拿掉。

---

## 1. 基本概念

> "Rather than using the regular for statement, the range-based for removes the continuation and update sections and modifies the initialization part. Read the colon as “in,” as in, “For (each) element in values, do something,” where “something” is the loop body." — Ch2 §2.6 Mistake 6 / Solution

range-based for 的迴圈變數有四種常見寫法，差別在「複製還是參考」「能不能改」：

| 寫法 | 每圈做什麼 | 能改到容器裡的元素？ | 適合 |
| --- | --- | --- | --- |
| `for (auto x : v)` | **複製**一份元素 | 不能（改的是副本） | `int`、`double` 這類小型別 |
| `for (const auto& x : v)` | 拿元素的唯讀參考 | 不能 | 類別型別、只讀（最常用） |
| `for (auto& x : v)` | 拿元素的參考 | **能** | 要修改元素 |
| `for (auto&& x : v)` | 轉發參考，什麼都接 | 能 | 泛型程式、`vector<bool>` 這類代理元素 |

> "The variable can be modified in the loop, but since it is a copy, the modification does not affect the element value in the container. Consider this loop to be read-only semantics. If you need to modify element values, use a reference type for the variable." — Ch2 §2.6 Mistake 6 / Solution

---

## 2. 錯誤長什麼樣（全景）

![for (i = 0; i <= values.size(); ++i) 多跑的那一圈讀到哪裡](figs/m006-off-by-one.png)

索引迴圈最常見的事故是**差一錯誤（off-by-one）**：把 `i < values.size()` 寫成 `i <= values.size()`。上圖是本機實測的情況：多跑的那一圈讀 `values[10]`，剛好落在 `vector` 已配置、但還沒用到的空間裡。**不會當機，結果還碰巧是對的**，這種 bug 可以藏很久。

**怎麼認出來**：

| 特徵 | 例子 | 問題 |
| --- | --- | --- |
| `int i` 比 `size()` | `for (int i = 0; i < v.size(); ++i)` | `-Wsign-compare` 警告（`int` vs `size_t`） |
| `<=` 比 `size()` | `i <= v.size()` | 差一，越界讀 |
| 迴圈本體只用到 `v[i]` | `sum += values[i];` | 索引根本沒必要 |
| 巢狀迴圈用 `i`、`j` 混用 | `v[i][j]` 寫成 `v[j][i]` | 索引越多越容易寫錯 |

### 2.1 相關語言規則地圖

```text
C++98  for (init; cond; step)、iterator 迴圈   ---- Listing 2.11 的寫法；iterator 版見 Mistake 43
C++11  range-based for：for (decl : range)     ---- 本篇主角
C++17  range-for 的 begin/end 可以是不同型別    ---- 為 ranges 鋪路
C++20  range-for 可以帶初始化：for (auto v = get(); auto& x : v)
C++20  <ranges>：views::filter、views::reverse… ---- Mistake 21
```

---

## 3. 判斷與修正流程

入口：code review 看到 `for (int i = 0; i < v.size(); ++i)`

```text
看到索引迴圈 ->
    迴圈本體真的需要索引 i 嗎？（例如要印出「第幾個」、要同時看 v[i] 和 v[i+1]）
        需要 -> 保留，但用 std::size_t，條件寫 i < v.size()        ## 4.2
        不需要 -> 換成 range-based for                             ## 4.3
            元素型別是類別、或很大？（重點關注）
                是 -> const auto&（只讀）或 auto&（要修改）         ## 4.4
                否（int、double）-> auto 就好
            要改容器裡的值？-> 一定要用 auto&，用 auto 改的是副本   ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：傳統的索引迴圈（Listing 2.11）

> "There is nothing special about the loop; it is a general solution to indexing over a container. What could be simpler?" — Ch2 §2.6 Mistake 6 / Problem

```cpp
// 原書 Listing 2.11（notes/ch02/code/m006-loops.cpp 的 sum_index）
template <typename T>
T sum(const std::vector<T>& values) {
    // C 式轉型把 0 轉成 T（見 Mistake 31）
    T sum = (T)0;
    // 自己管索引：起點、終點、遞增，三個地方都可能寫錯
    for (int i = 0; i < values.size(); ++i)
        sum += values[i];
    return sum;
}
```

```text
$ g++ -std=c++20 -Wall -Wextra m006-loops.cpp      # g++ 11.4
m006-loops.cpp:10:23: warning: comparison of integer expressions of different signedness: ‘int’ and ‘std::vector<int>::size_type’ {aka ‘long unsigned int’} [-Wsign-compare]
```

原書的「標準寫法」在 `-Wall -Wextra` 下就有一個警告：`i` 是 `int`，`size()` 回傳的是無號的 `size_t`。

### 4.2 Analysis：注意力花在迴圈機制，不在問題上

> "For its traditional implementation, it takes a bit of writing to achieve and focuses on implementing loop mechanics; it does not focus on the problem. … Anywhere extra keystrokes are necessary, the opportunity to introduce an error increases." — Ch2 §2.6 Mistake 6 / Analysis

> "Further, for those unfamiliar with the idiom, there is the temptation to code the continuation test as i<=values.size() We know this is incorrect. It feels correct intuitively but is an off-by-one error." — Ch2 §2.6 Mistake 6 / Analysis

*(筆者補充)* 把差一錯誤實際跑一次：

```cpp
// notes/ch02/code/m006-loops.cpp（節錄）
int sum_off_by_one(const std::vector<int>& values) {
    int sum = 0;
    // <= 多跑一圈：最後一圈讀 values[size()]
    for (std::size_t i = 0; i <= values.size(); ++i)
        sum += values[i];
    return sum;
}
```

| 編譯方式 | 結果 |
| --- | --- |
| `g++ -O0`（一般編譯） | `off by one: 495`：**答案碰巧正確**，完全看不出錯 |
| `-fsanitize=address` | **沒有報錯**：`values[10]` 還在 `vector` 自己配置的 heap 區塊內（capacity 16） |
| `-fsanitize=address -D_GLIBCXX_SANITIZE_VECTOR` | `ERROR: AddressSanitizer: container-overflow`，指到 `m006-loops.cpp:28` |
| `-D_GLIBCXX_ASSERTIONS` | `operator[]` 的邊界檢查觸發，程式 abort（exit 134；GCC 11 不印訊息） |

這說明差一錯誤有多難抓：連 ASan 都要加上 libstdc++ 專用的巨集才看得到。range-based for 根本**不給你寫錯的機會**。

### 4.3 Solution：range-based for（Listing 2.12）

> "Declare a variable that gets assigned the value of each container element in sequence. The value is assigned from the element at index zero, then one, and so on, until the last element, just like the indexed approach." — Ch2 §2.6 Mistake 6 / Solution

```cpp
// 原書 Listing 2.12（註解是筆者加的）
template <typename T>
T sum(const std::vector<T>& values) {
    // {}：用值初始化拿到這個型別的「零」，不用 (T)0 轉型
    T sum {};
    // 讀成：對 values 裡的每個 value
    for (const T& value : values)
        sum += value;
    return sum;
}
```

沒有起點、沒有終點、沒有遞增：該走幾圈由容器決定。原書順手把 `(T)0` 換成 `T sum {}`，同時解決了 C 式轉型（Mistake 31）。

### 4.4 實測：`auto` 會複製、改副本沒用

> "The fact that the element values are copied means if the element type is a class, the copy constructor will be called each time—this likely is much more expensive than necessary. It is better to make the variable a reference of the element type." — Ch2 §2.6 Mistake 6 / Solution

用一個會數複製次數的 `Score` 類別，走訪 1000 個元素：

```cpp
// notes/ch02/code/m006-loops.cpp（節錄）
struct Score {
    static inline int copies = 0;
    std::string name;
    int value;
    Score(const Score& o) : name(o.name), value(o.value) { ++copies; }
};
// 每圈複製一次（連 std::string 一起複製）
for (auto s : scores) total += s.value;
// 只拿參考，不複製
for (const auto& s : scores) total += s.value;
// 改副本 vs 改參考
for (auto s : scores) s.value = 0;
for (auto& s : scores) s.value = 0;
```

```text
$ g++ -std=c++20 -Wall -Wextra m006-loops.cpp -o x && ./x      # g++ 11.4
sum_index=495 sum_range=495
for (auto s : scores)        copies=1000
for (const auto& s : scores) copies=0
用副本改完 scores[5].value=5        ← 容器沒變
用參考改完 scores[5].value=0        ← 容器真的改了
```

`for (auto s : scores)` 看起來很乾淨，實際上每圈都複製了一個 `Score`（包含裡面的 `std::string`）。原書提醒：`int` 這類小型別用參考反而多餘（Listing 2.12 為了示範才寫 `const T&`），類別型別就該用 `const auto&`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| range-based for | `for (decl : range)`，自動走訪容器每個元素的迴圈（C++11） |
| 索引迴圈（index-based loop） | 用整數 `i` 從 0 數到 `size()-1` 的傳統迴圈 |
| 差一錯誤（off-by-one error） | 迴圈多跑或少跑一圈，典型是 `<` 寫成 `<=` |
| `size_t` | 標準函式庫用來表示大小的無號整數型別 |
| 值初始化（value initialization） | `T x{}`，內建型別得到 0，類別呼叫預設建構子 |
| capacity | `vector` 已配置的空間；`size()` 是實際存了幾個元素 |
| container-overflow | ASan 偵測到「讀了容器 capacity 內、size 外」的記憶體 |

---

## 6. 重點整理

**原書 Recommendations**
- 用 range-based for 省掉索引迴圈的繁瑣細節。
- 記得迴圈變數是元素的副本，所以預設是唯讀的。
- 元素複製很貴時，用參考減少資料搬動。

**筆者實務補充**
- 差一錯誤可能**完全不會當機、答案還碰巧對**；連 ASan 都要加 `-D_GLIBCXX_SANITIZE_VECTOR` 才抓得到。最好的防法是不寫索引。
- 預設寫 `const auto&`，要修改才寫 `auto&`，小型別才用 `auto`。俗話：不數數，就不會數錯。

- **See also**：[Mistake 43](../ch06/m043-favoring-indexes-over-iterators.md)（iterator 勝過索引）、[Mistake 21](../ch04/m021-not-using-ranges-with-containers.md)（ranges）、[Mistake 13](../ch03/m013-writing-common-algorithms.md)（用標準演算法，例如 `std::accumulate`）。原書本節沒有列 See also。
- **所以呢**：迴圈不用再數數了；下一篇 [Mistake 7](m007-failing-to-use-nullptr.md) 處理另一個從 C 帶來的老問題：用 `0` 或 `NULL` 表示空指標。
