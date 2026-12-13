# Mistake 95：低估並少用了運算式（Underusing expressions）

> 原書：Ch12 §12.5（Part 3 Classic (premodern) C++ ／ 第 12 章 General coding）｜分類：有效性（effectiveness）、可讀性（readability）｜最低標準：C++98

許多開發者習慣把所有條件判斷都寫成 `if / else` 陳述句（statement），卻忘了 `if / else` 本身不會產出值。遇到像「依條件輸出不同文字」或「依條件決定變數初值」的場合時，被迫要嘛把整段輸出敘述複製貼上兩遍、要嘛先宣告一個可變區域變數再於分支裡賦值；反觀善用三元條件運算子（ternary operator，`?:`）這類運算式（expression），能直接產出值，一次消除重複程式碼與多餘狀態。

---

## 1. 基本概念

- **陳述句（statement）與運算式（expression）的差別**：在 C++ 裡，陳述句（如 `if / else`、`for`、`while`）用來控制執行流程，本身**不會產出值**，無法直接嵌在另一個運算式裡面；運算式（如 `a + b`、函式呼叫、三元運算子 `cond ? a : b`）會進行求值並產生結果（具型別與值類別），可以直接作為函式引數、串流輸出項目或變數初始值。
- **三元條件運算子（ternary / conditional operator，`?:`）**：C++ 唯一接受三個運算元的運算子，語法為 `condition ? expr_true : expr_false`。它具備短路求值特性——只會求值被選中的那一條分支，並以兩條分支的共同型別產出結果。
- **運算子優先權（operator precedence）**：串流插入運算子 `<<` 的優先權**高於**三元運算子 `?:`。因此把 `?:` 寫在 `std::cout << ...` 裡面時，**必須用小括號 `(...)` 包起來**，否則編譯器會先結合 `std::cout << condition`，導致編譯錯誤或印出錯誤結果。
- **四種常見條件寫法與適用場景比較** *(筆者補充)*：

| 寫法 | 屬於陳述句或運算式 | 可直接初始化 `const` 變數嗎？ | 最適合的場景 |
| --- | --- | --- | --- |
| `if / else` 敘述 | 陳述句（無回傳值） | 否（須先宣告非 `const` 再賦值） | 各分支有多行步驟或不同副作用（side effects） |
| 三元運算子 `cond ? a : b` | 運算式（產出值） | **可以** | 單純二選一產出值（輸出片段、參數、初值） |
| 巢狀三元運算子 `a ? b : c ? d : e` | 運算式（產出值） | 可以，但可讀性急劇下降 | **建議避免**；改寫為獨立輔助函式或 `if / return` |
| 立即呼叫 Lambda（IIFE，C++11） | 運算式（產出值） | **可以** | 多分支或複雜計算，但仍希望初始化 `const` 變數 |

> "A solid discussion concerning the difference and use of if/else statements and the ternary expression needs to be included. Statements do not return a value; expressions always do." — Ch12 §12.5 Mistake 95 / Problem

---

## 2. 錯誤長什麼樣（全景）

![Mistake 95 陳述句與運算式結構對照及優先權注意](figs/m095-stmt-vs-expr.png)

- **辨識特徵（code smell）**：
  - `if` 與 `else` 兩條分支裡的程式碼幾乎一模一樣，只有其中一個字串字面值、數值或變數不同（特別常見於 `std::cout` 日誌與格式化輸出）。
  - 為了避開重複輸出，改成在 `if` 前先宣告一個預設建構的可變區域變數（例如 `std::string msg;`），再於 `if`／`else` 分別賦值，導致該變數失去 `const` 保護。
  - 若改用三元運算子卻忘了加括號（例如 `std::cout << isEven(n) ? "even" : "odd";`），`g++ -Wall -Wextra` 會對 `"even"` 與 `"odd"` 發出 `-Wunused-value` 警告（若後面還接著 `<< '\n'` 則直接編譯失敗）。
- **出事層級**：**維護期（maintainability／重複程式碼容易修改漏掉一處）**；若忘了括號導致優先權錯誤，則會升級為**編譯期錯誤**或**執行期邏輯錯誤**（印出 `1`／`0` 而非字串）。

### 2.1 相關語言規則地圖

```text
C++98  三元條件運算子 ?:（[expr.cond]）         ---- 運算式，可產出值且僅求值選中分支（本篇核心）
C++98  運算子優先權：<<（第 7 級）高於 ?:（第 16 級）---- 嵌入 std::cout 時務必加小括號 (...)
C++11  IIFE Lambda [&]{ ... }()                ---- 當條件太複雜不適合 ?: 時，仍能以運算式初始化 const
C++17  std::string_view                        ---- ?: 搭配字串字面值可零配置直接初始化 const string_view
```

---

## 3. 判斷與修正流程

入口：在 code review 看到一段 `if / else`，兩條分支的結構幾乎相同，或只為了給同一個變數賦值。

```text
檢查 if / else 的兩條分支是否都在「產出同型別的值」或「執行幾乎相同的單一敘述」？
    不是（分支包含多行操作、不同副作用或資源管理）->
        保留 if / else 陳述句，不要硬塞成三元運算子                                 ## 4.3
    是 -> 判斷條件與兩個結果是否簡短清楚（不需多層巢狀）？
        是 -> 改用三元運算子 (cond ? valTrue : valFalse) 取代 if / else            ## 4.1 / 4.2 / 4.3
            是否嵌在 std::cout << ... 或複合運算式中？
                是 -> 務必加上小括號 (...) 防止優先權誤解並提升可讀性               ## 4.3 / 4.4
            相同輸出模式是否在同一函式重複出現多次？
                是 -> 進一步抽成具名輔助函式（例如 printParity(n)）                 ## 4.3 / 4.4
        不是（分支超過兩種或邏輯複雜）->
            若需初始化 const 變數，可抽成輔助函式或使用 C++11 IIFE Lambda          ## 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：用 `if / else` 陳述句重複撰寫幾乎相同的輸出（Listing 12.9）

> "Consider the following code, where the predicate isEven decides which path to follow from the if test. The true path executes the statement following the if keyword, and the false path executes the statement following the else keyword, if it exists." — Ch12 §12.5 Mistake 95 / Problem

延續上一篇 `Listing 12.8`，雖然 `isEven()` 已經精簡成一行，但 `main()` 裡面為了印出偶數或奇數，仍然用了兩大段重複的 `if / else` 輸出敘述：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 12.9，補上 #include <iostream> 以便編譯）
#include <iostream>

bool isEven(int n) {
    return n % 2 == 0;
}

int main() {
    int n = 42;
    // ⚠ if 與 else 的輸出骨架完全重複，唯一差別只有 "even" 與 "odd"
    if (isEven(n))
        std::cout << n << " is even\n";
    else
        std::cout << n << " is odd\n";
    ++n;
    // ⚠ 同一組重複結構又出現第二次
    if (isEven(n))
        std::cout << n << " is even\n";
    else
        std::cout << n << " is odd\n";
    return 0;
}
```

如果日後想把輸出格式從 `"42 is even\n"` 改成 `"42 -> even\n"`，開發者必須修改四個地方；少改一個就會造成輸出格式不一致。

### 4.2 Analysis：為什麼 `if / else` 必然導致重複或額外變數？

> "The if/else statement cannot return a value but can only compute it. The computation code is often duplicated across the true and false paths, making the code verbose and slightly more complicated to read." — Ch12 §12.5 Mistake 95 / Analysis

根源在於語法本質：`if / else` 是**陳述句**而非**運算式**，它無法把「`"even"` 或 `"odd"`」這個選擇結果直接交給外層的 `std::cout << ...`。因此在只用 `if / else` 的前提下，開發者只有兩條退路：
1. **在兩條分支重複執行整個動作**（如 `Listing 12.9` 把整行 `std::cout << n << " is ...\n"` 寫兩遍）。
2. **先在外部宣告一個區域變數**，再在 `if` 與 `else` 分別賦值，最後統一輸出——雖然消除了重複輸出，卻平白多出一個非 `const` 的暫存變數。

### 4.3 Solution：改用三元運算式並以括號清楚界定（Listing 12.10）

> "The ternary operator, essentially an if/else structure, is an expression that can produce a value. Using the operator as an expression means values can be directly computed without assigning a local variable or duplicating code." — Ch12 §12.5 Mistake 95 / Solution

> "The expression should be enclosed in parentheses to prevent the compiler from getting confused. Almost as significant, the parentheses delineate the expression from its surrounding code, making it easier to read." — Ch12 §12.5 Mistake 95 / Solution

改用三元運算子 `?:` 後，條件選擇變成一個直接產出字串指標的運算式，整段輸出立刻收斂為單一敘述：

```cpp
// 正確寫法（節錄自原書 Listing 12.10，補上 #include <iostream>）
#include <iostream>

bool isEven(int n) {
    return n % 2 == 0;
}

int main() {
    int n = 42;
    // 以三元運算式直接產出 "even" 或 "odd"，並用小括號避免 << 與 ?: 優先權衝突
    std::cout << n << " is " << (isEven(n) ? "even" : "odd") << '\n';
    ++n;
    std::cout << n << " is " << (isEven(n) ? "even" : "odd") << '\n';
    return 0;
}
```

原書同時給出兩個務實平衡點：第一，並不是要把所有 `if / else` 都硬改成三元運算子，而是挑選「單純選擇值」的情境（尤其是輸出敘述與初始化）；第二，在 `Recommendations` 中作者也坦承 `Listing 12.10` 的兩行 `std::cout` 仍有重複，實務上更理想的做法是把輸出邏輯抽成一個小函式。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch12/code/m095-if-else-verbose.cpp`](code/m095-if-else-verbose.cpp) 與 [`notes/ch12/code/m095-ternary-expr.cpp`](code/m095-ternary-expr.cpp)）。

**1. 錯誤示範（原書 Listing 12.9）與修正版（原書 Listing 12.10 + 延伸測試）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch12/code/m095-if-else-verbose.cpp -o /tmp/m095-bad && /tmp/m095-bad
42 is even
43 is odd

$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch12/code/m095-ternary-expr.cpp -o /tmp/m095-good && /tmp/m095-good
=== 1. 原書 Listing 12.10 ===
42 is even
43 is odd
=== 2. 抽成輔助函式 + const 直接初始化 ===
100 label = even
7 is odd
=== 3. 忘了加括號的優先權陷阱（<< 高於 ?:）===
without parens: 1  <-- 實際只印出布林值 1！
```

**2. 實測補充：若真的漏掉小括號，`g++ 11.4.0` 會發出什麼警告／錯誤？**

若寫成 `std::cout << n << " is " << isEven(n) ? "even" : "odd";`（省略括號），因為 `<<` 優先權高於 `?:`，會被解析成 `(std::cout << n << " is " << isEven(n)) ? "even" : "odd"`，開啟 `-Wall -Wextra` 會出現：

```text
warning: second operand of conditional expression has no effect [-Wunused-value]
warning: third operand of conditional expression has no effect [-Wunused-value]
```

而若後面再接上 `<< '\n'`，更會因嘗試對 `"odd"` 與 `'\n'` 執行位元左移而直接編譯失敗（`error: invalid operands of types ‘const char [4]’ and ‘char’ to binary ‘operator<<’`）。這正印證了原書強調務必加上小括號的原因。

### 4.5 筆者補充：型別相容性、IIFE 與原書小註記

*(筆者補充)* 使用三元運算式時，實務上有四個細節值得掌握：

1. **讓變數維持 `const`（以及初始化參考）**：三元運算式在現代 C++ 中最大的價值之一，就是能直接初始化 `const` 變數（如 `const std::string_view label = isEven(k) ? "even" : "odd";`）或參考（`const T& ref = cond ? a : b;`），避免先預設建構再於 `if / else` 裡賦值的效能損耗與可變狀態風險。
2. **第二與第三運算元的型別相容性**：`cond ? a : b` 要求 `a` 與 `b` 必須能推導出共同型別（例如 `"even"` 是 `const char[5]`、`"odd"` 是 `const char[4]`，兩者都會衰變成 `const char*`）。若混用不相容型別會編譯失敗；若一邊是 `std::string`、另一邊是 `const char*`，會隱含建構暫時 `std::string` 物件。
3. **複雜條件請用輔助函式或 IIFE Lambda**：三元運算子一旦寫成兩層以上巢狀（`a ? b : c ? d : e`），可讀性反而比 `if / else` 更糟。需要多分支計算又想初始化 `const` 變數時，C++11 起可使用立即呼叫 Lambda（IIFE：`const auto label = [&] { ... }();`）或獨立輔助函式。
4. **原書小註記／精確度補充**：
   - 原書 `Listing 12.9` 與 `Listing 12.10` 省略了 `#include <iostream>`（本機範例已補齊）。
   - 原書 Problem 提及 `"Statements do not return a value; expressions always do."`；就 C++ 標準術語嚴格來說，求值型別為 `void` 的運算式（例如呼叫回傳 `void` 的函式）並不產出值，但就「陳述句 vs 運算式」的語言設計對比而言，作者的直覺說明非常貼切。另外 Problem 結尾有一處雙句點筆誤 `"if it exists.."`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 陳述句（statement） | 控制執行流程的語法單元（如 `if / else`、`for`、`return`），本身不產出值 |
| 運算式（expression） | 經求值後具型別與值類別、能參與更大算式或初始化的語法單元（如 `?:`、算術與比較運算） |
| 三元條件運算子（ternary / conditional operator，`?:`） | 依條件選擇並僅求值兩個運算元之一的運算式，常作為有回傳值的精簡版 `if / else` |
| 運算子優先權（operator precedence） | 決定無括號時相鄰運算子結合順序的規則；`<<` 優先權高於 `?:` |
| IIFE（Immediately Invoked Function Expression） | 定義後立刻加上 `()` 呼叫的 Lambda 運算式，可用於複雜邏輯的 `const` 變數初始化 |

---

## 6. 重點整理

**原書 Recommendations**
- 善用三元運算子直接計算出值，消除多餘的區域變數與重複程式碼；同時留意原書示範 `Listing 12.10` 仍重複了兩次輸出，實務上更應將該邏輯抽進獨立函式。
- 檢視程式中的輸出敘述（output statements），這類場景特別常受惠於三元運算式寫法。

**筆者實務補充**
- 在 `std::cout << ...` 等複合運算式內使用 `?:` 時，**一律加上小括號 `(...)`**，避免因 `<<` 優先權高於 `?:` 而踩雷。
- 避免巢狀三元運算子；只用在簡短清晰的二選一求值，多分支複雜邏輯交給輔助函式或 IIFE Lambda。

- **See also**：
  - [Mistake 94：Failing to return directly computed Boolean values](m094-failing-to-return-directly-computed-boolean-values.md)（在回傳布林值時直接回傳比較運算式，連 `if / else` 與 `?:` 都不必寫）
  - [Mistake 96：Using extraneous else keywords](m096-using-extraneous-else-keywords.md)（當確實需要使用 `if` 陳述句時，如何消除多餘的 `else` 關鍵字）
- **所以呢**：當條件邏輯只是單純二選一產出值時，用三元運算式就能擺脫冗長的 `if / else`；但當函式需要處理多種邊界條件、提早拋出例外或提早返回，還是得寫 `if` 陳述句——下一篇 Mistake 96 就要看如何刪掉多餘的 `else`，讓函式的主邏輯不再被埋在層層縮排裡。
