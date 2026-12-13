# Mistake 21：容器沒有搭配 ranges（Not using ranges with containers）

> 原書：Ch4 §4.4（Part 1 Modern C++ ／ 第 4 章 Better modern C++: Additional topics）｜分類：有效性｜最低標準：C++20（`std::ranges::fold_left` 要 C++23）

題目：一串整數，負數取絕對值、只留偶數、最後加總。傳統寫法是三個迴圈加一個中間容器。C++20 的 ranges 讓你像 Linux 的管線一樣寫：`vals | views::transform(abs) | views::filter(偶數)`，資料一個一個流過，不建中間容器。有趣的是，原書這兩個 Listing **都有 bug**，而且兩者算出來的結果不一樣（84 和 88）。

---

## 1. 基本概念

> "A distinct advantage of ranges is that functions are composable. This means the functions can be invoked one after another in a sequence." — Ch4 §4.4 Mistake 21 / Solution

原書介紹三種處理資料流的基本動作：

| 動作 | 對應 | 輸入→輸出 | C++20 |
| --- | --- | --- | --- |
| 映射（mapping） | 每個元素換算成另一個值 | 一對一 | `std::views::transform(f)` |
| 過濾（filtering） | 留下符合條件的元素 | 一對一或一對零 | `std::views::filter(pred)` |
| 歸約（reduction） | 全部合成一個值 | 多對一 | `std::accumulate`；C++23 `std::ranges::fold_left` |

- **range**：有 `begin()`／`end()` 的東西，例如容器。
- **view**：輕量、**懶惰求值**的 range；建立時不算，被走訪時才一個一個算，也不擁有元素（大部分只是包著原容器）。
- **range adaptor**：`views::transform`、`views::filter`、`views::take` 這類可以用 `|` 接起來、產生 view 的東西。
- **ranges 演算法**：`std::ranges::count_if(v, pred)`，直接傳容器，不用 `begin`／`end`。

---

## 2. 錯誤長什麼樣（全景）

![一次一個元素流過整條管線](figs/m021-pipeline.png)

每個元素依序經過 `transform(abs)` 和 `filter(偶數)`，留下的四個值加總得 86（這是補上逗號之後的資料）。整個過程沒有建立第二個 `vector`。圖最下面的紅字是原書的資料錯誤：初始值 `7 -9` 少了一個逗號，編譯器把它算成一個元素 `-2`。

**怎麼認出來**：
- 一個函式裡連續好幾個迴圈，每個迴圈做一件事，中間用暫存的 `vector` 傳遞。
- 迴圈裡 `if (…) tmp.push_back(x);` 之後馬上又走一次 `tmp`。

### 2.1 相關語言規則地圖

```text
C++98  <algorithm>：begin/end 一對迭代器                       ---- Mistake 13
C++20  <ranges>：views::transform／filter／take…、| 管線；
       std::ranges:: 演算法（直接傳容器）                    ---- 本篇主角
C++23  std::ranges::fold_left（歸約）、ranges::to<std::vector>()、views::enumerate／zip
```

---

## 3. 判斷與修正流程

入口：同一份資料要做好幾步處理

```text
資料要經過好幾步處理 ->
    每一步都是「換算／過濾／加總」？
        是 -> views::transform / views::filter 接成管線，最後用演算法收尾   ## 4.3
            最後一步是加總？
                C++20 -> std::accumulate(view.begin(), view.end(), 0)，不用存中間容器  ## 4.4
                C++23 -> std::ranges::fold_left(view, 0, std::plus{})
            需要把結果存起來？-> C++23 ranges::to<std::vector>()，C++20 手動建
    還是用迴圈？
        要修改元素？（重點關注）-> for (auto& v : vals)，不是 auto v        ## 4.4
    view 宣告成 const 了？-> filter_view 不能 const 走訪，拿掉 const      ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：三個迴圈（Listing 4.8）

> "Range-based for loops are a significant move toward more functional programming and hint at the possibility of using data streams." — Ch4 §4.4 Mistake 21 / Problem

```cpp
// 原書 Listing 4.8（註解是筆者加的）
int main() {
    // ⚠ 7 -9 中間少了逗號：變成一個元素 -2
    std::vector<int> vals { 42, 3, 7 -9, 0, 22, 23, -7, 22 };
    // ⚠ v 是副本：改了不會寫回 vals，這個迴圈什麼都沒做
    for (auto v : vals)
        if (v < 0)
            v = -v;
    std::vector<int> evens;
    // 原書註解寫「Filters out negative values」，其實是留下偶數
    for (const auto v : vals)
        if (v % 2 == 0)
            evens.push_back(v);
    int sum = 0;
    for (const auto v : evens)
        sum += v;
    std::cout << sum << '\n';
    return 0;
}
```

> 📝 **筆者註記（原書勘誤）**：
> - `{ 42, 3, 7 -9, … }` 的 `7 -9` 少了逗號，是一個運算式，值為 `-2`，所以 `vals` 只有 8 個元素。這個錯在 Listing 4.9 也原樣出現。
> - 第一個迴圈用 `auto v`（副本），取絕對值的結果沒有寫回去，應為 `auto& v`。`-Wall -Wextra` 不會警告這個（`v` 有被「使用」）。這正是 Mistake 6 講的 range-for 陷阱。
> - ❸ 說 "Filters out negative values"，實際上是濾掉**奇數**。

### 4.2 Analysis：重複的迴圈和多餘的容器

> "However, the duplication of loops suggests that something better should be used." — Ch4 §4.4 Mistake 21 / Analysis

### 4.3 Solution：管線（Listing 4.9）

> "Frequently, this composition of filters is called a pipeline, which is a beneficial and meaningful term." — Ch4 §4.4 Mistake 21 / Solution

```cpp
// 原書 Listing 4.9（註解是筆者加的）
int main() {
    std::vector<int> vals { 42, 3, 7 -9, 0, 22, 23, -7, 22 };
    // evens 是一個 view：這一行什麼都還沒算
    auto evens = vals
        | std::views::transform([](int x) { return abs(x); })
        | std::views::filter([](int x){ return x % 2 == 0; });
    // accumulate 走訪 evens 時，元素才一個一個流過管線
    auto sum = std::accumulate(evens.begin(), evens.end(), 0);
    std::cout << sum << '\n';
    return 0;
}
```

> "Therefore, a second container must be created to hold the results of the pipelined stream values." — Ch4 §4.4 Mistake 21 / Solution

> 📝 **筆者註記**：這句和 ❶「stores in a new container」都不對。`evens` 是 view，**沒有**建立第二個容器；`std::accumulate(evens.begin(), evens.end(), 0)` 直接走訪 view，元素是走訪時才算出來的（4.4 實測呼叫次數）。原書說得對的部分是：C++20 的 `std::accumulate` 不能接在 `|` 後面；C++23 補上了 `std::ranges::fold_left(evens, 0, std::plus{})`。另外 `abs` 要 `#include <cstdlib>`，寫成 `std::abs` 較好。

### 4.4 實測：兩個 Listing 的結果、懶惰求值、filter 的細節

*(筆者補充)* `notes/ch04/code/m021-ranges.cpp`：

```text
$ g++ -std=c++20 -Wall -Wextra m021-ranges.cpp -o x && ./x      # g++ 11.4，零警告
原書的初始值有 8 個，第 3 個是 -2
原書資料：loops=84 pipeline=88  ← 兩個 listing 結果不同
補逗號後：loops=86 pipeline=86
{-4, 2}  ：loops=-2 pipeline=6  ← loops 的 abs 沒生效
建好 view 後呼叫次數=0，取前 2 個後=2
filter 走兩遍，條件被呼叫 17 次（9 個元素）
ranges::count_if(偶數)=4
```

1. **兩個 Listing 結果不同**：原書資料裡有 `-2`。Listing 4.8 的 abs 迴圈沒生效，`-2` 被當成偶數加進去（84）；Listing 4.9 先取絕對值變成 `2`（88）。補上逗號後兩邊都是 86，只是**剛好**一樣：剩下的負數 `-9`、`-7` 都是奇數，有沒有取絕對值都會被濾掉。換成 `{-4, 2}` 就看得出 Listing 4.8 錯了。
2. **懶惰求值**：建好 `transform` view 時 lambda 一次都沒被呼叫；只取前 2 個時也只呼叫 2 次。
3. **filter 會快取 `begin()`**：走兩遍是 9 + 8 = 17 次，第二遍不用重找第一個符合的元素。也因為要改快取，`filter_view` **不能用 `const` 走訪**：

```text
$ g++ -std=c++20 -DCONST_FILTER m021-ranges.cpp      # const auto cf = vals | views::filter(…); for (int x : cf)
error: passing ‘const std::ranges::filter_view<…>’ as ‘this’ argument discards qualifiers [-fpermissive]
```

4. `std::ranges::count_if` 在 `<algorithm>`，不在 `<ranges>`；只 include `<ranges>` 會編譯失敗（筆者寫範例時就踩到）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| range | 有 `begin()`／`end()` 的東西 |
| view | 懶惰求值、通常不擁有元素的輕量 range |
| range adaptor | `views::transform`、`views::filter` 等，用 `\|` 串接產生 view |
| 管線（pipeline） | 用 `\|` 把好幾個 adaptor 串起來 |
| 懶惰求值（lazy evaluation） | 用到時才計算，不先算好存起來 |
| 映射／過濾／歸約（map／filter／reduce） | 換算每個元素／留下符合的／合成一個值 |
| `std::ranges::fold_left` | C++23 的歸約演算法，可以直接傳 range |

---

## 6. 重點整理

**原書 Recommendations**
- ranges 能大幅減少傳統容器處理程式碼的額外負擔；能用就用 ranges 和 range adaptor，寫起來容易、讀起來簡單。
- 不是所有跟 range 有關的函式都能串進管線。
- 函數式程式設計很強大，管線可以當作走向這種風格的過渡。

**筆者實務補充**
- view 是懶惰的、不建中間容器；C++20 可以直接 `std::accumulate(view.begin(), view.end(), 0)`，C++23 用 `ranges::fold_left`。
- 迴圈要修改元素用 `auto&`；原書 Listing 4.8 用 `auto` 改了副本，abs 完全沒生效。
- 原書初始值 `7 -9` 少逗號，兩個 Listing 算出 84 和 88。俗話：管線接好了，水才會一路流到底；中途拿桶子接水再倒，容易灑。

- **See also**：[Mistake 6](../ch02/m006-overusing-index-based-loops.md)（range-for 的副本陷阱）、[Mistake 13](../ch03/m013-writing-common-algorithms.md)（標準演算法）、[Mistake 23](m023-writing-excessive-standalone-functions.md)（lambda）。
- **所以呢**：下一篇 [Mistake 22](m022-writing-nonportable-filesystem-code.md) 換到檔案系統：路徑分隔符號、目錄走訪，用 `std::filesystem` 寫一次到處都能跑。
