# Mistake 40：使用 C 風格可變參數清單（varargs）（Using varargs for variable parameter lists）

> 原書：Ch6 §6.5（Part 2 Transitional C++ ／ 第 6 章 Better premodern C++）｜分類：正確性（correctness）／有效性（effectiveness）／可讀性（readability）｜最低標準：C++98（現代替代：`std::initializer_list` 與 variadic templates 為 C++11、fold expression 為 C++17）

當函式需要接收不固定數量的參數時，沿用 C 語言的刪節號 `...`（varargs）搭配 `va_start`/`va_arg`/`va_end` 巨集，等於**親手關掉編譯器對參數型別與數量的所有檢查**。只要多傳少傳一個參數、或傳錯一個型別（例如傳 `double` 卻用 `va_arg(args, int)` 讀），編譯器零警告放行，執行期卻會從錯誤的暫存器撈出垃圾值且默默算出錯誤結果。

---

## 1. 基本概念

- **C 可變參數（varargs / ellipsis `...`）**：透過 `<cstdarg>` 提供的 `va_list`、`va_start`、`va_arg`、`va_end` 巨集，在執行期逐一依「呼叫者與被呼叫者口頭約定好的數量與型別」讀取額外參數。被呼叫端完全不知道實際傳了幾個參數、各是什麼型別，也無法安全傳遞非 trivially copyable 的 C++ 物件（如 `std::string`）。
- **`va_start(ap, last_named)` 規則**：第二個引數**必須**是刪節號 `...` 之前最後一個具名參數；填成更前面的參數在標準下屬未定義行為。
- **預設引數提升（default argument promotions）**：傳入 `...` 的 `float` 會自動提升為 `double`，`char`/`short`/`bool` 會自動提升為 `int`，極易讓 `va_arg` 填錯型別。
- **四種可變數量參數方案比較** *(筆者補充)*：

| 方案 | 最低標準 | 型別安全 | 需手動傳長度 `len`？ | 適用情境 |
| --- | --- | --- | --- | --- |
| C varargs（`...`＋`va_*`，本篇錯誤） | C89 / C++98 | **無（完全關閉檢查）** | 是（極易傳錯） | 僅為相容既有 C ABI，不應新寫 |
| `const std::vector<T>&`（原書修正） | C++98 | 編譯期檢查 | 否（自帶 `size()`） | 執行期動態長度的同型別序列 |
| `std::initializer_list<T>` | C++11 | 編譯期檢查＋擋窄化 | 否（自帶 `size()`） | 呼叫點直接寫 `{1, 2, 3}` 的同型別輕量清單 |
| Variadic templates / fold expression | C++11 / C++17 | 編譯期完整檢查 | 否（編譯期展開） | 異質型別、零開銷泛用函式（見 [Mistake 18](../ch04/m018-not-using-variadic-templates.md)） |

> "Effectively, using the C-based varargs turns off any validation, leaving the results to the developer. As should be assumed, mismatched types will cause undefined behavior. Worse, the sum function might return a value that does not disclose its compromising unwillingness to crash." — Ch6 §6.5 Mistake 40 / Analysis

---

## 2. 錯誤長什麼樣（全景）

![Mistake 40：C varargs 暫存器錯位與無型別檢查 vs C++ 型別安全替代方案](figs/m040-varargs-abi.png)

- **辨識特徵（code smell）**：
  - 函式簽章結尾出現 `...`，函式內呼叫 `va_list`、`va_start`、`va_arg`、`va_end`，而且通常伴隨一個手動傳入的 `int len`／`int count` 或哨兵終止值（如 `nullptr` / `-1`）。
  - 呼叫端不小心把 `double` 傳進期待 `int` 的 varargs 函式，或 `len` 寫大於實際傳入個數——在 x86-64 SysV ABI 下，浮點數放在 `XMM0–XMM2`，`va_arg(args, int)` 卻去讀未初始化的整數暫存器 `RDX/RCX/R8`，**零編譯警告、不當機，直接回傳一串看似整數的垃圾總和**。
  - 若傳入非 trivial C++ 物件（如 `std::string`），在 C++11 起屬條件支援（GCC 會發出警告或拒絕編譯，視型別而定）。
- **出事層級**：**執行期（runtime）**（靜默資料錯亂、越界讀取暫存器／堆疊、未定義行為）。

### 2.1 相關語言規則地圖

```text
C++98  <cstdarg> va_start / va_arg        ---- 無型別與數量檢查，傳錯即 UB（本篇反例）
C++98  template + const std::vector<T>&   ---- 原書解法：型別安全且容器自帶長度
C++11  std::initializer_list<T>           ---- 支援 sum(0, {1, 2, 3})，大括號自動擋窄化
C++11  Variadic templates (Args...)       ---- 型別安全的異質可變參數（見 Mistake 18）
C++17  Fold expressions (init + ... + a)  ---- 一行寫完型別安全、無遞迴負擔的可變參數加總
```

---

## 3. 判斷與修正流程

入口：在 code review 看到函式簽章含 `...` 或 `<cstdarg>` 的 `va_*` 巨集。

```text
看到函式使用 ... / va_list ->
    參數在執行期才動態決定長度，且全為同型別？
        是 -> 改傳 const std::vector<T>&（或 C++20 std::span<const T>）       ## 4.3 / 4.4
    參數在呼叫點以固定清單列出，且全為同型別？
        是 -> C++11 起可用 std::initializer_list<T>（呼叫端寫 {1, 2, 3}）      ## 4.4 / 4.5
    參數數量不定，且可能混合不同型別（如 int + double 或自訂物件）？
        是 -> C++11/17 起改用 variadic templates / fold expression             ## 4.4 / 4.5
              （詳見 Mistake 18）
    真的只是為了相容 C 介面？
        是 -> 把 varargs 隔離在最外層 C wrapper，內部立刻轉回型別安全 C++      ## 4.2
```

---

## 4. 詳細分析

### 4.1 Problem：`va_start` 填錯引數卻「看似正常運作」（Listing 6.9）

> "The va_start macro needs to know two facts; the first is where the argument list is, and the second is the last-named parameter before the variable arguments. In this case, initial should have been used, not len. While certainly not recommended, this strange approach seems to work (determining why this is the case is left to the curious reader)." — Ch6 §6.5 Mistake 40 / Problem

⚠ 錯誤示範（節錄自原書 `Listing 6.9`，完整對照程式見 [`notes/ch06/code/m040-varargs-bug.cpp`](code/m040-varargs-bug.cpp)）：

```cpp
int sum(int len, int initial, ...) {
    int sum = initial;
    va_list args;
    // ⚠ Bug：... 之前最後一個具名參數是 initial，不是 len（UB！）
    va_start(args, len);
    for (int i = 0; i < len; ++i)
        sum += va_arg(args, int);
    va_end(args);
    return sum;
}

int main() {
    std::cout << sum(9, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9) << '\n';
    std::cout << sum(3, 5, 1, 2, 3) << '\n';
    return 0;
}
```

在現代 x86-64 GCC 上，`va_start` 是編譯器內建函式（`__builtin_va_start`），編譯器雖會發出警告 `second parameter of 'va_start' not last named argument [-Wvarargs]`，但仍自動調整到真正的第一個可變參數位置，於是這段有 UB 的程式看起來竟然跑出正確的 `45` 與 `11`。

### 4.2 Analysis：「沒當機」不代表「程式碼是對的」

> "Note The fact that a system has worked as “expected” by no means suggests the code is correct or working as expected. It only means no apparent failure occurred." — Ch6 §6.5 Mistake 40 / Analysis

就算修好 `va_start(args, initial)`，varargs 根本性的危險依然存在：
1. **傳錯型別靜默算錯**：呼叫 `sum(3, 0, 1.5, 2.5, 3.5)` 時，`g++ -Wall -Wextra` **0 警告**；執行期在 x86-64 SysV ABI 下，三個 `double` 進了浮點暫存器 `XMM0`–`XMM2`，函式內的 `va_arg(args, int)` 卻從整數暫存器 `RDX`/`RCX`/`R8` 抓出垃圾位元加總，回傳一串毫無意義的負數（如 `-1358407362`）。
2. **傳錯長度 `len` 越界讀取**：呼叫 `sum(5, 0, 10, 20)` 只傳 2 個數卻寫 `len=5`，函式會無條件往未知暫存器與堆疊再讀 3 次垃圾值，甚至觸發有號整數溢位 UB。

### 4.3 Solution：改用樣板與 `std::vector<T>`（Listing 6.10）

> "Both solutions offer the distinct advantage of preventing data types other than the element type from being added. Therefore, the compiler can achieve type safety. Consider the code in listing 6.10, where a vector is used and the need to pass a length is removed." — Ch6 §6.5 Mistake 40 / Solution

原書 `Listing 6.10` 將 `sum` 改成接收 `const std::vector<T>&` 的函式樣板，不僅把型別檢查完全交還給編譯器，也免去了容易填錯的 `len` 參數：

```cpp
template <typename T>
T sum(T initial, const std::vector<T>& vals) {
    T total = initial;
    // 註：原書寫 int i < vals.size() 會出 -Wsign-compare，實務改用 range-based for 或 size_t
    for (const auto& v : vals)
        total += v;
    return total;
}
```

### 4.4 實測（本機編譯執行）

以下以本機 `g++ 11.4.0` 搭配 `-fsanitize=address,undefined` 實測錯誤版（[`m040-varargs-bug.cpp`](code/m040-varargs-bug.cpp)）與四種型別安全替代版（[`m040-typesafe-alternatives.cpp`](code/m040-typesafe-alternatives.cpp)）：

**1. varargs 錯誤版：`-Wvarargs` 抓出 `va_start`，但傳 `double` 零警告且靜默算出一串垃圾值**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m040-varargs-bug.cpp -o /tmp/m040-bad && /tmp/m040-bad
notes/ch06/code/m040-varargs-bug.cpp:12:5: warning: second parameter of ‘va_start’ not last named argument [-Wvarargs]
sum_book_bug(9, 0, 1..9) = 45（預期 45）
sum_book_bug(3, 5, 1,2,3) = 11（預期 11）

=== 2. 修正 va_start 後，故意傳入錯誤型別（double）===
sum_fixed_vastart(3, 0, 1.5, 2.5, 3.5) = -1358407362（UB：讀到垃圾值）

=== 3. 修正 va_start 後，長度參數 len 大於實際參數數量 ===
notes/ch06/code/m040-varargs-bug.cpp:24:15: runtime error: signed integer overflow: -2079154544 + -1891464896 cannot be represented in type 'int'
sum_fixed_vastart(5, 0, 10, 20) = 324347856（UB：越界讀取）
```

**2. 型別安全替代方案（`std::vector`、`std::initializer_list`、C++11 variadic template、C++17 fold expression）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m040-typesafe-alternatives.cpp -o /tmp/m040-good && /tmp/m040-good
=== 1. 原書方案：std::vector<T> ===
sum_vector(0, {1..9})     = 45
sum_vector(5.0, {1,2,3})  = 11

=== 2. C++11：std::initializer_list<T> ===
sum_init_list(0, {1..9})  = 45
sum_init_list(5.0, {1.5, 2.5, 3.5}) = 12.5

=== 3. C++11 遞迴 variadic template ===
sum_variadic_cpp11(0, 1..9)      = 45

=== 4. C++17 fold expression（支援混合數值型別自動推導）===
sum_fold_cpp17(5, 1, 2, 3)       = 11
sum_fold_cpp17(0, 1.5, 2.5, 3.5) = 7.5
```

### 4.5 筆者補充：為什麼 C++17 fold expression 與 `std::initializer_list` 更順手

*(筆者補充)*
1. **C++11 `std::initializer_list<T>`**：若呼叫端只是想寫 `sum(0, {1, 2, 3, 4, 5})`，不需先建 `std::vector` 做 heap 配置；而且大括號初始化會在編譯期直接擋下 `double` 窄化成 `int` 的錯誤。
2. **C++17 fold expression**：寫成 `template <typename T, typename... Args> auto sum(T init, Args... args) { return (init + ... + args); }`，不僅完全型別安全，還能支援 `sum(0, 1.5, 2.5, 3.5)` 自動推導出 `double`（`7.5`），同時避開 [Mistake 18](../ch04/m018-not-using-variadic-templates.md) 中遞迴版以第一個參數型別截斷的陷阱。
3. **原書小註記**：`Listing 6.9` 省略 `#include <cstdarg>`／`<iostream>`；`Listing 6.10` 省略 `#include <iostream>`／`<vector>`，且 `for (int i = 0; i < vals.size(); ++i)` 觸發 `-Wsign-compare`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 可變參數清單（varargs / ellipsis `...`） | C 風格接收不定數量參數的語法，完全不做參數型別與數量檢查 |
| `va_list` / `va_start` / `va_arg` / `va_end` | `<cstdarg>` 中用於初始化、依型別取值與清理 C 可變參數清單的巨集 |
| `std::initializer_list<T>` | C++11 輕量唯讀檢視型別，讓函式直接接收 `{a, b, c}` 清單且保留編譯期型別安全 |
| 可變參數樣板（variadic template） | C++11 起的編譯期參數包機制（`typename... Args`），兼具彈性、型別安全與零執行期成本 |
| 折疊運算式（fold expression） | C++17 語法（如 `(init + ... + args)`），免去手寫遞迴終止多載即可展開參數包 |

---

## 6. 重點整理

**原書 Recommendations**
- 只要情況允許，一律避免使用 C 風格 varargs；既有程式碼中的 varargs 也應逐步移除並替換。
- 改用陣列或更佳的 `std::vector` 傳遞變動長度的同型別資料，同時保有彈性與編譯期型別安全。

**筆者實務補充**
- C++11 起呼叫端想直接寫清單可用 `std::initializer_list<T>`，需要異質型別與零開銷則用 C++11/17 variadic templates／fold expression——「跑起來沒當機」絕不等於程式沒 bug，別把型別檢查交給運氣。

- **See also**：
  - [Mistake 18：Not using variadic templates](../ch04/m018-not-using-variadic-templates.md)（現代 C++ 可變參數樣板詳解與遞迴版截斷陷阱）
  - [Mistake 36：Input and output using scanf and printf](m036-input-and-output-using-scanf-and-printf.md)（建立在 varargs 之上的 `scanf`/`printf` 為何缺乏型別安全）
- **所以呢**：解決了函式參數的隱藏陷阱後，下一個「程式碼看起來順序是對的、編譯器實際執行順序卻相反」的經典地雷出現在類別建構子裡——下一篇 [Mistake 41](m041-incorrect-class-initialization-order.md) 要看為什麼成員初始化串列的書寫順序會被編譯器忽略。
