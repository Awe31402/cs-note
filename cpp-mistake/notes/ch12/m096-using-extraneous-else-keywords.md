# Mistake 96：使用多餘的 `else` 關鍵字（Using extraneous else keywords）

> 原書：Ch12 §12.6（Part 3 Classic (premodern) C++ ／ 第 12 章 General coding）｜分類：有效性（effectiveness）、可讀性（readability）｜最低標準：C++98

在函式開頭檢查空容器、無效參數或特殊基準案例（base case）並立刻 `throw` 或 `return` 後，很多人仍習慣順手接上 `else if` 與 `else { ... }` 把主要運算包起來。這麼做不會改變執行結果，卻會強迫整段主邏輯多縮排一層、甚至形成層層右移的巢狀階梯，把「邊界防守」和「核心演算法」混在一起，讓閱讀者的短期記憶白白背負早已排除的條件。

---

## 1. 基本概念

- **多餘的 `else`（extraneous `else`）**：當 `if` 分支的結尾已經無條件離開目前控制流（例如 `return`、`throw`、迴圈內的 `break` 或 `continue`）時，後續程式碼根本不可能在該條件為真時執行，因此接在後面的 `else`（以及 `else if` 裡的 `else`）在語意上完全多餘。
- **短路分支／護衛子句（short-circuit case / guard clause）**：在函式最前面優先攔截無效輸入、錯誤狀態或可直接得出結果的基準案例（base case），立即 `throw` 或 `return`。一旦通過這些護衛子句，閱讀者就可以把它們從工作記憶中「安心忘記」，專注閱讀下方平鋪直敘的主計算邏輯。
- **縮排深度與認知負荷**：每增加一層 `else { ... }` 縮排，閱讀者就必須在腦中多維護一層「前面的條件都不成立」的前提；多層累積下來便形成俗稱的「箭頭反模式（arrow anti-pattern）」。
- **四種會讓後續 `else` 成為多餘的跳離敘述** *(筆者補充)*：

| `if` 分支結尾的跳離敘述 | 控制流效果 | 建議寫法 | 備註 |
| --- | --- | --- | --- |
| `return expr;` | 立即結束目前函式並回傳結果 | 拿掉 `else`，主邏輯接在同層縮排 | 最常見於護衛子句與遞迴基準案例 |
| `throw exc;` | 立即中止正常流程並展開堆疊（stack unwinding） | 拿掉 `else`，後續保證前提成立 | 適合前置條件驗證（如空容器檢查） |
| `continue;`（迴圈內） | 立即跳到下一輪迭代 | 拿掉 `else`，迴圈主體往左對齊 | 注意搭配 `while` 迴圈勿漏遞增（見 Mistake 92） |
| `break;`（迴圈內） | 立即跳離目前迴圈 | 拿掉 `else`，後續只在未中斷時執行 | 搜尋命中或遇到終止條件時常用 |

> "The short-circuit options are those where the return is computed directly (these are base cases in a recursive function). Mixing these options with the computation often is less apparent than this code demonstrates." — Ch12 §12.6 Mistake 96 / Problem

---

## 2. 錯誤長什麼樣（全景）

![Mistake 96 多餘 else 鏈與短路護衛子句對照](figs/m096-guard-clause.png)

- **辨識特徵（code smell）**：
  - 出現 `if (...) return ...; else if (...) return ...; else { /* 整段主邏輯 */ }` 或 `if (...) throw ...; else { ... }` 的階梯狀結構。
  - 函式真正重要的核心運算被包在最末端的 `else { ... }` 裡面，向右縮排多層，與前置條件檢查混在同一條 `if / else if / else` 鏈中。
  - 編譯器警告與靜態分析：多餘的 `else` 不會觸發 `g++ -Wall -Wextra` 警告，但 `clang-tidy` 的 `readability-else-after-return`（舊稱 `llvm-else-after-return`）能精準抓出並自動修正；此外原書範例中 `for (int i = 0; i < size; ++i)` 混用有號與無號整數會觸發 `-Wsign-compare`。
- **出事層級**：**維護期（maintainability／可讀性）**（在大型函式裡，多餘的 `else` 會把主流程深埋在縮排裡，大幅拉高理解、除錯與修改的出錯機率）。

### 2.1 相關語言規則地圖

```text
C++98  early return / throw + RAII 區域解構     ---- 提早離開函式時區域物件自動清理，安全且無須包 else（本篇核心）
C++11  range-based for                          ---- 搭配 std::size_t 或範圍迴圈可同時消除 -Wsign-compare 警告
C++17  if constexpr (...) else ...              ---- 少數例外：編譯期分支的 else 不可隨意省略（否則兩邊皆會被實例化）
Tools  clang-tidy readability-else-after-return ---- 靜態分析自動偵測 return / throw / break / continue 後多餘的 else
```

---

## 3. 判斷與修正流程

入口：在 code review 看到函式裡有一長串 `if / else if / else`，而前面的分支有 `return` 或 `throw`。

```text
檢查 if 分支結尾是否無條件離開目前控制流（return / throw / break / continue）？
    不是（兩條分支都會繼續往下執行，或對稱地執行各自副作用）->
        else 是必要的，保留原本的 if / else 結構                                  ## 4.5
    是 -> 是否為 C++17 的 if constexpr（編譯期丟棄未選中分支）？
        是 -> 保留 else（省略 else 會導致另一段程式碼仍被編譯期實例化）            ## 4.5
        不是 -> 直接移除多餘的 else，將後續條件與主計算往左對齊最外層縮排          ## 4.1 / 4.2 / 4.3
            將失敗、無效輸入與基準案例排在函式最上方逐一短路處理                  ## 4.3 / 4.4
            順手確認迴圈索引型別是否與容器 size() 一致（避開 -Wsign-compare）     ## 4.4 / 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：用 `if / else if / else` 鏈把短路案例與主計算混在一起（Listing 12.11）

> "Each option must be handled differently; therefore, it is natural to use the demonstrated structure. However, the reader must decide between the options and determine which are short-circuit and which are the main computations." — Ch12 §12.6 Mistake 96 / Problem

原書 `Listing 12.11` 實作計算平均數的 `mean()` 函式，將「0 筆資料（拋例外）」、「1 筆資料（直接回傳唯一元素）」與「多筆資料（加總後相除）」串成一條 `if / else if / else` 鏈：

```cpp
// ⚠ 錯誤示範（對應原書 Listing 12.11，補上標頭檔並修正原書 size() 筆誤以便編譯）
#include <iostream>
#include <stdexcept>
#include <vector>

double mean(const std::vector<double>& values) {
    unsigned int size = values.size();
    // 短路案例 1：空容器直接拋例外，不會往下走
    if (size == 0)
        throw std::invalid_argument("no values to average");
    // ⚠ 多餘的 else：前一行已 throw，這裡的 else 毫無作用（註：原書此處誤植為 size() == 1）
    else if (size == 1)
        return values[0];
    // ⚠ 多餘的 else：強迫真正的核心平均數計算多縮排一層
    else {
        double sum = 0.0;
        for (int i = 0; i < size; ++i)
            sum += values[i];
        return sum / size;
    }
}
```

當函式很短時看似無傷大雅，但只要前置檢查增加到三、四個，或者主計算本身又包含巢狀迴圈與條件，整段核心演算法就會不斷往右推擠。

### 4.2 Analysis：為什麼多餘的 `else` 會拖慢閱讀速度？

> "The two options for returning with a directly computed result (well, throwing an exception may not be a computation, but go with it) are intermixed furtively with the computational option. The logic flows from none, to one, to many values. There is no requirement to write in this logical progression, and in cases where the code is more extensive, the computation can be entirely obscured in the mix." — Ch12 §12.6 Mistake 96 / Analysis

使用 `if / else if / else` 鏈會向讀者傳達一種「這三條分支地位相等、彼此糾纏」的視覺訊號。實際上，「沒有資料」和「只有一筆資料」都是可以立刻拍板離開的**短路條件**，而「加總除以個數」才是這個函式的**主線任務**。把兩者綁進同一條 `else` 鏈裡，只會讓讀者必須邊看主計算、邊回頭確認它究竟包在哪個 `else` 之下。

### 4.3 Solution：移除多餘的 `else`，改用短路護衛子句（Listing 12.12）

> "A visual distinction is made between the two examples. The former uses more indentation, which is always a load on short-term memory. The latter dispenses with the indentation and more forcefully clarifies that if the first two cases are untrue, they can be quickly forgotten." — Ch12 §12.6 Mistake 96 / Solution

只要刪掉兩個多餘的 `else` 關鍵字與外層大括號，整個函式的視覺結構立刻改觀：

```cpp
// 正確寫法（對應原書 Listing 12.12，修正原書 size() 筆誤並使用 std::size_t 消除警告）
#include <cstddef>
#include <stdexcept>
#include <vector>

double mean(const std::vector<double>& values) {
    const std::size_t size = values.size();
    // 短路護衛子句 1：無效輸入立刻拋出例外
    if (size == 0)
        throw std::invalid_argument("no values to average");
    // 短路護衛子句 2：基準案例立刻返回，與前一條各自獨立
    if (size == 1)
        return values[0];

    // 通過上方所有護衛子句後，主計算直接位於最外層縮排，一眼看清
    double sum = 0.0;
    for (std::size_t i = 0; i < size; ++i)
        sum += values[i];
    return sum / static_cast<double>(size);
}
```

少了 `else` 之後，前面兩個 `if` 各自獨立、條件成立就直接離開函式；讀者只要掃過這兩個短路檢查，就能徹底放下它們，把全部注意力放在與 `if` 齊平的主計算區塊上。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch12/code/m096-else-chain.cpp`](code/m096-else-chain.cpp) 與 [`notes/ch12/code/m096-short-circuit.cpp`](code/m096-short-circuit.cpp)）。

**1. 驗證原書筆誤：若照抄原書 `Listing 12.11`／`12.12` 的 `size() == 1`，直接編譯失敗**

```text
<stdin>: In function ‘double mean(const std::vector<double>&)’:
<stdin>:7:18: error: ‘size’ cannot be used as a function
```

因為 `size` 已經是前一行宣告的區域變數（`unsigned int size = values.size();`），並非成員函式；顯然是作者原本寫 `values.size()` 後重構時漏刪小括號所致。

**2. 修正 `size()` 後編譯錯誤示範版（保留原書 `int i < unsigned int size`）：仍觸發 `-Wsign-compare`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch12/code/m096-else-chain.cpp -o /tmp/m096-bad && /tmp/m096-bad
notes/ch12/code/m096-else-chain.cpp: In function ‘double mean(const std::vector<double>&)’:
notes/ch12/code/m096-else-chain.cpp:16:27: warning: comparison of integer expressions of different signedness: ‘int’ and ‘unsigned int’ [-Wsign-compare]
   16 |         for (int i = 0; i < size; ++i)
      |                         ~~^~~~~~
2.92993
```

**3. 修正版（移除多餘 `else` + `std::size_t`／range-based `for`）：零警告並完整測試三條路徑**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch12/code/m096-short-circuit.cpp -o /tmp/m096-good && /tmp/m096-good
=== 1. 多筆元素（對應原書 main）===
mean       = 2.92993
meanModern = 2.92993
=== 2. 單筆元素（短路返回）===
single     = 42
=== 3. 空容器（短路拋例外）===
caught invalid_argument: no values to average
```

### 4.5 筆者補充：RAII 與提早返回、例外情況與原書勘誤

*(筆者補充)* 關於移除 `else` 與提早返回（early return），實務上常有三個討論點：

1. **為什麼在 C 語言常見「單一出口」，但在 C++ 鼓勵提早返回？**：早期 C 語言沒有解構子，函式若在半路 `return` 很容易漏掉尾端的 `free()` 或 `fclose()`，因此形成「單一入口、單一出口（SESE）」或 `goto cleanup` 慣例。在 C++ 中，只要資源皆交給 RAII 物件管理（見 [Mistake 77](../ch10/m077-failing-to-use-the-raii-pattern.md)），無論從哪個護衛子句 `return` 或 `throw`，區域物件都會自動解構，既安全又大幅減少縮排。
2. **什麼時候「不可以」刪掉 `else`？**：
   - **兩條分支都不離開控制流**（例如各自執行不同副作用後還要繼續往下跑）：這時 `else` 決定互斥語意，絕對不能刪。
   - **C++17 `if constexpr`**：即使 `if constexpr (cond) { return ...; }` 裡有 `return`，如果省略 `else`，後面的程式碼在模板實例化時**仍會被編譯器檢查型別**；必須保留 `else { ... }` 才能在編譯期丟棄未選中分支。
3. **原書勘誤與小註記**：
   - **重要勘誤**：原書 `Listing 12.11`（`else if (size() == 1)`）與 `Listing 12.12`（`if (size() == 1)`）皆誤將區域變數 `size` 加上括號寫成 `size()`，在任何 C++ 編譯器下均會報 `error: ‘size’ cannot be used as a function` 而**無法編譯**；正確應為 `size == 1`（或直接寫 `values.size() == 1`）。
   - 兩段 listing 均省略 `#include <iostream>`、`#include <stdexcept>`、`#include <vector>`；且以 `unsigned int size = values.size();` 窄化 `std::size_t`，再與 `int i` 比較而觸發 `-Wsign-compare`，建議改用 `std::size_t` 或 range-based `for`。
   - 原書導言與 Analysis 結尾有兩處雙句點筆誤（`"code.."`、`"preferable.."`）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 多餘的 `else`（extraneous `else`） | 跟在已無條件 `return`、`throw`、`break` 或 `continue` 的 `if` 分支後的冗餘 `else` |
| 短路案例／護衛子句（short-circuit case / guard clause） | 置於函式開頭、攔截無效輸入或基準案例並立即離開函式的條件檢查 |
| 箭頭反模式（arrow anti-pattern） | 因過度巢狀 `if / else` 導致程式碼向右凸出呈箭頭狀、難以閱讀的結構 |
| 基準案例（base case） | 不需進入主迴圈或進一步遞迴、可直接回傳答案的最簡輸入情境（如單一元素） |
| `if constexpr`（C++17） | 編譯期條件分支；需搭配 `else` 才能丟棄未選中分支的模板實例化 |

---

## 6. 重點整理

**原書 Recommendations**
- 將函式結構組織為「先檢查無效或失敗案例，通過後再執行主計算」。
- 盡可能降低縮排層數（minimize levels of indentation whenever possible）。
- 在合適的情境善用短路案例（直接計算回傳或拋出例外），讓閱讀者理解主程式碼時能迅速忘記已排除的邊界情況。

**筆者實務補充**
- 在現代 C++ 搭配 RAII 資源管理時，提早返回與短路護衛子句既安全又能讓主線演算法緊貼左側主軸；唯獨使用 C++17 `if constexpr` 時不可任意省略 `else`。
- 可在團隊工具鏈啟用 `clang-tidy` 的 `readability-else-after-return` 檢查，自動把這類多餘 `else` 擋在審查前。

- **See also**：
  - [Mistake 94：Failing to return directly computed Boolean values](m094-failing-to-return-directly-computed-boolean-values.md)（直接回傳布林運算式，避免用 `if / else` 包裝真假值）
  - [Mistake 95：Underusing expressions](m095-underusing-expressions.md)（用三元運算式精簡重複的 `if / else` 結構）
  - [Mistake 77：Failing to use the RAII pattern](../ch10/m077-failing-to-use-the-raii-pattern.md)（為何 RAII 讓提早返回與拋例外都能安全釋放資源）
- **所以呢**：連續三篇我們透過直接回傳布林值（M94）、三元運算式（M95）與消除多餘 `else`（M96）把函式內部的分支雜訊清乾淨了；下一篇 Mistake 97 則把視角拉回函式介面本身——**當遞迴演算法需要額外的起訖索引參數時，為什麼絕不能逼呼叫端自己傳，而該用輔助函式（helper function）把它封裝起來？**
