# Mistake 18：沒有用可變參數樣板（Not using variadic templates）

> 原書：Ch4 §4.1（Part 1 Modern C++ ／ 第 4 章 Better modern C++: Additional topics）｜分類：有效性、可讀性｜最低標準：C++11（fold expression 要 C++17）

想寫一個能接受任意個數參數的函式，例如 `sum(3, 4)`、`sum(3, 4, 5)`。C 的做法是 `va_list`（Mistake 40），型別不安全；常見的 C++ 繞法是先把值裝進 `vector` 再傳進去，呼叫的人得多做一堆打包工作。C++11 的**可變參數樣板**讓函式直接接受「一包」參數，C++17 的 **fold expression** 再把它縮成一行。

---

## 1. 基本概念

> "The idea is to provide varying-length argument lists to a general template function." — Ch4 §4.1 Mistake 18 / Solution

| 名詞 | 寫法 | 意思 |
| --- | --- | --- |
| 樣板參數包（template parameter pack） | `typename... Pack` | 零個或多個**型別** |
| 函式參數包（function parameter pack） | `Pack... remaining` | 零個或多個**參數** |
| 展開（pack expansion） | `sum(remaining...)` | 把參數包攤開成逗號分隔的參數 |
| 參數包大小 | `sizeof...(Pack)` | 編譯期知道的個數 |
| fold expression（C++17） | `(t + ... + rest)`、`(args + ...)` | 用一個運算子把整包合起來 |

| 做法 | 型別安全 | 呼叫端 | 標準 |
| --- | --- | --- | --- |
| `va_list`（`...`） | 否 | `sum_c(3, 1.0, 2.0, 3.0)`，要自己傳個數 | C |
| `vector` 打包 | 是，但只能同一型別 | 先建 `vector`、`push_back`、再傳 | C++98 |
| `std::initializer_list` | 是，同一型別 | `sum({1, 2, 3})` | C++11 |
| 可變參數樣板 | 是，可混型別 | `sum(1, 2, 3)` | C++11 |

---

## 2. 錯誤長什麼樣（全景）

![sum(3, 4, 6, 7)：編譯器一層一層產生函式，最後一層用 base case](figs/m018-recursion.png)

原書 Listing 4.2 的遞迴寫法：每一層把參數拆成「第一個」和「剩下的」，剩一個時交給 base case。圖右邊的兩個筆記是筆者的補充：**加法是從右邊開始做的**，回傳型別是**第一個參數的型別**；「編譯期」做的是產生這 4 個函式，加法本身在執行期才做。

**怎麼認出來**：
- 函式參數是 `const std::vector<T>&`，但呼叫端每次都是臨時建 `vector` 只為了傳進去。
- 函式參數有 `...`、裡面用 `va_list`／`va_arg`。
- `print2(a, b)`、`print3(a, b, c)` 一組只差參數個數的多載。

### 2.1 相關語言規則地圖

```text
C      va_list / va_arg（Mistake 40）
C++11  可變參數樣板、sizeof...、完美轉送 std::forward<Args>(args)...   ---- 本篇主角
C++14  std::index_sequence
C++17  fold expression (args + ...)、if constexpr 取代遞迴的 base case
C++20  concept／requires 限制參數包的型別
```

---

## 3. 判斷與修正流程

入口：要寫一個參數個數不固定的函式

```text
參數個數不固定 ->
    參數都是同一型別、個數在執行期才知道？
        是 -> 傳容器（或 std::span）＋標準演算法（Mistake 13）
    個數在寫程式時就知道（呼叫端直接列出來）？
        是 -> 可變參數樣板                                              ## 4.3
            C++17 以上？-> 用 fold expression，不用寫遞迴和 base case   ## 4.3
            回傳型別要寫 T（第一個參數的型別）嗎？（重點關注）         ## 4.4
                參數會混 int 和 double -> 回傳 auto，交給編譯器推導
            要限制型別或至少一個參數？-> requires / concept            ## 4.4
    在用 va_list？-> 換掉：型別錯了是未定義行為                        ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：先打包成 `vector`（Listing 4.1）

> "However, this benefit comes at a cost: the developer must create the container, package the parameters into it, and pass it as an argument to the function." — Ch4 §4.1 Mistake 18 / Problem

```cpp
// 原書 Listing 4.1（註解是筆者加的）
template <typename T>
T sum(T initial, const std::vector<T>& vals) {
    T sum = initial;
    // ⚠ int 跟 size_t 比較（Mistake 6），其實 std::accumulate 就能做（Mistake 13）
    for (int i = 0; i < vals.size(); ++i)
        sum += vals[i];
    return sum;
}
int main() {
    // 建容器、放值：都是打包的雜事
    std::vector<int> intvalues;
    for (int i = 1; i < 10; ++i)
        intvalues.push_back(i);
    // 最後才真的解決問題
    std::cout << sum(0, intvalues) << '\n';
    // ...
}
```

### 4.2 Analysis：打包是純粹的額外負擔

> "The construction of this structure is pure overhead; it is not part of the problem being solved but a necessary step to aggregate values into a usable form." — Ch4 §4.1 Mistake 18 / Analysis

> 📝 **筆者註記**：原書說 Listing 4.1 的做法「is recommended in a previous section」。前面的章節其實是推薦**統一初始化**（Mistake 14），用 `sum(0, {1, 2, 3})` 或 `std::vector<int>{1, 2, 3}` 就不用 `push_back` 迴圈了，打包的負擔沒有原書示範的那麼大。

### 4.3 Solution：遞迴樣板，或 fold expression（Listing 4.2）

> "To achieve this templatized variadic pattern, first, write the base case, and then, write the recursive case. That’s it!" — Ch4 §4.1 Mistake 18 / Solution

```cpp
// 原書 Listing 4.2（註解是筆者加的）
// base case：只有一個參數
template <typename T>
T sum(T t) { return t; }
// 一般情況：第一個 + 剩下的總和
template <typename T, typename... Pack>
T sum(T t, Pack... remaining) { return t + sum(remaining...); }
int main() {
    std::cout << sum(3, 4) << '\n';
    std::cout << sum(3, 4, 5) << '\n';
    std::cout << sum(3, 4, 6, 7) << '\n';
}
```

原書最後建議用 C++17 的 fold expression，不需要 base case：

```cpp
template <typename T, typename... Pack>
T sum(T t, Pack... remaining) {
    // 左 fold：((t + r1) + r2) + …
    return (t + ... + remaining);
}
```

```text
$ g++ -std=c++20 -Wall -Wextra m018-variadic.cpp -o x && ./x      # g++ 11.4
sum(3, 4)=7  sum(3, 4, 5)=12  sum(3, 4, 6, 7)=20
sum_fold(3, 4, 6, 7)=20
```

> 📝 **筆者註記**：原書稱單一參數的版本是「a specialization of the general template」。它其實是另一個**多載**的函式樣板，不是特化；兩者都符合 `sum(7)` 時，編譯器依「部分排序（partial ordering）」選比較特定的非可變參數版本。

> 📝 **筆者註記**：原書說「templates … are evaluated at compile time, saving runtime costs」。編譯期做的是**產生**這些函式，加法還是在執行期做：`-O0` 時 `sum(3, 4, 6, 7)` 真的有 4 次函式呼叫；`-O2` 時常數才被折成一個 `movl $20, %eax`，而參數是變數時仍然是兩個加法指令（4.4）。

### 4.4 實測：回傳型別、加法順序、型別限制

*(筆者補充)* `notes/ch04/code/m018-variadic.cpp`：

```text
sum(1, 2.5)=3  ← T 是 int，2.5 被截掉
sum(2.5, 1)=3.5
sum_auto(1, 2.5)=3.5
sum_fold(string("a"), "b", "c")=abc
sum_checked(1, 2, 3.5)=6.5
sum_c(3, 1.0, 2.0, 3.0)=6
sum_c(3, 1, 2, 3)=1.85411e-309  ← 傳 int 給 va_arg(double)：未定義行為
```

**陷阱一：回傳型別固定成第一個參數**。`sum(1, 2.5)` 的 `T` 是 `int`，`2.5` 加完又轉回 `int`。`-Wall -Wextra` 不警告，`-Wconversion` 才會說 `conversion from ‘double’ to ‘int’ may change value`。修法是讓編譯器推導：

```cpp
template <typename... Args>
auto sum_auto(Args... args) { return (args + ...); }
```

**陷阱二：遞迴版是從右邊加**。`sum(std::string("a"), "b", "c")` 先算 `sum("b", "c")`，也就是兩個 `const char*` 相加：

```text
$ g++ -std=c++20 -DSTR m018-variadic.cpp
error: invalid operands of types ‘const char*’ and ‘const char*’ to binary ‘operator+’
```

fold 版 `(t + ... + remaining)` 是左 fold，先算 `string + "b"`，就沒問題。

**限制型別**。C++20 可以用 `requires` 要求「至少一個參數、而且都是算術型別」，錯誤訊息會直接說哪個條件不成立：

```cpp
template <typename... Args>
    requires (sizeof...(Args) > 0 && (std::is_arithmetic_v<Args> && ...))
auto sum_checked(Args... args) { return (args + ...); }
```

```text
$ g++ -std=c++20 -DCHECKED_STR m018-variadic.cpp     # sum_checked(std::string("a"), "b")
note: the expression ‘(is_arithmetic_v<Args> && ...) [with Args = {std::__cxx11::basic_string<char, …>, const char*}]’ evaluated to ‘false’

$ g++ -std=c++20 -DEMPTY m018-variadic.cpp           # sum()
error: no matching function for call to ‘sum()’
```

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 可變參數樣板（variadic template） | 接受任意個數樣板參數的樣板，C++11 |
| 參數包（parameter pack） | `typename... Ts` 或 `Ts... args`，代表零個或多個 |
| 展開（pack expansion） | `args...`，把參數包攤開 |
| fold expression | `(args + ...)`，用一個二元運算子把整包合起來，C++17 |
| base case | 遞迴的終點：這裡是只有一個參數的 `sum` |
| 部分排序（partial ordering） | 多個樣板都符合時，選「比較特定」的那個的規則 |
| `va_list` | C 的可變參數機制，沒有型別檢查 |

---

## 6. 重點整理

**原書 Recommendations**
- 參數個數不固定時，用可變參數樣板乾淨地處理。
- 避免用 C++11 以前的方式（`va_list`）處理可變參數。

**筆者實務補充**
- C++17 起優先用 fold expression，不用寫 base case 和遞迴；遞迴版的加法是從右邊做的。
- 回傳型別寫 `T` 會被第一個參數決定，`sum(1, 2.5)` 得到 3；用 `auto`。
- 參數同型別、個數執行期才知道，還是傳容器比較對。俗話：一包東西交給編譯器拆，比自己先裝箱再寄過去省事。

- **See also**：[Mistake 40](../ch06/m040-using-varargs-for-variable-parameter-lists.md)（C 的 varargs）、[Mistake 13](../ch03/m013-writing-common-algorithms.md)（`std::accumulate`）、[Mistake 14](../ch03/m014-not-using-uniform-initialization.md)（大括號建容器）。
- **所以呢**：下一篇 [Mistake 19](m019-using-global-namespace-enums.md) 換個題目：`enum` 的名字放在全域，會跟別人撞名。
