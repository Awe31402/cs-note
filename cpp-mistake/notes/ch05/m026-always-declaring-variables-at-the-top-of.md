# Mistake 26：變數一律宣告在函式開頭（Always declaring variables at the top of a function）

> 原書：Ch5 §5.1（Part 2 Transitional C++ ／ 第 5 章 C idioms）｜分類：正確性、可讀性、有效性｜最低標準：C++98（for 迴圈內宣告）；`if` 初始化要 C++17

舊的 C（C89）規定變數要宣告在區塊開頭。很多人帶著這個習慣寫 C++：函式一開始就列出全部變數，再隨手給個 0。問題是，宣告和使用離得很遠。中間的程式碼可能偷偷改掉它（`pos` 被別人用過），而隨手給的初值也可能根本不對（找最大值時從 0 開始，碰到全是負數就錯）。C++ 的做法是：**要用的時候才宣告，宣告時就給一個有意義的值**。

---

## 1. 基本概念

> "Consider declaring a variable just before it is used—keep the distance between declaration, definition, and usage as small as possible." — Ch5 §5.1 Mistake 26 / Solution

| 寫法 | 例子 | 好處 |
| --- | --- | --- |
| 用到時才宣告 | `int max = values[0];` 寫在迴圈正上方 | 讀者不用往上翻 |
| 宣告在 `for` 標頭 | `for (int pos = 1; …)` | 出了迴圈就看不到，別人沒辦法誤用 |
| 宣告在 `if` 標頭（C++17） | `if (auto it = m.find(k); it != m.end())` | 同上，見 [Mistake 10](../ch03/m010-failing-to-use-if-with-initialization.md) |
| 用資料本身初始化 | `max = values[0]` 或 `std::ranges::max_element` | 不會冒出一個資料裡沒有的值 |
| 用 `std::optional` 表示「沒有答案」 | 空的 vector 回傳 `std::nullopt` | 不用硬塞一個假值 |

- **作用範圍（scope）**：變數「看得到」的那一段程式碼。範圍越小，能改到它的程式碼就越少。
- **沒初始化的區域變數**：值是不確定的（indeterminate），讀它是未定義行為（UB）。

---

## 2. 錯誤長什麼樣（全景）

![Listing 5.1 逐步追蹤](figs/m026-trace.png)

原書的 Listing 5.1 有**兩個**錯誤疊在一起：`max` 從 0 開始，而 `pos` 被前面的程式碼改成 1，所以迴圈跳過了 `values[0]`。結果 `{1, -2, -3}` 的最大值變成 0。

**怎麼認出來**：
- 函式開頭一整排宣告：`int i, j, n, max = 0, pos;`。
- 迴圈變數宣告在迴圈外面：`int i; … for (i = 0; …)`、`for (; pos < n; ++pos)`。
- 找最大／最小值時，初值是 `0`、`-1`、`9999` 這種自己挑的數字。
- 同一個變數前後被拿來做兩件不同的事。

### 2.1 相關語言規則地圖

```text
C89       變數只能宣告在區塊開頭
C99／C++98 可以宣告在任何地方，也可以宣告在 for 標頭
C++11     auto、大括號初始化 int x{}；std::numeric_limits<int>::lowest() 早就有
C++17     if／switch 帶初始化；std::optional
C++20     range-based for 帶初始化：for (auto v = get(); auto x : v)；std::ranges::max_element
```

---

## 3. 判斷與修正流程

入口：寫一個區域變數

```text
宣告變數 ->
    要用了嗎？-> 還沒 -> 往下移到第一次使用的地方
    只在迴圈／if 裡用？-> 宣告在 for／if 標頭                       ## 4.3
    初值是什麼？
        有真正的值 -> 直接用它初始化（const 更好）
        找最大／最小 -> 用第一個元素，或 std::ranges::max_element  ## 4.4
            資料可能是空的？（重點關注）-> 先檢查，回傳 optional  ## 4.4
        真的還不知道 -> 這通常表示該拆一個函式回傳它
    同一個變數做兩件事？-> 拆成兩個變數
```

---

## 4. 詳細分析

### 4.1 Problem：全部擠在開頭，初值隨便給（Listing 5.1）

> "First, when all variables are declared at the top of the function, the reader and developer must refer to the top to see the names, remember their meaning, and see where the variable is used." — Ch5 §5.1 Mistake 26 / Problem

```cpp
// 原書 Listing 5.1（註解是筆者加的）
int maximum(const std::vector<int>& values) {
    // 隨手給 0
    int max = 0;
    // 沒初始化，想說「後面會設」
    int pos;
    // assume code here that uses pos ...
    // 後來加的程式碼把 pos 留在 1
    pos = 1;
    // assume more code here...
    for (; pos < values.size(); ++pos)
        if (values[pos] > max)
            max = values[pos];
    return max;
}
int main() {
    std::vector<int> values;
    values.push_back(1);
    values.push_back(-2);
    values.push_back(-3);
    // 印出 0（應該是 1）
    std::cout << maximum(values) << '\n';
    return 0;
}
```

### 4.2 Analysis：中間的程式碼改了它，初值又不在資料裡

> "The separation between the declaration of the variable and its use allows strange things to happen to the variable before its intended use." — Ch5 §5.1 Mistake 26 / Analysis

> 📝 **筆者註記**：
> - 原書說錯的原因是「all the tested values in the vector were negative」，但資料是 `{1, -2, -3}`，**第一個是正的 1**。真正的原因是兩個錯誤一起發生：`pos` 從 1 開始，跳過了 `values[0]`；而 `max` 從 0 開始，後面的 -2、-3 都比不過它。只修其中一個就會對：`pos` 從 0 開始會得到 1；`max = values[0]` 也會得到 1。
> - 要單獨看出「初值 0」的錯，資料要全是負數，例如 `{-5, -2, -9}`。Listing 5.1 對它也回傳 0（4.4）。

### 4.3 Solution：用到時才宣告，用資料初始化（Listing 5.2）

> "Before scanning through a collection of values, a simple initialization approach is to copy the first element’s value to the variable and compare other values." — Ch5 §5.1 Mistake 26 / Solution

```cpp
// 原書 Listing 5.2（節錄，註解是筆者加的）
int maximum(const std::vector<int>& values) {
    // assume code here...
    // 用資料本身初始化
    int max = values[0];
    // pos 只活在迴圈裡
    for (int pos = 1; pos < values.size(); ++pos)
        if (values[pos] > max)
            max = values[pos];
    return max;
}
```

> 📝 **筆者註記**：
> - `values[0]` 在 vector 是空的時候是 UB。本機實測直接 segfault（4.4）。函式要嘛先檢查 `empty()`，要嘛在文件寫清楚「不能傳空的」。
> - `int pos` 跟 `values.size()`（`size_t`，無號）比較，`-Wall -Wextra` 會出 `-Wsign-compare` 警告。用 `std::size_t pos`，或乾脆用 range-for／演算法。

### 4.4 實測

*(筆者補充)* `notes/ch05/code/m026-declare-top.cpp`（`-DBOOK51`＝Listing 5.1，`-DBOOK52`＝Listing 5.2，預設＝筆者版本）：

```text
$ g++ -std=c++20 -Wall -Wextra -DBOOK51 m026-declare-top.cpp -o x && ./x     # g++ 11.4
warning: comparison of integer expressions of different signedness: ‘int’ and ‘std::vector<int>::size_type’ [-Wsign-compare]
maximum({1,-2,-3}) = 0
maximum({-5,-2,-9}) = 0

$ g++ -std=c++20 -Wall -Wextra -DBOOK52 m026-declare-top.cpp -o x && ./x
warning: comparison of integer expressions of different signedness … [-Wsign-compare]
maximum({1,-2,-3}) = 1
maximum({-5,-2,-9}) = -2

$ g++ -std=c++20 -Wall -Wextra m026-declare-top.cpp -o x && ./x             # 零警告
maximum({1,-2,-3}) = 1
maximum({-5,-2,-9}) = -2
maximum({}) has_value = 0
```

筆者版本：

```cpp
std::optional<int> maximum(const std::vector<int>& values) {
    if (values.empty()) return std::nullopt;
    return *std::ranges::max_element(values);
}
```

1. **空的 vector**：Listing 5.2 傳空的進去（`-DBOOK52 -DEMPTY52`）直接 `Segmentation fault`（exit 139）。加 `-D_GLIBCXX_ASSERTIONS` 會變成 abort（exit 134）。加 `-fsanitize=address` 會報 `SEGV on unknown address 0x000000000000`。
2. **沒初始化的變數**（`-DUNINIT`，`int x; if (b) x = 42; return x;`，`b` 是 false）：

```text
-O0：f(argc > 1) = 22097     # 垃圾值
-O2：f(argc > 1) = 42        # 編譯器假設 UB 不會發生，直接回傳 42
```

   **g++ 11 在 `-O0` 和 `-O2` 都沒有警告**（加 `-Wmaybe-uninitialized` 也沒有）。clang 14 用 `-Wall` 就會警告：`variable 'x' is used uninitialized whenever 'if' condition is false [-Wsometimes-uninitialized]`。所以「宣告時就初始化」不能只靠編譯器提醒。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 作用範圍（scope） | 變數看得到的那段程式碼，通常是一對 `{}` |
| 宣告／定義／初始化 | 宣告：說有這個名字；定義：真的配置它；初始化：給第一個值 |
| 不確定值（indeterminate value） | 沒初始化的區域變數的值，讀它是 UB |
| 未定義行為（UB） | 標準不規定結果，編譯器可以假設它不會發生 |
| `std::optional<T>` | 「可能有一個 T，也可能沒有」的型別，C++17 |
| `-Wsign-compare` | 有號和無號整數比較時的警告 |

---

## 6. 重點整理

**原書 Recommendations**
- 每個變數的範圍都盡量小；宣告時立刻給一個有意義的值。
- 能在 `for` 標頭（以及現代 C++ 其他允許的地方）宣告就在那裡宣告。

**筆者實務補充**
- 原書的例子其實是兩個錯疊在一起（跳過 `values[0]`＋初值 0），只修一個就會對，別被「全是負數」的說法誤導。
- 「用第一個元素初始化」要先確定不是空的；找最大值直接用 `std::ranges::max_element`，空的時候回傳 `optional`。
- g++ 不一定警告沒初始化的變數；clang 的 `-Wsometimes-uninitialized` 比較靈。俗話：變數跟人一樣，離開視線就容易出事。

- **See also**：[Mistake 10](../ch03/m010-failing-to-use-if-with-initialization.md)（`if` 帶初始化，現代 C++ 的範圍控制）、[Mistake 60](../ch08/m060-failing-to-initialize-all-instance-variables.md)（類別成員的初始化）。
- **所以呢**：下一篇 [Mistake 27](m027-depending-on-macros.md)：用巨集（macro）代替常數、函式和迴圈，問題更多。
