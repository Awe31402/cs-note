# Mistake 13：自己寫常見的演算法（Writing common algorithms）

> 原書：Ch3 §3.4（Part 1 Modern C++ ／ 第 3 章 Better modern C++: General programming）｜分類：有效性、可讀性（也提升正確性）｜最低標準：C++98（本篇用到的 lambda 要 C++11）

加總、搜尋、計數、找最大值……這些迴圈每個人都寫過無數次，熟到不用想。但每寫一次就是七八行新程式碼、一次新的出錯機會，而且讀的人得把迴圈看完才知道你在「加總」還是「搜尋」。標準函式庫早就寫好、測好了，一個名字就說清楚在做什麼。

---

## 1. 基本概念

> "Often, the best code, with the fewest bugs, is one you do not write. Fewer lines of code mean fewer opportunities to make errors." — Ch3 §3.4 Mistake 13 / Solution

- **演算法（algorithm）**：`<algorithm>`、`<numeric>` 裡的函式樣板，接受一對迭代器 `[begin, end)` 表示範圍。
- **述詞（predicate）**：回傳 `bool` 的函式或 lambda，用來告訴演算法「什麼算符合」，例如 `[](int x) { return x % 2 == 0; }`。
- **迭代器範圍（iterator range）**：`[b, e)` 左閉右開，`e` 不包含在內；找不到時回傳 `e`。

---

## 2. 錯誤長什麼樣（全景）

![你又在寫的那個迴圈，標準函式庫已經有了](figs/m013-algorithm-map.png)

左欄是最常被重新發明的迴圈，右欄是現成的名字。換成演算法之後，讀的人看到 `count_if` 就知道是在計數，不用讀迴圈本體。

**怎麼認出來**：
- 專案裡有 `sum`、`find`、`contains`、`max_of` 這類自己寫的小函式。
- 迴圈本體只有一兩行：累加、比較、`return true`。
- 迴圈裡有一個 `bool found = false;` 旗標。

### 2.1 相關語言規則地圖

```text
C++98  <algorithm>、<numeric>（accumulate、find、count_if、sort…）
C++11  lambda、any_of / all_of / none_of
C++17  std::reduce、平行演算法（std::execution::par）
C++20  std::ranges::find(v, key)：直接傳容器，不用 begin/end    ---- Mistake 21
C++20  std::erase_if(v, pred)
```

---

## 3. 判斷與修正流程

入口：正在寫（或 review 到）一個走訪容器的迴圈

```text
寫了一個迴圈 ->
    它在做「加總／搜尋／計數／找極值／轉換／過濾」其中一種嗎？
        是 -> 換成對應的標準演算法（上表）                          ## 4.3
            用 accumulate？初始值的型別對嗎？（重點關注）            ## 4.4
                元素是 double，初始值要寫 0.0，不是 0
            條件比較複雜？-> 寫成 lambda 傳進去
        不是，真的是特殊邏輯 -> 自己寫，但取一個好名字
    自己寫的函式參數是 const std::vector<T> values（傳值）？-> 至少改成 const&  ## 4.1
```

---

## 4. 詳細分析

### 4.1 Problem：順手就寫了（Listing 3.8）

> "Many of these are simple enough, so very little time is consumed—muscle memory can be helpful in these cases." — Ch3 §3.4 Mistake 13 / Problem

```cpp
// 原書 Listing 3.8（註解是筆者加的）
template <typename T>
T sum(const std::vector<T>& values) {
    // C 式轉型（Mistake 31）
    T total = (T)0;
    for (auto val : values)
        total += val;
    return total;
}
template <typename T>
// ⚠ 傳值：每呼叫一次就把整個 vector 複製一份
bool find(const std::vector<T> values, T key) {
    for (auto val : values)
        if (val == key)
            return true;
    return false;
}
```

這兩個函式都能用，原書也承認「They work and satisfy the program's requirements」。但仔細看就有一個小缺陷：`find` 的參數是 `const std::vector<T> values`，少了 `&`，每次呼叫都複製整個容器。這正好說明原書的論點：**隨手寫的程式碼，每寫一次就多一次出錯機會**。

### 4.2 Analysis：注意力花在次要問題上

> "However, in many cases, some simplifications improve the developer’s ability to focus only on their problem, not the structures needed to solve subproblems, such as sum and find." — Ch3 §3.4 Mistake 13 / Analysis

每個這樣的函式大約七行。真正要解的問題是「學生成績有沒有及格的」，`sum`、`find` 只是附帶的小問題，不該佔用注意力。

### 4.3 Solution：用標準演算法（Listing 3.9）

> "Standard algorithms are already written and debugged for a developer’s use. Learn to lean on them, knowing that if you want correctness and performance, these will meet your needs." — Ch3 §3.4 Mistake 13 / Solution

```cpp
// 原書 Listing 3.9（註解是筆者加的）
int main() {
    // uniform initialization：不用一個一個 push_back（Mistake 14）
    std::vector<int> v { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
    // 加總：<numeric>
    std::cout << std::accumulate(v.begin(), v.end(), 0) << '\n';
    // 搜尋：<algorithm>，找不到時回傳 v.end()
    auto it = std::find(v.begin(), v.end(), 4);
    if (it != v.end())
        std::cout << "the key 4 was found\n";
    else
        std::cout << "the key 4 was not found\n";
}
```

> 📝 **筆者註記（原書勘誤）**：原書說 Listing 3.9 用的是「algorithm and functional headers」裡的函式。`std::accumulate` 其實在 **`<numeric>`**，只 include `<algorithm>` 和 `<functional>` 會編譯失敗：
> ```text
> error: ‘accumulate’ is not a member of ‘std’
> ```

### 4.4 實測：同樣的結果，以及 `accumulate` 的初始值陷阱

```cpp
// notes/ch03/code/m013-algorithms.cpp（節錄）
std::cout << "count_if(偶數)=" << std::count_if(v.begin(), v.end(), [](int x) { return x % 2 == 0; })
          << " max=" << *std::max_element(v.begin(), v.end())
          << " any_of(>9)=" << std::any_of(v.begin(), v.end(), [](int x) { return x > 9; }) << '\n';

// 筆者補充：accumulate 的結果型別 = 初始值的型別
std::vector<double> prices{0.5, 0.5, 0.5};
std::accumulate(prices.begin(), prices.end(), 0);     // 0 是 int
std::accumulate(prices.begin(), prices.end(), 0.0);   // 0.0 是 double
```

```text
$ g++ -std=c++20 -Wall -Wextra m013-algorithms.cpp -o x && ./x      # g++ 11.4，零警告
自己寫：sum=55 find(4)=1
標準：accumulate=55 find(4)=1
count_if(偶數)=5 max=10 any_of(>9)=1
accumulate(prices, 0)   = 0  ← 0 是 int，每一步都截斷
accumulate(prices, 0.0) = 1.5
```

標準演算法也有它的坑 *(筆者補充)*：`accumulate` 內部是 `init = init + *it`，累加器的型別就是**初始值的型別**。`0 + 0.5` 存回 `int` 變成 0，加三次還是 0。而且因為轉換發生在標準函式庫的標頭檔裡，連 `-Wconversion` 都不會警告（系統標頭的警告預設被關掉）。用 `accumulate` 時，初始值要跟元素同型別：`0.0`、`0LL`、`std::string{}`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 標準演算法（standard algorithms） | `<algorithm>`、`<numeric>` 裡的通用函式樣板 |
| `std::accumulate` | 把範圍內的元素依序加到初始值上，回傳結果（`<numeric>`） |
| `std::find` | 線性搜尋，找不到回傳 `end` |
| 述詞（predicate） | 回傳 `bool` 的可呼叫物件，告訴演算法什麼算符合 |
| lambda | 就地定義的匿名函式，例如 `[](int x) { return x > 9; }` |
| 左閉右開範圍（half-open range） | `[begin, end)`，包含 `begin`、不包含 `end` |

---

## 6. 重點整理

**原書 Recommendations**
- 大部分問題都用標準演算法，它們非常有彈性又有效率。
- 專心在真正要解的問題上，不是附帶的小問題。

**筆者實務補充**
- 隨手寫的小函式也會出錯：原書的 `find` 就少了 `&`，每次都複製整個 `vector`。
- `accumulate` 的初始值決定累加的型別：加 `double` 要寫 `0.0`；它在 `<numeric>`，不在 `<algorithm>`。俗話：輪子已經有人造好、測好了，你只要選對尺寸。

- **See also**：[Mistake 11](m011-not-using-type-inference-for-variables.md)（`auto`）、[Mistake 14](m014-not-using-uniform-initialization.md)（uniform initialization）、[Mistake 21](../ch04/m021-not-using-ranges-with-containers.md)（ranges）。
- **所以呢**：Listing 3.9 順手用了 `std::vector<int> v { 1, 2, 3 }`；下一篇 [Mistake 14](m014-not-using-uniform-initialization.md) 專門講這種大括號初始化。
