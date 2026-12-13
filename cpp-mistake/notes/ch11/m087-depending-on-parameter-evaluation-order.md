# Mistake 87：依賴函式引數的求值順序（Depending on parameter evaluation order）

> 原書：Ch11 §11.7（Part 3 Classic (premodern) C++ ／ 第 11 章 Functions and coding）｜分類：正確性（correctness）／可讀性（readability）｜最低標準：C++98（C++17 變更引數求值為不定序）

許多開發者為了少打幾行字，會在函式呼叫的引數列裡直接塞入遞增（`++loc`）或其他副作用，並理所當然地以為 C++ 會「由左到右」依序求值。然而 C++ 標準從未規定函式引數的求值順序——同一行程式碼在 `clang++` 上可能由左到右「碰巧跑對」，換到 `g++` 上卻由右到左靜默算出完全相反的結果，在 C++14 以前甚至直接構成未定義行為（UB）。

---

## 1. 基本概念

- **副作用（side effect）**：表達式求值時除了產出數值之外，對程式狀態造成的改變（例如修改變數 `++loc`、寫入記憶體或 I/O 輸出）。
- **引數（argument）與參數（parameter）**：呼叫點傳入的表達式稱為引數（或稱實參），函式定義列中的變數稱為參數（或稱形參）。*(註：原書 §11.1 採用 argument／parameter，但在本節 §11.7 的 NOTE 中特別說明，為配合舊文獻慣例暫用 parameter 指呼叫點引數、formal parameter 指函式參數；本筆記正文統一以「引數」稱呼叫點表達式以免混淆。)*
- **定序關係（sequencing rules）與 C++17 `P0145R3` 關鍵演進** *(筆者補充：依 C++ 標準 `[intro.execution]` 與 `[expr.call]`)*：

| 定序關係 | 英文術語 | 兩段求值可以交錯嗎？ | 順序固定嗎？ | 同時讀寫同一純量變數的後果 | 常見例子 |
| --- | --- | --- | --- | --- | --- |
| 先於定序 | sequenced before | 不可以 | **固定**（前者完整完成後才算後者） | **完全定義、可攜** | 獨立語句（`;` 分隔）、`&&`、`||`、內建 `,` 運算子、`?:` 條件式 |
| 不定序（C++17 引數） | indeterminately sequenced | 不可以（完整切開） | **未指定**（A 先或 B 先皆合法） | **未指定行為（unspecified behavior）**，不再是 UB，但結果仍視編譯器而定 | C++17 起函式呼叫的多個引數 `f(a, b)`（如 `isIncreasing(values[loc], values[++loc])`） |
| 未定序 | unsequenced | **可以交錯** | **未指定** | **未定義行為（undefined behavior, UB）** | C++14 及以前的函式引數 `f(a, b)`；**任何標準下**同一算式的 `values[loc] + values[++loc]`、`i++ + ++i` |
| 有保證的特定順序（C++17 新增） | guaranteed evaluation order | 不可以 | **固定** | 依標準指定方向執行 | C++17 起 `a.b`、`a[b]`、`a << b`、`a >> b`（左先於右）；指定運算 `b = a`（右先於左） |

> "Evaluation order is specified in many cases, and a developer soon develops an intuition about how to write code to use this order. For example, the more complex for loop has a particular order in which each section is evaluated. Evaluating parameters seems straightforward because they are usually a copy of some value, a pointer, or a reference to a variable." — Ch11 §11.7 Mistake 87 / 開頭導論

---

## 2. 錯誤長什麼樣（全景）

![g++ 11.4 與 clang++ 14 引數求值順序差異及修正對照](figs/m087-eval-order-compare.png)

- **辨識特徵（code smell）**：
  - 同一個函式呼叫的多個引數裡，出現同一個變數且至少一處帶有修改副作用（例如 `f(values[loc], values[++loc])`、`f(i, i++)`、`f(readNext(), readNext())`）。
  - 函式呼叫的引數同時呼叫兩個會讀寫共享狀態（如全域變數、串流、迭代器）的函式，且結果依賴誰先執行。
  - **編譯器警告**：開啟 `-Wall` 時：
    - `g++ 11.4` 發出 `warning: operation on 'loc' may be undefined [-Wsequence-point]`。
    - `clang++ 14` 發出 `warning: unsequenced modification and access to 'loc' [-Wunsequenced]`。
  - **Sanitizer 盲區**：`-fsanitize=undefined`（UBSan）在執行期**不會**偵測引數求值順序問題，因此編譯器警告與 code review 是第一道也是最重要的防線。
- **出事層級**：**執行期（runtime）**（邏輯靜默出錯、跨編譯器／跨平台／切換 Debug 與 Release 最佳化等級時行為分裂；C++14 以前屬 UB，C++17 起屬未指定行為）。

### 2.1 相關語言規則地圖

```text
C++98/11/14  [expr.call] 引數求值 unsequenced      ---- 同變數讀寫跨引數直接是 UB
C++17        P0145R3 引數改為 indeterminately seq. ---- 跨引數不再交錯（非 UB），但順序依然未指定！
C++17        P0145R3 修正 << / >> / [] / = 順序    ---- std::cout << a << b 保證左到右，但 f(a, b) 仍沒有！
C++98~20     分號語句邊界（sequenced-before）       ---- 把帶副作用的表達式拆成獨立語句，順序 100% 確定
C++11/20     std::is_sorted / std::ranges::is_sorted ---- 檢查遞增序列的標準演算法，根本無需手寫索引遞增
```

---

## 3. 判斷與修正流程

入口：在 code review 看到函式呼叫 `func(expr1, expr2, ...)` 的引數列表內含有 `++`、`--`、`=` 或具狀態副作用的函式呼叫。

```text
檢查函式呼叫的所有引數 expr1, expr2, ...：
    各引數彼此完全無共享狀態／無副作用嗎？
        是 -> 安全，任何求值順序結果都相同
        否（至少一個引數會修改另一引數會讀取或修改的狀態，例如 values[loc] 與 values[++loc]）->
            問題嚴重度：
                - C++14 及以前（或在同一算式內如 a[i] + a[++i]）：直接是未定義行為（UB）  ## 4.2 / 4.5
                - C++17 以上（跨函式引數）：未指定行為，g++ 與 clang++ 跑出不同結果！     ## 4.1 / 4.4
            怎麼改？
                步驟 1：把有副作用的求值拆出來，在呼叫前以獨立語句依序賦值給區域變數        ## 4.3
                步驟 2：檢查能不能進一步消除索引遞增，改用標準演算法（如 std::is_sorted）   ## 4.4 / 4.5
            驗證：用 -Wall -Wextra 編譯確認零 -Wsequence-point / -Wunsequenced 警告      ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：在函式引數裡偷塞 `++loc` 省行數（Listing 11.11）

> "We will assume our developer is keen on reducing the number of keystrokes used to call a function and decides to introduce some side effects in parameter passing. Ostensibly, this will reduce the number of lines of code, since the updates to the parameters are part of the function call." — Ch11 §11.7 Mistake 87 / Problem

原書 `Listing 11.11` 想用 `isIncreasing(int a, int b)` 逐一檢查 `values` 陣列中相鄰兩元素是否滿足遞增（`a <= b`），卻為了省一行把 `++loc` 直接塞進第二個引數：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 11.11，補上 #include <iostream> 與 <vector>）
#include <iostream>
#include <vector>

bool isIncreasing(int a, int b) {
    return a <= b;
}

int main() {
    std::vector<int> values;
    for (int i = 0; i < 10; ++i)
        values.push_back(i + 1);
    int loc = 0;
    while (loc < 9) {
        // ⚠ 致命錯誤：同時在兩個引數中讀取與遞增 loc，依賴未指定的求值順序！
        if (!isIncreasing(values[loc], values[++loc]))
            break;
    }
    if (loc == 9)
        std::cout << "success\n";
    else
        std::cout << "failure\n";
    return 0;
}
```

寫出這行程式的開發者，心裡想的是：先拿 `values[0]` 當 `a`，再把 `loc` 加 1 拿 `values[1]` 當 `b`——看似精簡帥氣，實則埋下了跨編譯器分裂的地雷。

### 4.2 Analysis：標準不保證由左到右，不同編譯器結果天差地遠

> "C++ does not guarantee which parameter is evaluated first; in my setup, the right-most parameter is evaluated first, incrementing loc and then determining its value. Afterward, the value at loc is established and passed to the function as the first parameter. The result is that the same value is compared each time through the loop, not adjacent values. Further, the first element is never tested." — Ch11 §11.7 Mistake 87 / Analysis

這段程式碼在兩大主流編譯器（x86-64）上會走出截然不同的命運：
- **由右到左求值（`g++ 11.4` 實測）**：先算 `values[++loc]`，讓 `loc` 變成 `1` 並取出 `b = values[1]`；接著才算左邊的 `values[loc]`，此時 `loc` 已經是 `1`，於是拿到的是 **`a = values[1]`**！整個迴圈從頭到尾都在拿**同一個元素跟自己比**（`values[1] <= values[1]`、`values[2] <= values[2]`……），不只完全漏測第一個元素 `values[0]`，甚至連**嚴格遞減的陣列 `{5, 4, 3, 2, 1}` 都會被誤判成 `success`**！
- **由左到右求值（`clang++ 14` 實測）**：先算 `values[loc]` 取得 `a = values[0]`，再算 `values[++loc]` 取得 `b = values[1]`，結果「碰巧」如開發者所願。這種「在自己電腦上測試全過、換台 CI 機器或換個編譯器就出錯」的 bug 最難追查。

### 4.3 Solution：把表達式與副作用搬到函式呼叫之前（Listing 11.12）

> "To resolve this problem, make sure that parameters do not involve expressions. Evaluating expressions before calling the function will take a few extra keystrokes, but correctness is essential. The following code is more verbose; however, it is correct." — Ch11 §11.7 Mistake 87 / Solution

修正方法非常直接：把帶副作用的取值動作拆成函式呼叫前的兩行獨立語句。每一條以分號結尾的完整語句都建立了明確的「先於定序（sequenced-before）」邊界，徹底消滅任何模糊空間：

```cpp
// 正確寫法（節錄自原書 Listing 11.12，補上 #include <iostream> 與 <vector>）
#include <iostream>
#include <vector>

bool isIncreasing(int a, int b) {
    return a <= b;
}

int main() {
    std::vector<int> values;
    for (int i = 0; i < 10; ++i)
        values.push_back(i + 1);
    int loc = 0;
    while (loc < 9) {
        // 先以獨立語句完成求值與遞增，順序由標準 100% 保證
        int x = values[loc];
        int y = values[++loc];
        if (!isIncreasing(x, y))
            break;
    }
    if (loc == 9)
        std::cout << "success\n";
    else
        std::cout << "failure\n";
    return 0;
}
```

多敲的這兩行不只讓所有編譯器產生完全一致的行為，也讓任何讀到這段程式碼的人一眼看懂究竟是哪兩個元素在比較。

### 4.4 實測（本機編譯執行：`g++ 11.4` vs `clang++ 14`）

以下分別以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 與 `Ubuntu clang version 14.0.0-1ubuntu1.1` 實際編譯執行（完整程式碼見 [`notes/ch11/code/m087-eval-order-bad.cpp`](code/m087-eval-order-bad.cpp) 與 [`notes/ch11/code/m087-eval-order-good.cpp`](code/m087-eval-order-good.cpp)）。

**1. 錯誤版用 `g++ 11.4`（`-std=c++20`）：觸發 `-Wsequence-point` 警告，右到左求值導致遞減序列誤判為 `success`！**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch11/code/m087-eval-order-bad.cpp -o /tmp/m087-bad-g20 && /tmp/m087-bad-g20
notes/ch11/code/m087-eval-order-bad.cpp: In function ‘void run_test(const char*, const std::vector<int>&)’:
notes/ch11/code/m087-eval-order-bad.cpp:17:47: warning: operation on ‘loc’ may be undefined [-Wsequence-point]
   17 |         if (!isIncreasing(values[loc], values[++loc]))
      |                                               ^~~~~
=== Listing 11.11 遞增序列 {1, 2, 3, 4, 5} ===
  compare(2, 2) -> true
  compare(3, 3) -> true
  compare(4, 4) -> true
  compare(5, 5) -> true
result: success

=== 遞減序列 {5, 4, 3, 2, 1} ===
  compare(4, 4) -> true
  compare(3, 3) -> true
  compare(2, 2) -> true
  compare(1, 1) -> true
result: success
```

**2. 同一份錯誤版改用 `clang++ 14`（`-std=c++20`）：觸發 `-Wunsequenced` 警告，卻因左到右求值而印出 `failure`！**

```text
$ clang++ -std=c++20 -Wall -Wextra -O0 -g notes/ch11/code/m087-eval-order-bad.cpp -o /tmp/m087-bad-c20 && /tmp/m087-bad-c20
notes/ch11/code/m087-eval-order-bad.cpp:17:47: warning: unsequenced modification and access to 'loc' [-Wunsequenced]
        if (!isIncreasing(values[loc], values[++loc]))
                                 ~~~          ^
1 warning generated.
=== Listing 11.11 遞增序列 {1, 2, 3, 4, 5} ===
  compare(1, 2) -> true
  compare(2, 3) -> true
  compare(3, 4) -> true
  compare(4, 5) -> true
result: success

=== 遞減序列 {5, 4, 3, 2, 1} ===
  compare(5, 4) -> false
result: failure
```

*(註：同樣的程式碼以 `-std=c++14` 測試，`g++ 11.4` 與 `clang++ 14` 亦給出相同的 `-Wsequence-point`／`-Wunsequenced` 警告與完全對立的執行結果。)*

**3. 修正版（Listing 11.12 + `std::is_sorted`）：`g++ 11.4` 與 `clang++ 14` 皆 0 警告且輸出完全一致**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch11/code/m087-eval-order-good.cpp -o /tmp/m087-good-g20 && /tmp/m087-good-g20
=== Listing 11.12 遞增序列 {1, 2, 3, 4, 5} ===
  compare(1, 2) -> true
  compare(2, 3) -> true
  compare(3, 4) -> true
  compare(4, 5) -> true
result: success

=== Listing 11.12 遞減序列 {5, 4, 3, 2, 1} ===
  compare(5, 4) -> false
result: failure

std::is_sorted(inc) = true
std::is_sorted(dec) = false

$ clang++ -std=c++20 -Wall -Wextra -O0 -g notes/ch11/code/m087-eval-order-good.cpp -o /tmp/m087-good-c20 && /tmp/m087-good-c20
=== Listing 11.12 遞增序列 {1, 2, 3, 4, 5} ===
  compare(1, 2) -> true
  compare(2, 3) -> true
  compare(3, 4) -> true
  compare(4, 5) -> true
result: success

=== Listing 11.12 遞減序列 {5, 4, 3, 2, 1} ===
  compare(5, 4) -> false
result: failure

std::is_sorted(inc) = true
std::is_sorted(dec) = false
```

### 4.5 筆者補充：C++17 定序新規則、例外安全衍生坑，與原書重要勘誤

*(筆者補充)* 以下三點是原書未詳述、但面試與實務中極常考到的延伸，外加一處經本機實測確認的原書勘誤：

1. **C++17（`P0145R3`）到底改了什麼、沒改什麼？**
   - **改了什麼**：C++17 把函式引數之間從 **unsequenced（可交錯，同時讀寫屬 UB）** 改為 **indeterminately sequenced（不可交錯，順序未指定）**。這也順帶修補了 C++14 以前經典的記憶體洩漏坑 `f(std::unique_ptr<A>(new A), std::unique_ptr<B>(new B))`（早期可能先執行兩個 `new`、第二個拋例外時第一個還沒交給 `unique_ptr` 而洩漏；C++17 保證每個引數完整初始化完畢才換下一個，但實務上仍應優先用 `std::make_unique`）。
   - **沒改什麼**：函式引數之間**依然不保證左到右**！只要引數彼此共享狀態（如 `values[loc]` 與 `values[++loc]`），換編譯器就會跑出不同答案，而且**同一表達式內部的非定序運算**（例如 `values[loc] + values[++loc]`）在 C++17／C++20 依然是貨真價實的 **UB**。
2. **比 Listing 11.12 更乾淨的現代寫法**：連 `int y = values[++loc];` 其實都可以免去——改用標準演算法 `std::is_sorted(values.begin(), values.end())`（C++11，或 C++20 `std::ranges::is_sorted(values)`），或是把迴圈寫成 `for (std::size_t i = 0; i + 1 < values.size(); ++i)` 並呼叫 `isIncreasing(values[i], values[i + 1])`，徹底消除取值與遞增混在一起的風險。
3. **原書重要勘誤（經本機實測核實）**：
   - 原書 `Listing 11.11` 定義 `isIncreasing` 為 `return a <= b;`，輸入為遞增序列 `{1..10}`；然而 `Analysis` 卻宣稱 `"All should work as expected, yet the loop fails on the first iteration."`。事實上，當 `g++` 由右到左求值時，每次比對的是**同一個元素**（`2 <= 2`、`3 <= 3`……），因為用的是 **`<=`** 而非 `<`，每一次回傳的都是 **`true`**，迴圈**並不會**在第一輪失敗，而是靜默印出 `success`！唯有把比較改為嚴格遞增 `a < b` 才會第一輪失敗；而用遞減序列 `{5, 4, 3, 2, 1}` 更能凸顯這個 bug 的致命性——`g++` 竟然把遞減序列誤判成 `success`！
   - 原書 `Listing 11.11` 與 `Listing 11.12` 均省略 `#include <iostream>` 與 `#include <vector>`（本機範例已補齊）。
   - 本節開頭 NOTE 改採「呼叫端稱 parameter、函式簽章稱 formal parameter」，與原書 §11.1（argument／parameter）的自訂慣例相反，閱讀原書時需留意詞彙指涉。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 引數求值順序（argument evaluation order） | 呼叫函式時，各個傳入引數表達式被計算的先後次序；C++ 標準不保證由左到右 |
| 副作用（side effect） | 表達式求值過程中對記憶體、變數或外部狀態造成的改變（如 `++loc`、寫入變數） |
| 先於定序（sequenced before） | 標準保證表達式 A 的值計算與所有副作用皆嚴格先於表達式 B 完成的關係 |
| 不定序（indeterminately sequenced） | C++17 起函式引數間的關係：A 與 B 不會交錯執行，但誰先誰後未指定（unspecified behavior） |
| 未定序（unsequenced） | A 與 B 的求值與副作用可能任意交錯；若對同一純量同時寫入與讀寫，即構成未定義行為（UB） |
| `-Wsequence-point` / `-Wunsequenced` | GCC 與 Clang 分別用來警告「未定序或依賴求值順序的變數修改」的編譯器警告旗標 |

---

## 6. 重點整理

**原書 Recommendations**
- 絕不在函式引數裡使用帶有副作用的表達式，因為 C++ 並未指定引數的求值順序。
- 盡量減少（甚至徹底杜絕！）只為了省幾個按鍵而寫出的「耍小聰明」程式碼；多打幾行字把意圖表達清楚、確保正確性，永遠更划算。

**筆者實務補充**
- 開啟 `-Wall -Wextra` 並重視 `-Wsequence-point`（GCC）與 `-Wunsequenced`（Clang）警告，必要時在 CI 同時跑 `g++` 與 `clang++`；記住 C++17 雖把函式引數從 UB 放寬為不定序，但順序**依然未指定**，不可依賴。

- **See also**：
  - [11.1 Design considerations](11.1-design-considerations.md)（原書對純函式、副作用與 argument／parameter 的設計原則）
  - [Mistake 88：Passing excessive parameters](m088-passing-excessive-parameters.md)（避免函式參數過多導致呼叫端容易出錯）
  - [Mistake 100：Ignoring compiler warnings](../ch12/m100-ignoring-compiler-warnings.md)（為何絕不能忽視 `-Wsequence-point` 等編譯器警告）
- **所以呢**：把引數裡的副作用清乾淨，確保每個引數都能獨立、確定地求值；接下來當一個函式的參數越加越多、呼叫端開始記不住誰排第幾個時該怎麼辦？下一篇 [Mistake 88](m088-passing-excessive-parameters.md) 就要談「傳遞過多參數」的解法。
