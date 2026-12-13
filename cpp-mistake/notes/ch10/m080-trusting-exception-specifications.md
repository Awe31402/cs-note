# Mistake 80：輕信動態例外規格（Trusting exception specifications）

> 原書：Ch10 §10.8（Part 3 Classic (premodern) C++ ／ 第 10 章 Exceptions and resources）｜分類：正確性（correctness）、可讀性（readability）、效能（performance）｜最低標準：C++98（`throw(T)` 已於 C++17 正式移除；現代替代僅保留 C++11 `noexcept`）

在函式宣告後面加上舊式動態例外規格（例如 `throw(std::invalid_argument)`），表面上像是貼心的介面文件，讓呼叫端一眼看出可能拋出哪些例外；但 C++ 並非在編譯期做靜態檢查，而是在**執行期**額外插入核對程式碼，只要深層被呼叫的函式拋出任何一個沒列在清單上的例外，執行期就會直接呼叫 `std::unexpected()` → `std::terminate()` 讓程式當場崩潰，連 `main()` 裡的 `catch (...)` 都救不回來。

---

## 1. 基本概念

- **動態例外規格（dynamic exception specification）**：C++98 引入的 `void f() throw(T1, T2)` 語法，意圖宣告函式最多只會拋出清單中的例外型別（或其衍生型別）；與 Java 的 checked exception 不同，C++ 編譯器**不會**在編譯期驗證呼叫鏈是否符合清單，而是改成在執行期攔截核對。
- **`std::unexpected()` 與 `std::terminate()`**：當函式實際拋出的例外不在 `throw(...)` 清單內時，C++ 執行期會呼叫 `std::unexpected()`（預設轉呼叫 `std::terminate()` → `std::abort()`），直接中止整個行程，使外層所有 `catch` 區塊無從接手。
- **C++ 各代例外規格演進比較**：

| 語法形式 | 引入／棄用／移除標準 | 檢查時機 | 違反時行為 | 現代 C++ 建議 |
| --- | --- | --- | --- | --- |
| `throw(T1, T2)`（非空動態規格） | C++98 引入 → C++11 棄用 → **C++17 移除** | 執行期核對清單 | 呼叫 `std::unexpected()` → 預設 `std::terminate()` | **完全移除**（C++17 起直接編譯失敗） |
| `throw()`（空動態規格） | C++98 引入 → C++11 棄用 → **C++20 移除** | 執行期（C++17 視為 `noexcept(true)`） | C++14 前走 `unexpected()`；C++17 起 `terminate()` | 全面改寫為 `noexcept`（見 Mistake 2） |
| 不寫例外規格 | C++98 起皆有效 | 無額外執行期核對 | 任何例外正常展開堆疊（stack unwinding） | **預設做法**：可能拋出例外的函式一律不寫 |
| `noexcept` / `noexcept(expr)` | **C++11 引入**（C++17 納入函式型別系統） | 編譯期可由 `noexcept(...)` 查詢 | 直接呼叫 `std::terminate()`（不經 `unexpected`） | **僅用於確定絕不拋出**的函式（如 move、swap、dtor） |

> "A good idea was to document exceptions thrown by a function by specifying them in an exception specification list. A glance at the specification list should tell the whole story." — Ch10 §10.8 Mistake 80

---

## 2. 錯誤長什麼樣（全景）

![動態例外規格 throw(T) 遭違反 vs 移除規格後的執行流程](figs/m080-exc-spec-flow.png)

- **辨識特徵（code smell）**：
  - 函式簽章結尾出現 `throw(SomeException)` 或 `throw(Ex1, Ex2)` 等動態例外清單。
  - 函式內部呼叫了其他模組、標準庫或樣板函式（可能拋出 `std::bad_alloc`、`std::domain_error` 等未列於清單中的例外），呼叫端明明寫了 `catch (...)` 卻依然莫名以 `SIGABRT` 中止。
  - **編譯器錯誤／警告**：
    - 在 `-std=c++17`／`-std=c++20` 下直接編譯失敗：`error: ISO C++17 does not allow dynamic exception specifications`。
    - 在 `-std=c++14` 下會出現棄用警告：`warning: dynamic exception specifications are deprecated in C++11 [-Wdeprecated]`。
- **出事層級**：**編譯期（C++17+ 直接拒絕編譯）**與**執行期（C++98–14 遭違反時觸發 `std::terminate()` 崩潰，且帶來執行期檢查與程式碼膨脹開銷）**。

### 2.1 相關語言規則地圖

```text
C++98  throw(T1, T2) / std::set_unexpected ---- 動態例外規格與處理器（本篇主角，實驗性設計）
C++11  noexcept 規格與 noexcept 運算子       ---- 簡化為「可能拋出／絕不拋出」二元語意；棄用 throw(...)
C++17  移除 throw(T1, T2) 與 set_unexpected ---- 正式自語言移除非空動態例外規格，僅保留 throw() 作棄用別名
C++20  移除空 throw()                       ---- 標準全面淘汰動態例外規格，統一使用 noexcept
```

---

## 3. 判斷與修正流程

入口：在舊專案或 code review 中看到函式尾端掛著 `throw(Ex1, ...)` 或 `throw()`。

```text
看到函式宣告含有 throw(...) 例外規格 ->
    裡面有列出具體例外型別（例如 throw(std::invalid_argument)）嗎？
        有（非空動態例外規格）->
            立刻移除整個 throw(...) 規格（C++17+ 本就無法編譯，C++14 也暗藏 terminate 地雷） ## 4.1 / 4.2 / 4.3
            順便檢查函式內的前置條件驗證是否放在呼叫其他函式之前                              ## 4.3
            若需記錄可能拋出的例外，改寫在註解或 API 文件（Doxygen @throws）中               ## 4.5
        沒有（空的 throw()）->
            該函式是否真的保證絕不拋出任何例外（如 move、swap、純計算）？
                是 -> 改為 C++11 noexcept（詳見 Mistake 2）                                 ## 4.4 / 4.5
                否 -> 移除 throw()，讓例外正常傳遞給呼叫端處理                               ## 4.3
```

---

## 4. 詳細分析

### 4.1 Problem：列了 `throw(std::invalid_argument)` 卻被深層呼叫害到當機（Listing 10.15）

> "However, the developer overlooked that the arith_mean function was executed before the vector size test. The called function detected a too-few-values problem and threw an exception. Yet with the care exercised by the developer, the program abruptly terminates." — Ch10 §10.8 Mistake 80 / Problem

原書 `Listing 10.15` 實作計算標準差的函式 `std_dev()`。開發者貼心地加上了 `throw(std::invalid_argument)`，想告知呼叫端「元素不足時會拋出 `std::invalid_argument`」，也在 `main()` 用 `catch (...)` 做好防護。然而他忽略了一件事：`std_dev()` 在檢查 `values.size() < 2` 之前，先呼叫了輔助函式 `arith_mean()`——而 `arith_mean()` 遇到空向量時拋出的卻是 `std::domain_error`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 10.15，補上標頭檔；僅能在 C++14 以下編譯）
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

double arith_mean(const std::vector<double>& values) {
    if (values.size() == 0)
        // 空向量拋出 std::domain_error
        throw std::domain_error("missing values");
    double sum = 0.0;
    for (int i = 0; i < values.size(); ++i)
        sum += values[i];
    return sum/values.size();
}

// ⚠ 動態例外規格漏列了 arith_mean 可能拋出的 std::domain_error（C++17 起直接編譯失敗）
double std_dev(const std::vector<double>& values)
        throw (std::invalid_argument) {
    // 先呼叫其他函式才檢查本地前置條件
    double mean = arith_mean(values);
    if (values.size() < 2)
        throw std::invalid_argument("too few values");
    double sum = 0.0;
    for (int i = 0; i < values.size(); ++i)
        sum += std::pow(values[i] - mean, 2);
    return std::sqrt(sum / (values.size() - 1));
}
```

只要傳入一個空向量，`arith_mean()` 拋出的 `std::domain_error` 一跨出 `std_dev()` 邊界就觸犯了 `throw(std::invalid_argument)`，於是程式繞過 `main()` 的 `catch (...)` 當場崩潰。

### 4.2 Analysis：為什麼動態例外規格既傷效能又不可靠

> "The compiler adds code to check thrown exceptions and matches them against the specification. If they match, the exception is propagated as expected; however, if the detected exception is not in the specification, the detection code throws a std::unexpected exception, whose default behavior is to call terminate (which calls abort). This additional code has an effect on performance." — Ch10 §10.8 Mistake 80 / Analysis

動態例外規格之所以成為 C++ 歷史上公認失敗的實驗，主要有三個結構性缺陷：

1. **實務上不可能窮舉所有間接例外**：除非整條呼叫鏈從頭到尾都是你自己寫的極簡程式，否則只要呼叫第三方程式庫、標準容器（如記憶體不足的 `std::bad_alloc`）、虛擬函式或泛型樣板，你就幾乎不可能知道底層會拋出哪些例外型別；寫進 `throw(...)` 的清單本質上只是猜測，一旦猜漏就是直接 `abort()`。
2. **反直覺的執行期懲罰與效能成本**：沒有例外規格時，例外單純沿著呼叫堆疊向上傳遞；一旦加上 `throw(...)`，編譯器就必須額外產生執行期核對程式碼（還可能阻礙 inline 與其他最佳化），核對失敗時便呼叫 `std::unexpected()` 並預設轉往 `std::terminate()` 殺掉程式。
3. **`std::set_unexpected()` 治標不治本**：雖然早期 C++98 允許透過 `std::set_unexpected(transformException)` 把未預期例外全域轉成某個自訂例外（但同樣已於 C++17 移除），但這套機制是**全域**生效的，會把整支程式所有未預期例外一律壓扁成同一個型別，反而掩蓋原本的錯誤脈絡。

### 4.3 Solution：徹底移除動態例外規格並前置驗證（Listing 10.16）

> "The exception specification was an experiment, and it has been removed from modern C++. This fact demonstrates that the experts did not trust their use. We can take this as a solid hint to act accordingly and remove all exception specifications." — Ch10 §10.8 Mistake 80 / Solution

原書 `Listing 10.16` 給出的正解非常乾脆——直接刪掉動態例外規格（書中雖然註解示範了「把 `std::domain_error` 也補進清單」的備案，但明確警告真實系統無法保證清單完整，除非被強制要求否則別這麼做），同時把 `values.size() < 2` 的本地前置條件檢查搬到呼叫 `arith_mean()` 之前：

```cpp
// 正確寫法（節錄自原書 Listing 10.16，將迴圈索引改為 std::size_t 消除警告）
// 不再使用動態例外規格（原本的 throw(std::invalid_argument, std::domain_error) 應全面捨棄）
double std_dev(const std::vector<double>& values) {
    // 先完成本地前置條件驗證，再呼叫其他函式
    if (values.size() < 2)
        throw std::invalid_argument("too few values");
    double mean = arith_mean(values);
    double sum = 0.0;
    for (std::size_t i = 0; i < values.size(); ++i)
        sum += std::pow(values[i] - mean, 2);
    return std::sqrt(sum / (values.size() - 1));
}
```

拿掉動態例外規格後，一來完全符合 C++17／C++20 標準，二來沒有多餘的執行期核對開銷，三來任何未被預料的底層例外都能照正常堆疊展開機制回到呼叫端的 `catch` 區塊妥善處理。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch10/code/m080-exc-spec-bad.cpp`](code/m080-exc-spec-bad.cpp) 與 [`notes/ch10/code/m080-no-spec-good.cpp`](code/m080-no-spec-good.cpp)）。

**1. 錯誤版在 `-std=c++20` 下直接編譯失敗（C++17 起已正式移除 `throw(T)`）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch10/code/m080-exc-spec-bad.cpp -o /tmp/m080-bad20
notes/ch10/code/m080-exc-spec-bad.cpp:20:9: error: ISO C++17 does not allow dynamic exception specifications
   20 |         throw(std::invalid_argument) {
      |         ^~~~~
```

**2. 錯誤版切回 `-std=c++14` 編譯執行：觸發棄用警告，空向量繞過 `catch (...)` 直接 `Aborted`**

```text
$ g++ -std=c++14 -Wall -Wextra -O0 -g notes/ch10/code/m080-exc-spec-bad.cpp -o /tmp/m080-bad14 && /tmp/m080-bad14
notes/ch10/code/m080-exc-spec-bad.cpp:20:9: warning: dynamic exception specifications are deprecated in C++11 [-Wdeprecated]
   20 |         throw(std::invalid_argument) {
      |         ^~~~~
[2 elements] standard deviation is 0.299325
[0 elements] calling std_dev(empty_values)...
terminate called after throwing an instance of 'std::domain_error'
  what():  missing values
Aborted (core dumped)
```

即使 `main()` 明確寫了 `catch (...)`，違反 `throw(std::invalid_argument)` 依然直接把行程殺掉（exit code 134）。

**3. 修正版（`-std=c++20` + ASan／UBSan）：0 警告、所有異常輸入皆被妥善捕捉，並展示 Modern C++ `noexcept`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch10/code/m080-no-spec-good.cpp -o /tmp/m080-good && /tmp/m080-good
[2 elements] standard deviation is 0.299325
[1 element ] caught exception: too few values
[0 elements] caught exception: too few values
noexcept(square_diff): true
noexcept(std_dev)    : false
```

### 4.5 筆者補充：Modern C++ `noexcept` 的正確定位與原書勘誤

*(筆者補充)* 以下三點補充現代 C++ 實務與原書內容的細節勘誤：

1. **為何現代 C++ 留下 `noexcept` 而淘汰 `throw(T)`？** Herb Sutter 早在經典文章 *A Pragmatic Look at Exception Specifications*（2002）就指出：呼叫端與編譯器真正需要知道的不是「會拋出哪 5 種例外」，而是單純的二元問題——**「這個函式會不會拋出任何例外？」**（例如 `std::vector` 擴容時須知道移動建構子是否 `noexcept` 才能安全搬移元素，詳見 Mistake 1 與 Mistake 2）。因此 C++11 引入 `noexcept` 與條件式 `noexcept(expr)`，對「可能拋出例外」的函式則維持不寫規格、把詳細例外型別寫進文件註解（如 Doxygen `@throws`）。
2. **對 `noexcept` 依然不可「輕信亂標」**：若把其實可能拋出例外的函式誤標成 `noexcept`，一旦執行期真的拋出例外，同樣會繞過外層 `catch` 直接呼叫 `std::terminate()`。因此只有「確定絕不拋出」的操作（解構子、move 操作、`swap`、純算術）才應加上 `noexcept`。
3. **原書小註記／勘誤**：
   - 原書 `Listing 10.15` 與 `Listing 10.16` 省略了 `<cmath>`、`<iostream>`、`<stdexcept>`、`<vector>` 標頭檔，且 `for (int i = 0; i < values.size(); ++i)` 在 `-Wall -Wextra` 下會觸發 `-Wsign-compare` 警告。
   - **重要遺漏**：原書 `Listing 10.15` 的 `main()` 放入了 2 個值（`3.14159` 與 `2.71828`），直接編譯執行只會走正常路徑印出標準差，**不會**觸發 Problem 段所描述的「空向量導致當機」情境；本機範例 `m080-exc-spec-bad.cpp` 特別補上了空向量測試案例以實際重現崩潰。
   - **術語小誤**：原書 Analysis 段寫道 `"throws a std::unexpected exception"`，但嚴格來說 `std::unexpected` 並非被拋出的例外型別，而是一個由執行期**呼叫的函式** `std::unexpected()`（內部呼叫 `unexpected_handler`，預設指向 `std::terminate()`）；若要轉譯成標準例外型別，對應的類別名稱應為 `std::bad_exception`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 動態例外規格（dynamic exception specification） | C++98 的 `throw(T1, T2)` 語法，於執行期核對拋出例外是否在清單中；C++11 棄用、C++17 移除 |
| `std::unexpected()` | C++98–14 違反動態例外規格時由執行期呼叫的函式，預設轉呼叫 `std::terminate()`；C++17 移除 |
| `std::terminate()` | 例外機制無法繼續（如未捕捉例外、違反 `noexcept` 或動態例外規格）時終止程式的函式，預設呼叫 `std::abort()` |
| `noexcept` 規格（`noexcept` specifier） | C++11 引入的現代例外規格，僅宣告「絕不拋出」或依編譯期條件決定，不再列舉具體例外型別 |
| 堆疊展開（stack unwinding） | 例外拋出後逐層退出函式並呼叫沿途區域物件解構子的標準清理程序 |

---

## 6. 重點整理

**原書 Recommendations**
- 只要可行，就全面移除動態例外規格清單（`throw(...)`）。
- 務必理解「拋出未列於例外規格清單之例外」的嚴酷後果：程式會呼叫 `std::unexpected()` → `std::terminate()` 直接崩潰，而不是交由外層 `catch` 處理。
- 牢記動態例外規格會迫使編譯器插入額外執行期檢查，帶來不必要的效能與程式碼開銷。

**筆者實務補充**
- 在 Modern C++（C++17/20）中，`throw(T)` 已是編譯錯誤；可能拋出例外的函式不寫任何例外規格（改用註解或文件說明），只有**確實保證不拋出**的函式才標記 `noexcept`。

- **See also**：
  - [Mistake 2：Using empty exception specifications](../ch02/m002-using-empty-exception-specifications.md)（空例外規格 `throw()` 與 C++11 `noexcept` 的完整比較）
  - [10.1 Using exceptions](10.1-using-exceptions.md)（例外處理的整體策略與三種失敗條件）
  - [Mistake 81：Failing to throw by value and catch by reference](m081-failing-to-throw-by-value-and-catch.md)（例外物件應如何拋出與捕捉才不切片也不洩漏）
- **所以呢**：拿掉會害程式無預警崩潰的動態例外規格後，我們終於能讓例外安全傳回 `catch` 區塊；下一篇 Mistake 81（第 10 章壓軸）要看的是最後一哩路——**該用指標、傳值還是參考來拋出與捕捉例外？**
