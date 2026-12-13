# Mistake 83：未使用斷言檢查契約條件（Failing to use assertions）

> 原書：Ch11 §11.3（Part 3 Classic (premodern) C++ ／ 第 11 章 Functions and coding）｜分類：有效性／正確性（effectiveness & correctness）｜最低標準：C++98（`static_assert` 需 C++11）

開發階段最危險的心態就是「前置條件與邊界檢查明天再補」——因為明天永遠不會來，而潛伏在函式裡的隱性 bug（例如除數為 `0`）只會在數週後、等你早已忘記當初寫法時才突然引爆。只要在開發期順手寫下一行 `assert`，條件一被破壞程式就會當場中止並精準指向肇事行號，正式建置時再以 `-DNDEBUG` 零成本移除，是最便宜也最銳利的抓蟲利器。

---

## 1. 基本概念

- **軟體建構的兩個時間維度**：原書將程式生命週期切分為兩組時間階段——**編譯期 vs 執行期（compile time vs run time）**，以及**開發期 vs 正式營運期（development time vs production time）**。本篇主角 `assert` 鎖定的是**開發期的執行期檢查**。
- **三種需要驗證的函式契約（design-by-contract）**：
  - **前置條件（precondition）**：呼叫函式前必須成立的條件（如除數 `a != 0`、指標不可為空）。
  - **後置條件（postcondition）**：函式返回前保證達成的結果條件（如回傳索引落在合法範圍）。
  - **不變式（invariant）**：物件或迴圈在執行過程中恆常維持的一致性條件。
- **執行期斷言（`assert`）與 `NDEBUG` 巨集**：定義於 `<cassert>` 的巨集。在未定義 `NDEBUG` 時，若運算式為假，會印出失敗運算式、檔名、函式名與行號，並立刻呼叫 `std::abort()` 中止程式（**不做 stack unwinding**，保留現場給除錯器）；一旦在編譯選項加上 `-DNDEBUG`，前置處理器會將 `assert(...)` 展開為空操作 `((void)0)`，完全沒有執行期開銷。
- **四種契約／錯誤防線的適用時機比較** *(筆者補充)*：

| 機制 | 檢查時機 | 受 `-DNDEBUG` 影響？ | 失敗後果 | 適用對象 |
| --- | --- | --- | --- | --- |
| `static_assert(...)`（C++11） | **編譯期** | 否（永遠生效） | 編譯直接失敗 | 型別大小、對齊、樣板約束等常數條件 |
| `assert(...)`（`<cassert>`） | **開發期執行期** | **是**（`-DNDEBUG` 整行移除） | 印出位置並 `std::abort()` | 內部程式邏輯 bug（前置／後置條件、不變式） |
| 單元測試框架（Unit Tests） | **開發／CI 測試期** | 否（獨立測試程式） | 測試案例標記失敗 | 系統性驗證正常與邊界情境的「元程式碼（meta-code）」 |
| 例外／顯式錯誤處理（Ch10、M91） | **正式期執行期** | 否（永遠生效） | 拋出例外或回傳錯誤狀態 | 外部不可信輸入、檔案／網路／資源失敗 |

> "There are two temporal phases to developing a program—compile and run time—and two temporal phases to software construction—development and production time. This mistake focuses on the development phase of software construction." — Ch11 §11.3 Mistake 83

---

## 2. 錯誤長什麼樣（全景）

![Mistake 83：assert 執行機制（Debug vs -DNDEBUG）與三道契約防線](figs/m083-assert-modes.png)

- **辨識特徵（code smell）**：
  - 函式直接對參數執行有前提假設的危險運算（如 `b % a`、`b / a`、`*ptr`、`vec[i]`），開頭卻沒有任何 `assert` 宣告前置條件，也沒有文件或檢查防護。
  - 更糟的反例（原書 Recommendation #3）：在 `assert(...)` 裡面放了帶有副作用（side effect）的運算式，例如 `assert(++count > 0)` 或 `assert(initDevice() == true)`——在 Debug 版一切正常，切到 Release（`-DNDEBUG`）整段初始化或計數程式碼直接憑空消失！
  - 另一種反例：手動用 `#ifdef DEBUG ... #endif` 到處包住檢查碼，卻不知道直接用標準 `assert` 搭配 `-DNDEBUG` 就能乾淨無痕地開關。
- **出事層級**：**執行期（runtime）**（平時在正常資料下毫無徵兆，直到某天遇上壞資料觸發 `SIGFPE` 當機或靜默未定義行為；或是因為在 `assert` 內放副作用導致 Debug 與 Release 行為不一致）。

### 2.1 相關語言規則地圖

```text
C++98  <cassert> assert(expr) / NDEBUG   ---- 開發期契約檢查巨集；定義 NDEBUG 即編譯期移除（本篇核心）
C++98  std::abort()（無 stack unwinding）---- 斷言失敗直接終止並保留呼叫堆疊供 gdb 檢查現場
C++11  static_assert(cond, msg)          ---- 編譯期斷言，不受 NDEBUG 影響（C++17 起 msg 可省略）
C++98  整數除以零 / 取餘數為零 [expr.mul] ---- 標準明定為未定義行為（UB），x86_64 實測觸發 SIGFPE（見 M91）
```

---

## 3. 判斷與修正流程

入口：撰寫或審查一個對參數、回傳值或物件狀態有隱含假設（前置／後置條件或不變式）的函式。

```text
函式內部依賴某項假設（例如 a != 0、ptr != nullptr、sizeof(int) >= 4）->
    該條件在「編譯期」就能確定嗎？
        是 -> 使用 static_assert(...)（不受 NDEBUG 影響，0 執行期成本）             ## 4.4 / 4.5
        否（執行期條件）->
            這個違反可能來自「正式環境的外部不可信輸入／系統環境」嗎？
                是 -> 不可只靠 assert！須用 if 檢查、例外或錯誤處理（Ch10、M91）   ## 4.5
                否（屬於開發者內部程式契約／邏輯 bug）->
                    立刻在函式開頭（前置）或返回前（後置）寫上 assert(...)          ## 4.1 / 4.2 / 4.3
                    檢查兩件事：
                        1. assert 內的運算式是否完全無副作用（no side effects）？
                           有副作用 -> 移到 assert 外執行再檢查結果                ## 4.4
                        2. 正式版需要移除開銷時 -> 用編譯旗標 -DNDEBUG，勿手寫 #ifdef ## 4.3 / 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：拖延前置條件檢查，埋下除以零地雷（Listing 11.3）

> "Deferring preconditions, postconditions, and invariants is tempting but dangerous. Without sufficient testing, bugs will slip in and multiply." — Ch11 §11.3 Mistake 83 / Problem

原書 `Listing 11.3` 展示了一個看似無害的小函式 `divides(a, b)`，用來判斷 `a` 是否整除 `b`。因為實作只有短短一行，開發者很自然地省掉了任何前置條件檢查：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 11.3，補上 #include <iostream> 以便編譯）
#include <iostream>

// a 是否整除 b
bool divides(int a, int b) {
    // ⚠ 未檢查前置條件 a != 0；當 a == 0 時 b % a 為未定義行為（UB）
    return b % a == 0;
}

int main() {
    int x = 0;
    int y = 42;
    if (divides(x, y))
        std::cout << x << " divides " << y << '\n';

    return 0;
}
```

在多數正常測試情境下，這段程式碼表現完美，開發者對它的信心也日漸膨脹——直到某一天，相隔數週之後另一個模組不小心傳進了 `x = 0`，程式便毫無預警地炸裂。

### 4.2 Analysis：一直都在的隱性 bug 為何拖到最後才暴露

> "The cause is a division-by-zero problem, where bad input data causes the problem to surface. This bug has been there all along but was never exposed." — Ch11 §11.3 Mistake 83 / Analysis

`b % a` 依 C++ 標準在 `a == 0` 時屬於未定義行為（undefined behavior, UB；在 x86_64 Linux 上通常表現為硬體發出的 `SIGFPE` Floating point exception 當機）。這個 bug 從寫下 `divides()` 的第一秒就已經存在，卻因為兩個原因被掩蓋：
1. 沒有在函式入口明文宣告「`a` 不可為 `0`」的前置條件；
2. 缺乏針對邊界值（如 `0`、負數、極值）的單元測試，把「之後再補驗證」當成了拖延的藉口。

### 4.3 Solution：用 `assert` 在開發期當場揭露契約違反（Listing 11.4）

> "During development, one of the best ways to expose bugs is to write precondition and postcondition assertions. These little tests are brutal—the program crashes immediately if they fail. On the plus side, this is great, since the bug is exposed, and without stack unwinding, a debugger sets one in the exact area of the problem." — Ch11 §11.3 Mistake 83 / Solution

修正方式既快又直白：在函式入口補上 `assert(a != 0);`（需引入 `<cassert>`），將「除數不可為零」這條前置條件直接寫進程式碼裡：

```cpp
// 正確寫法（節錄自原書 Listing 11.4，補上 #include <cassert> 與 #include <iostream>）
#include <cassert>
#include <iostream>

// 透過在編譯命令定義 NDEBUG 即可於正式版停用斷言
// a 是否整除 b
bool divides(int a, int b) {
    assert(a != 0); // 斷言前置條件：除數必不為 0
    return b % a == 0;
}
```

這行 `assert` 帶來三個關鍵好處：
1. **暴力但誠實（fail fast）**：一旦開發期有呼叫端違反契約，程式立刻中止並印出失敗運算式、檔名與行號；而且因為不執行堆疊展開（stack unwinding），接上除錯器（如 `gdb`）就能直接停在案發現場檢視所有區域變數。
2. **正式版零成本移除**：不需要自己寫醜陋的 `#ifdef DEBUG` 條件編譯——只要在正式建置的編譯參數加上 `-DNDEBUG`，所有 `assert(...)` 就會在預處理階段徹底消失，不佔任何執行期效能。
3. **可執行的規格文件**：任何閱讀 `divides()` 的人一眼就能看見 `a != 0` 是函式的契約前提。

### 4.4 實測（本機編譯執行）

以下以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 分別實測四種情境（完整程式碼見 [`notes/ch11/code/m083-no-assert-divzero.cpp`](code/m083-no-assert-divzero.cpp) 與 [`notes/ch11/code/m083-assert-divides.cpp`](code/m083-assert-divides.cpp)），清楚驗證 **無斷言 UB、Debug `assert` 中止、`-DNDEBUG` 編譯期移除** 與 **`static_assert`** 的行為差異：

**1. 錯誤版（Listing 11.3，無 `assert`）：裸跑觸發 `SIGFPE`，UBSan 報 `division by zero`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch11/code/m083-no-assert-divzero.cpp -o /tmp/m083-bad && /tmp/m083-bad
Floating point exception(core dumped)
$ echo $?
136

$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch11/code/m083-no-assert-divzero.cpp -o /tmp/m083-bad-ubsan && /tmp/m083-bad-ubsan
notes/ch11/code/m083-no-assert-divzero.cpp:9:14: runtime error: division by zero
AddressSanitizer:DEADLYSIGNAL
=================================================================
==42367==ERROR: AddressSanitizer: FPE on unknown address 0x556ca7cfb35e ...
    #0 0x556ca7cfb35e in divides(int, int) notes/ch11/code/m083-no-assert-divzero.cpp:9
    #1 0x556ca7cfb399 in main notes/ch11/code/m083-no-assert-divzero.cpp:15
SUMMARY: AddressSanitizer: FPE notes/ch11/code/m083-no-assert-divzero.cpp:9 in divides(int, int)
==42367==ABORTING
```

**2. 修正版（Debug 預設建置，未定義 `NDEBUG`）：`x = 0` 當場印出精確契約訊息並 `SIGABRT`；`x = 6` 正常通過**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch11/code/m083-assert-divides.cpp -o /tmp/m083-debug
$ /tmp/m083-debug
counter (safe side-effect outside assert) = 1
m083-debug: notes/ch11/code/m083-assert-divides.cpp:14: bool divides(int, int): Assertion `a != 0' failed.
Aborted (core dumped)
$ echo $?
134

$ /tmp/m083-debug 6
counter (safe side-effect outside assert) = 1
6 divides 42
```

**3. 修正版（加上 `-DNDEBUG` 正式建置）：`assert` 被完整移除**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -DNDEBUG -fsanitize=address,undefined notes/ch11/code/m083-assert-divides.cpp -o /tmp/m083-ndebug
$ /tmp/m083-ndebug 6
counter (safe side-effect outside assert) = 1
6 divides 42

$ /tmp/m083-ndebug 0
counter (safe side-effect outside assert) = 1
notes/ch11/code/m083-assert-divides.cpp:15:14: runtime error: division by zero
AddressSanitizer:DEADLYSIGNAL
...
SUMMARY: AddressSanitizer: FPE notes/ch11/code/m083-assert-divides.cpp:15 in divides(int, int)
==42383==ABORTING
```

實測結果呈現了兩項極為關鍵的事實：
- 在 Debug 建置下，程式在執行到 `b % a` 之前就被 `Assertion 'a != 0' failed.` 精準攔截，連檔案、行號、函式簽章都一次給齊，且因為把 `++counter;` 寫在 `assert` 外面，`counter` 在 Debug 與 `-DNDEBUG` 下都是 `1`。
- 一旦編譯時加上 `-DNDEBUG`，第 14 行的 `assert(a != 0)` 徹底消失（完全不執行），直接進到第 15 行 `b % a` 觸發除以零；而檔頭的 `static_assert(sizeof(int) >= 4, ...)` 即使在 `-DNDEBUG` 下依然在編譯期默默守關。這也再次印證：**`assert` 只用來抓內部程式 bug，絕不能拿來替代對外部不可信輸入的正式驗證**！

### 4.5 筆者補充：斷言進階技巧與原書勘誤

*(筆者補充)* 實務上寫好斷言還有三個常用技巧與一處原書勘誤值得留意：

1. **為 `assert` 加上可讀說明訊息**：`<cassert>` 的 `assert` 只吃一個運算式，常見慣例是利用字串字面值恆為真，寫成 `assert(a != 0 && "divisor must be non-zero");`，失敗時訊息會直接印出可讀文字，比光看變數名更直覺。
2. **`static_assert`（C++11）與 C++26 Contracts 方向**：任何能在編譯期判定的前提（例如 `sizeof`、型別特性 `std::is_integral_v<T>`、常數上限），一律優先用 `static_assert`，它完全不受 `NDEBUG` 影響且在編譯期就攔截錯誤。此外，C++ 標準委員會亦持續推進語言級合約（Contracts），正是將本篇前置／後置／不變式斷言進一步標準化。
3. **`assert` 與例外（exception）的黃金分界線**：把 `assert` 留給「**如果發生就代表程式員寫錯了**」的內部不變式與前置條件（例如私有輔助函式的參數契約）；若壞資料可能來自**使用者輸入、設定檔、網路封包或外部 API**，正式版即使開啟 `-DNDEBUG` 也不能放任程式 UB，必須用明確 `if` 檢查或例外處理（詳見 Ch10 與 Mistake 91）。
4. **原書小註記／勘誤**：
   - 原書 `Listing 11.3` 省略了 `#include <iostream>`；
   - 原書 `Listing 11.4` 同時省略了 `#include <iostream>` 與 **`#include <cassert>`**——少了 `<cassert>` 時 `assert(a != 0)` 會直接編譯失敗（本機範例皆已補齊）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 斷言（assertion / `assert`） | 定義於 `<cassert>` 的執行期檢查巨集；條件為假時印出診斷位置並呼叫 `std::abort()` |
| `NDEBUG` 巨集 | 編譯期定義（如 `-DNDEBUG`）後會讓標準 `assert(...)` 展開為空操作、達成零執行期開銷的控制巨集 |
| 編譯期斷言（`static_assert`） | C++11 引入的編譯期靜態條件檢查，不受 `NDEBUG` 影響，失敗即阻止編譯 |
| 前置條件／後置條件／不變式（precondition / postcondition / invariant） | 函式呼叫前、返回前與執行過程中必須滿足的三類契約條件 |
| 副作用（side effect） | 運算式除了回傳值之外對程式狀態造成的任何修改（如遞增變數、I/O）；絕不可放進 `assert` 內 |
| 堆疊展開（stack unwinding） | 例外傳遞過程中逐層解構區域物件的機制；`assert` 失敗直接 `abort()` 不做展開以保留完整現場 |

---

## 6. 重點整理

**原書 Recommendations**
- 不要把前置條件、後置條件與不變式的檢查拖到「之後再寫」——「之後」永遠不會發生；在開發階段就善用斷言（assertions）驗證這些條件。
- 搭配單元測試框架（unit testing frameworks）進一步驗證程式碼；別把測試當成可有可無的非功能碼，而應視為證明正確性的**元程式碼（meta-code）**。
- **絕不要**在斷言裡寫入任何帶有**副作用（side effects）**的運算式，否則一旦在正式建置以 `-DNDEBUG` 停用斷言，程式行為將會發生意想不到的改變。

**筆者實務補充**
- 編譯期可驗證的條件一律優先用 `static_assert`；正式版面對外部不可信輸入時，務必使用明確的 `if` 檢查或例外處理，不可依賴會被 `-DNDEBUG` 編譯移除的 `assert`。

- **See also**：
  - [Mistake 91：Improperly handling division by zero](../ch12/m091-improperly-handling-division-by-zero.md)（原書指定參考：釐清何時該用例外處理除以零、何時不該混淆語境）
  - [10.1 Using exceptions](../ch10/10.1-using-exceptions.md)（前置／不變式／後置契約失效與例外處理的界線）
- **所以呢**：守住函式入口的前置條件之後，函式出口同樣暗藏致命地雷——**為了「省一次複製」而回傳區域物件的指標或參考，為什麼可能連編譯過了還偶爾「印出看似正確的結果」，實際上卻是隨時爆炸的未定義行為？** 下一篇 **Mistake 84** 將帶你看清堆疊框架彈出後的真相。
