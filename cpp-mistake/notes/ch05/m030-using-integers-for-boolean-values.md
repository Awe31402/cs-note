# Mistake 30：用整數當布林值（Using integers for Boolean values）

> 原書：Ch5 §5.5（Part 2 Transitional C++ ／ 第 5 章 C idioms）｜分類：正確性、可讀性｜最低標準：C++98（`bool`）；禁止 `++bool` 要 C++17

早期 C 沒有布林型別，大家用 `int` 加 `TRUE`／`FALSE` 常數來假裝。問題是 `int` 能做的事太多：可以 `++`、可以存 42，而且 C 函式回傳的「真」常常不是 1（`isalpha('a')` 在本機回傳 1024），一寫 `== TRUE` 就錯。用 `enum` 好一點，但每個專案的寫法不一樣。C++ 的 `bool` 只有 `true`、`false` 兩個值，任何非 0 的值存進去都會變成 `true`，C++17 起連 `++` 都不准。

---

## 1. 基本概念

> "The main problem with representing a Boolean value as any data type other than a Boolean is that of intent." — Ch5 §5.5 Mistake 30 / Analysis

| 寫法 | 值的範圍 | 存 42 會怎樣 | `++` |
| --- | --- | --- | --- |
| `int` 加 `TRUE`／`FALSE` | 任何整數 | 就是 42 | 可以 |
| `enum BOOL { FALSE, TRUE }` | `FALSE`、`TRUE` | 編譯錯誤 | 編譯錯誤 |
| `bool` | `false`、`true` | 變成 `true`（值是 1） | C++17 起錯誤 |

- **轉成 `bool` 的規則**：0（或空指標）變 `false`，其他都變 `true`。這是有定義的行為。
- `bool` 用在算術時會**提升（promotion）**成 `int`：`true + true` 是 2。
- C 從 C99 起有 `_Bool`／`<stdbool.h>`，C23 起 `bool`、`true`、`false` 變成關鍵字。

---

## 2. 錯誤長什麼樣（全景）

![三種布林的比較](figs/m030-bool-kinds.png)

`int` 版本什麼都可以做；`enum` 版本擋住了 `++` 和亂給值；`bool` 擋住 `++`，收到 42 時會正規化成 `true`。最容易出事的是第三列：拿 `int` 跟 `TRUE`（1）比。

**怎麼認出來**：
- `#define TRUE 1`、`const int FALSE = 0;`、`typedef int BOOL;`。
- 函式回傳 `int` 表示成功／失敗、是／否。
- `if (x == TRUE)`、`if (flag == 1)`（應該寫 `if (x)`）。
- `++flag`、`flag = 2` 這種對「布林」做算術的程式碼。

### 2.1 相關語言規則地圖

```text
C89       沒有布林型別，用 int
C++98     bool、true、false；++bool 合法（但結果一定是 true）
C99       _Bool、<stdbool.h>
C++17     ++bool 變成錯誤（--bool 從一開始就不行）
C23       bool、true、false 變成 C 的關鍵字
```

---

## 3. 判斷與修正流程

入口：一個只有「是／否」兩種狀態的變數或回傳值

```text
是／否 ->
    用 bool 宣告                                                ## 4.3
    要從 C 函式的 int 結果來？（重點關注）
        不要寫 == TRUE、== 1；直接 if (r) 或先存成 bool          ## 4.4
    想 toggle？-> b = !b，不要 ++                               ## 4.4
    其實不只兩種狀態（例如「未知」）？-> enum class 或 std::optional<bool>
    很多個 bool 參數？-> 改成 enum class，呼叫端才看得懂 f(true, false, true)
```

---

## 4. 詳細分析

### 4.1 Problem：`int` 和 `enum` 模擬布林（Listing 5.9、5.10）

> "Naturally, since a Boolean value is implemented as an integer, anything an integer can do, a Boolean variable can as well." — Ch5 §5.5 Mistake 30 / Problem

```cpp
// 原書 Listing 5.9（註解是筆者加的）
const int TRUE = 1;
const int FALSE = 0;
int main() {
    int truth = FALSE;
    std::cout << "truth is " << (truth ? "real" : "illusory") << "\n";
    // 布林 ++ 是什麼意思？
    ++truth;
    std::cout << "truth is " << (truth ? "real" : "illusory") << "\n";
    // 不是 TRUE 也不是 FALSE
    truth = 42;
    std::cout << "truth is " << (truth ? "real" : "illusory") << "\n";
    return 0;
}
```

```cpp
// 原書 Listing 5.10（註解是筆者加的）
enum BOOL { FALSE, TRUE };
int main() {
    BOOL truth = FALSE;
    std::cout << "truth is " << (truth ? "real" : "illusory") << "\n";
    // 只能給 FALSE 或 TRUE
    truth = TRUE;
    std::cout << "truth is " << (truth ? "real" : "illusory") << "\n";
    return 0;
}
```

### 4.2 Analysis：整數能做的事太多，enum 沒有標準

> "An integer representation permits operations that have no meaning but are legal." — Ch5 §5.5 Mistake 30 / Analysis

### 4.3 Solution：用 `bool`（Listing 5.11）

> "As of C++17, the ability to increment a bool variable was removed; this change improves the correctness of the set of operations of the data type." — Ch5 §5.5 Mistake 30 / Solution

```cpp
// 原書 Listing 5.11（註解是筆者加的）
int main() {
    bool truth = false;
    std::cout << "truth is " << (truth ? "real" : "illusory") << "\n";
    // C++17 起編譯錯誤（4.4）
    ++truth;
    std::cout << "truth is " << (truth ? "real" : "illusory") << "\n";
    // 合法：42 變成 true
    truth = 42;
    std::cout << "truth is " << (truth ? "real" : "illusory") << "\n";
    return 0;
}
```

> 📝 **筆者註記**：
> - Listing 5.11 標題是「Using the bool data type」，看起來像正確示範，但裡面有 `++truth;`。用原書推薦的 C++17 以上編譯會**直接失敗**（4.4）；C++14 以下只是警告。比較好的理解是：這是一個「反面」範例，C++17 會擋住 `++`，但擋不住 `truth = 42`。
> - 原書說「The language standard does not define behavior for values other than 0 or 1; anything else is undefined behavior」。這句容易誤解：**`truth = 42` 不是 UB**，標準規定它轉成 `true`（實測印 1）。UB 只發生在繞過型別、直接改 `bool` 的位元組時（例如 `memcpy` 一個 2 進去），那時 g++ 和 clang 的結果不一樣（4.4）。

### 4.4 實測

*(筆者補充)* `notes/ch05/code/m030-bool.cpp`：

```text
$ g++ -std=c++20 -Wall -Wextra m030-bool.cpp -o x && ./x       # g++ 11.4，零警告
isalpha('a') = 1024
isalpha('a') == TRUE ? 否
if (isalpha('a'))    ? 是
bool truth = 42 → 1
sizeof(bool) = 1
bool d = isalpha('a') → 1, d == true ? 1
```

1. **`== TRUE` 的陷阱**：glibc 的 `isalpha` 回傳 1024（它查表後取出一個位元），所以 `isalpha('a') == TRUE` 是「否」。`if (r)` 或先存成 `bool` 才對。（`isdigit('5')` 在本機剛好回傳 1，因為 g++ 用內建版本把它換成比較運算；加 `-fno-builtin` 改呼叫 glibc 的函式，就變成 2048。同一行程式碼，換個編譯選項就換答案。）
2. **Listing 5.11 的 `++truth`**（`-DBOOK511`）：

```text
-std=c++20, g++    error: use of an operand of type ‘bool’ in ‘operator++’ is forbidden in C++17
-std=c++20, clang  error: ISO C++17 does not allow incrementing expression of type bool [-Wincrement-bool]
-std=c++14, g++    warning: use of an operand of type ‘bool’ in ‘operator++’ is deprecated [-Wdeprecated]
```

3. **Listing 5.10 的 `enum BOOL`**：`t = 1;` → `error: invalid conversion from ‘int’ to ‘BOOL’`；`++t;` → `error: no match for ‘operator++’ (operand type is ‘BOOL’)`。所以 enum 確實比 int 嚴格。
4. **真正的 UB**（`-DBADBYTE`，`memcpy` 一個 2 到 `bool` 裡）：

```text
g++   -O0/-O2   bad = 2, !bad = 3, bad == true ? 2
clang -O0/-O2   bad = 0, !bad = 1, bad == true ? 0
```

   g++ 印出「`!bad` 是 3」這種不可能的值，clang 則把它當成 `false`。正常寫程式碰不到這種情況，但從檔案或網路直接把位元組讀進 `bool` 時要小心。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| `bool` | C++ 的布林型別，值只有 `true`、`false` |
| 布林轉換（boolean conversion） | 0／空指標變 `false`，其他變 `true` |
| 整數提升（integral promotion） | `bool`、`char` 等在算術時先變成 `int` |
| `-Wincrement-bool` | clang 對 `++bool` 的診斷，C++17 起是錯誤 |
| `<cctype>` 函式 | `isalpha`、`isdigit` 等，回傳「非 0」表示真，不保證是 1 |

---

## 6. 重點整理

**原書 Recommendations**
- 表示真假時用標準的 `bool`，能動又能表達意圖。
- 只給 `bool` 變數 `false` 或 `true`，不要給別的值。
- 盡量用 C++17 以上編譯，`bool` 的規則更嚴。

**筆者實務補充**
- 絕不寫 `== TRUE`、`== 1`：C 函式的「真」常常不是 1（`isalpha` 回傳 1024）。
- 存 42 進 `bool` 是合法的（變成 `true`），真正的 UB 是繞過型別改它的位元組。
- 三種以上狀態用 `enum class`；一長串 `bool` 參數也改成 `enum class`，呼叫端才看得懂。俗話：是就是、不是就是不是，別讓 42 來湊熱鬧。

- **See also**：[Mistake 27](m027-depending-on-macros.md)（`#define TRUE` 的巨集版本）、[Mistake 19](../ch04/m019-using-global-namespace-enums.md)（`enum class`）、[Mistake 94](../ch12/m094-failing-to-return-directly-computed-boolean-values.md)（直接回傳布林運算式）。原書本節沒有列 See also。
- **所以呢**：下一篇 [Mistake 31](m031-using-c-style-casts.md)：C 式轉型 `(T)x` 什麼都能轉，所以很危險。
