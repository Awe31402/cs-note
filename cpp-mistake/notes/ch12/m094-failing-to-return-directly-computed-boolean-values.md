# Mistake 94：沒有直接回傳已算出的布林值（Failing to return directly computed Boolean values）

> 原書：Ch12 §12.4（Part 3 Classic (premodern) C++ ／ 第 12 章 General coding）｜分類：可讀性（readability）、有效性（effectiveness）｜最低標準：C++98

寫一個回傳 `bool` 的判斷函式時，若先宣告多餘的區域布林變數，再用 `if / else` 根據比較運算式分別指定 `true` 或 `false` 後才 `return`，雖然程式結果沒錯，卻把原本一行就能看懂的邏輯拉成五六行。這種寫法不只徒增閱讀雜訊與認知負擔，更暴露出對「運算式本身就有型別與值」的理解不足，日後修改條件時還容易不小心把 `true`／`false` 寫反或漏掉分支。

---

## 1. 基本概念

- **謂詞（predicate）**：接收輸入參數、回傳布林值（`bool`，即 `true` 或 `false`）以判斷某個條件是否成立的函式，例如 `isEven(int n)`、`empty()` 或傳給標準演算法的條件函式。
- **布林運算式（Boolean expression）**：在 C++ 中，關係運算子（`==`、`!=`、`<`、`<=`、`>`、`>=`）與邏輯運算子（`&&`、`||`、`!`）的求值結果**本身就是 `bool` 型別**，不需要經過 `if` 陳述句再手動翻譯成 `true` 或 `false`。
- **直接回傳運算式（direct return）**：原書同時指出，這項原則不只適用於布林謂詞；任何函式只要計算結果本身就是最終回傳值、後續不再修改或重用，就不必多開一個中介區域變數承接，直接 `return` 該運算式即可。
- **四種常見的「布林回傳冗餘寫法」與直接寫法對照** *(筆者補充)*：

| 冗餘寫法（code smell） | 問題點 | 直接回傳寫法 | 備註 |
| --- | --- | --- | --- |
| `if (cond) return true; else return false;` | 把 `bool` 拆成兩條分支再吐回同一個 `bool` | `return cond;` | 若 `cond` 非 `bool`（如指標或整數），宜明寫 `cond != nullptr` 或 `cond != 0` |
| `bool ok = false; if (cond) ok = true; else ok = false; return ok;` | 多出無意義的可變區域變數與雙重賦值 | `return cond;` | 原書 `Listing 12.7` 即屬此類 |
| `if (cond) return false; else return true;` | 用分支手動反轉布林值 | `return !cond;` | 簡單條件優先改寫成正向比較（例如 `n % 2 != 0`） |
| `return cond ? true : false;` | 以三元運算子包一層空殼 | `return cond;` | 在 `cond` 已是 `bool` 時完全多餘 |

> "Frequently, functions that determine the truth or falsehood of something are written. Such a function is called a predicate—it returns a Boolean true or false value." — Ch12 §12.4 Mistake 94 / 導言

---

## 2. 錯誤長什麼樣（全景）

![Mistake 94 布林運算式繞遠路與直接回傳對照](figs/m094-bool-flow.png)

- **辨識特徵（code smell）**：
  - 函式回傳型別是 `bool`，主體出現 `bool result = false;`、`if (expr) result = true; else result = false; return result;`，或 `if (expr) return true; else return false;`。
  - 函式內宣告一個區域變數、只賦值一次且下一行立刻 `return` 該變數，中間沒有任何除錯、記錄或二次加工需求。
  - 編譯器警告與靜態分析：這類寫法在語法與語意上皆合法，`g++ -Wall -Wextra` **不會發出任何警告**；但靜態分析工具（如 `clang-tidy` 的 `readability-simplify-boolean-expr`）會明確標記並建議簡化為直接回傳。
- **出事層級**：**維護期（maintainability／可讀性）**（在 `-O2` 最佳化下兩者產生的機器碼幾乎相同，真正受傷的是閱讀速度、審查成本，以及日後重構時不小心在其中一條分支寫錯值或反轉邏輯的風險）。

### 2.1 相關語言規則地圖

```text
C++98  關係與邏輯運算子回傳 bool                ---- n % 2 == 0 本身就是 bool（本篇核心）
C++11  constexpr 函式                          ---- 單行直接 return 天然適合標成 constexpr
C++11  整數除法與取餘朝零截斷（[expr.mul]）     ---- -3 % 2 固定為 -1，判奇偶寫 == 0 / != 0 才安全
C++17  [[nodiscard]] 屬性                      ---- 謂詞函式若忽略回傳值毫無意義，可防誤用
```

---

## 3. 判斷與修正流程

入口：在 code review 看到一個回傳 `bool`（或單純計算數值）的函式，內部先建了區域變數再搭配 `if / else` 賦值回傳。

```text
檢查函式是否只為了把某個運算式的結果轉成回傳值？
    是 -> 運算式本身已經是回傳型別（例如 n % 2 == 0 就是 bool）嗎？
        是 -> 直接移除區域變數與 if/else，改為 return expr;                     ## 4.1 / 4.2 / 4.3
            是否為純計算謂詞且無副作用？
                是 -> 可再評估加上 constexpr、noexcept、[[nodiscard]]           ## 4.4 / 4.5
        不是（例如指標或整數轉 bool）->
            改寫成明確的比較運算式（如 ptr != nullptr、count > 0）後直接回傳      ## 4.5
    不是（中介值會重複使用、或拆出區域變數能大幅提升複雜算式的可讀性／除錯性）->
        保留語意清楚的區域變數（甚至標為 const），確認無多餘分支後再回傳          ## 4.2 / 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：用區域變數與 `if / else` 包裝已經算好的布林值（Listing 12.7）

> "The hidden problem is that the developer needs to recognize that the result of the modulus computation is the result that gets returned. The if test determines the value of the calculation, figures out the computed value, and sets the variable to that result. The variable contains precisely what the computation does—nothing is gained by the if test." — Ch12 §12.4 Mistake 94 / Problem

原書 `Listing 12.7` 以判斷偶數的 `isEven()` 為例，示範了新手與冗長風格程式碼中極常見的寫法：先宣告區域變數 `even`，再用 `if / else` 檢查 `n % 2 == 0` 並分別賦值，最後才回傳 `even`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 12.7，補上 #include <iostream> 以便編譯）
#include <iostream>

bool isEven(int n) {
    // ⚠ 多餘的區域變數：除了暫存比較結果之外沒有任何用途
    bool even = false;
    // ⚠ n % 2 == 0 的求值結果本來就是 bool，卻又用 if/else 拆成兩條分支
    if (n % 2 == 0)
        even = true;
    else
        even = false;
    // ⚠ 繞了一圈才回傳原本就已經算出來的值
    return even;
}
```

這段程式碼雖然完全正確，卻把「回傳 `n % 2 == 0`」這件單純的事膨脹成 6 行主體。每次有人讀到 `isEven()`，都得先追蹤區域變數 `even` 的初始值，再檢查 `if` 與 `else` 兩條分支有沒有漏寫或寫反，最後才能確認它其實只是在回傳 `n % 2 == 0`。

### 4.2 Analysis：什麼時候才需要中介區域變數？

> "Using a local variable to store the intermediate value of a computation is frequently necessary. However, there is no need to keep the value in cases where the calculation is the result." — Ch12 §12.4 Mistake 94 / Analysis

原書的分析切中要點：使用區域變數存放計算的中間結果，在許多情境下確實很有價值——例如一個中間結果會被多次引用、或是把過長的複合運算式拆成有名字的步驟讓讀者一目了然。但在 `isEven()` 這類案例裡，**計算的產出本身就是最終答案**，`even` 這個變數既沒有縮短算式，也沒有被二次使用，反而強迫程式多做一次「`bool` → `if` 分支 → 賦值給 `bool` → `return`」的無效往返。

### 4.3 Solution：直接回傳運算式結果（Listing 12.8）

> "The isEven function should remove the if test code and return the computation result. This approach is far more readable, much easier to write, and demonstrates a better understanding of the relationship between the computation and the returned value." — Ch12 §12.4 Mistake 94 / Solution

修正方式非常直接：刪掉區域變數與整個 `if / else`，直接回傳 `n % 2 == 0`：

```cpp
// 正確寫法（節錄自原書 Listing 12.8，補上 #include <iostream>）
#include <iostream>

bool isEven(int n) {
    // 直接回傳布林運算式的計算結果：1 行完成、零多餘分支
    return n % 2 == 0;
}
```

原書也特別提醒，這項技巧不只限於布林謂詞。對於一般非布林函式（例如 `double rectangleArea(double w, double h)`），只要算出的值不需要再修改或重複使用，直接寫 `return w * h;` 同樣能讓函式保持精短清晰。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch12/code/m094-verbose-bool.cpp`](code/m094-verbose-bool.cpp) 與 [`notes/ch12/code/m094-direct-bool.cpp`](code/m094-direct-bool.cpp)）。

**1. 錯誤示範（原書 Listing 12.7）：能編譯無警告，輸出正常但寫法冗長**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch12/code/m094-verbose-bool.cpp -o /tmp/m094-bad && /tmp/m094-bad
42 is even
43 is odd
```

**2. 修正版與延伸實測（原書 Listing 12.8 + 負數奇偶與非布林直接回傳）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch12/code/m094-direct-bool.cpp -o /tmp/m094-good && /tmp/m094-good
=== 1. 原書 Listing 12.8 ===
42 is even
43 is odd
=== 2. 負數邊界與直接回傳延伸 ===
-4: isEven=true, isOddSafe=false, (v%2==1)=false
-3: isEven=false, isOddSafe=true, (v%2==1)=false
0: isEven=true, isOddSafe=false, (v%2==1)=false
7: isEven=false, isOddSafe=true, (v%2==1)=true
area(3.5, 2.0) = 7
```

從實測第 2 段可以順帶驗證一個實務重點：`-3 % 2` 的結果是 `-1`，因此 `n % 2 == 0` 判斷偶數對負數依然正確，但若想寫 `isOdd(int n)` 則**務必寫 `return n % 2 != 0;`**，寫成 `n % 2 == 1` 會把 `-3` 誤判成非奇數（輸出為 `false`）。

### 4.5 筆者補充：負數取餘、現代 C++ 標記與原書小註記

*(筆者補充)* 實務上寫簡短謂詞函式時，還有三個值得留意的細節：

1. **負數取餘與安全寫法**：自 C++11 起，標準明定整數除法朝零截斷（`[expr.mul]/4`），故 `(a / b) * b + a % b == a`，`-3 % 2` 保證等於 `-1`。因此判斷偶數用 `n % 2 == 0`、判斷奇數用 `n % 2 != 0`（而非 `== 1`）才對所有正負整數都成立。
2. **搭配現代 C++ 屬性強化意圖**：像 `isEven()` 這類純謂詞，在 C++11 起可標記 `constexpr` 與 `noexcept`（讓編譯期也能計算），C++17 起可再加上 `[[nodiscard]]`，避免呼叫端誤寫 `isEven(n);` 卻忘記使用回傳值。
3. **何時「不要」強行塞成單行**：若回傳的布林運算式包含三、四個以上的複合條件（例如多組 `&&`／`||` 混合邊界檢查），拆出命名清楚的 `const bool` 中介變數（如 `const bool inRange = ...; const bool isAuthorized = ...; return inRange && isAuthorized;`）反而比把所有條件擠在一行更好讀——重點是消滅「毫無資訊量的 `if/else` 轉手」，而不是盲目追求單行。
4. **原書小註記／勘誤**：
   - 原書 `Listing 12.7` 與 `Listing 12.8` 省略了 `#include <iostream>`（本機範例已補齊）。
   - 原書導言與 Solution 結尾有兩處雙句點排版筆誤（`"value.."`、`"returned value.."`），不影響語意。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 謂詞（predicate） | 評估條件並回傳布林值（`true` 或 `false`）的函式或可呼叫物件 |
| 布林運算式（Boolean expression） | 求值結果型別為 `bool` 的運算式（例如比較運算 `==`、`!=` 與邏輯運算 `&&`、`||`） |
| 中介區域變數（intermediate local variable） | 在函式內暫存計算中間結果的區域變數；若僅存一次就立刻回傳且無助命名，則屬多餘 |
| 靜態分析（static analysis） | 不執行程式即掃描原始碼找出潛在缺陷與不良慣用法的工具（如 `clang-tidy`） |

---

## 6. 重點整理

**原書 Recommendations**
- 保持函式簡短且精煉（keep functions short and succinct）。
- 只要可行，直接回傳計算結果（不只限於布林謂詞，非布林計算函式亦同），不要再用多餘的區域變數與 `if / else` 多此一舉。

**筆者實務補充**
- 若條件來源不是 `bool`（例如整數旗標或指標），改寫成明確的比較運算式（`x != 0`、`ptr != nullptr`）再直接 `return`，既精簡又不靠隱含轉型。
- 在 CI 啟用 `clang-tidy` 的 `readability-simplify-boolean-expr` 規則，能自動抓出這類多餘的布林分支包裝。

- **See also**：
  - [Mistake 95：Underusing expressions](m095-underusing-expressions.md)（如何用三元運算式進一步精簡 `if / else` 結構）
  - [Mistake 96：Using extraneous else keywords](m096-using-extraneous-else-keywords.md)（消除 `if / else` 結構中多餘的 `else` 關鍵字）
  - [Mistake 30：Using integers for Boolean values](../ch05/m030-using-integers-for-boolean-values.md)（為何應使用 `bool` 而非整數表示真假）
- **所以呢**：剛把 `isEven()` 裡多餘的 `if / else` 縮成一行 `return n % 2 == 0;`，但回頭看 `Listing 12.8` 的 `main()`，裡面還是寫了兩段重複的 `if (isEven(n)) std::cout << ... else std::cout << ...`——下一篇 Mistake 95 就要用**三元運算式（ternary operator）**把這類重複的條件陳述句一併簡化。
