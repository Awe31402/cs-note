# Mistake 91：未妥善處理除以零（Improperly handling division by zero）

> 原書：Ch12 §12.1（Part 3 Classic (premodern) C++ ／ 第 12 章 General coding）｜分類：可讀性與有效性（readability and effectiveness）｜最低標準：C++98

在 C++ 中對整數執行除以零（包含 `/` 與 `%`）時，就算外層包了萬用 `try { ... } catch (...)`，程式依然會直接以 `Floating point exception` 當機中止；因為它觸發的是作業系統層級的 `SIGFPE` 訊號，根本不是 C++ 例外。另一方面，IEEE 754 浮點數除以 `0.0` 預設則完全不會拋出例外也不會當機，而是悄悄產出 `inf`、`-inf` 或 `nan` 毒化後續運算——不懂這三種機制的差別，錯誤處理就會形同虛設。

---

## 1. 基本概念

- **除法與取餘數都會除以零**：不只 `/` 運算子，取餘數運算子（modulus operator， `%`）在除數為 `0` 時同樣屬於未定義行為（undefined behavior, UB）。
- **術語混淆——「例外（exception）」的三種不同含義**：硬體／作業系統訊號、C++ 語言例外與 IEEE 754 浮點狀態旗標都借用了「exception」一詞，但底層機制與處理方式完全不同：

| 機制 | 觸發來源 | 能否被 `try / catch (...)` 捕獲？ | 常見預設行為（Linux x86_64） | 正確防禦手段 |
| --- | --- | --- | --- | --- |
| **硬體／OS 訊號（`SIGFPE`）** | 整數 `a / 0`、`a % 0` 或 `INT_MIN / -1` | **不能**（訊號直接繞過 C++ 例外機制） | 核心終止行程，`Floating point exception`（exit 136） | 執行前檢查除數為 `0`（與溢位邊界） |
| **C++ 例外（C++ exception）** | 程式碼主動 `throw`（如 `std::invalid_argument`） | **可以**（執行堆疊展開與 `catch`） | 若未捕獲則呼叫 `std::terminate()` | 主動檢核後 `throw`，外層以 `const&` 捕獲 |
| **IEEE 754 浮點例外（FP exception）** | `double` 的 `1.0 / 0.0`、`0.0 / 0.0` 等 | **不能**（預設僅設定狀態旗標） | 靜默產出 `+inf`、`-inf`、`nan` 並設定 `FE_DIVBYZERO`／`FE_INVALID` | 事前檢查除數或事後用 `std::isfinite()` 驗證 |
| **除錯斷言（`assert`）** | 內部不變式違反（前置條件違規） | 不能（直接 `std::abort()`） | Debug 模式中止並印出檔案／行號；Release (`NDEBUG`) 移除 | 僅用於抓內部程式邏輯錯誤（見 Mistake 83） |

> "Many computations involve division somewhere. This includes the division operator (/) and the less-obvious modulus operator (%). An experienced programmer will likely learn the hard way that integer division by zero causes program termination with a floating-point exception (FPE)." — Ch12 §12.1 Mistake 91 / Problem

---

## 2. 錯誤長什麼樣（全景）

![除以零的三條執行路徑：整數 UB、C++ 例外與 IEEE 754 浮點數](figs/m091-divzero-paths.png)

- **辨識特徵（code smell）**：
  - 函式直接執行 `a / b` 或 `a % b` 卻未驗證 `b != 0`，卻妄想靠呼叫端的 `try { ... } catch (...)` 接住除以零錯誤。
  - 浮點除法 `x / y` 既沒檢查 `y == 0.0` 也沒檢查 `std::isfinite(result)`，導致 `inf` 或 `nan` 一路傳播到報表或後續比較（且 `nan == nan` 永遠為 `false`）。
  - **編譯器警告**：當除數為執行期變數時，`-Wall -Wextra` 通常**不會**發出任何警告（僅在編譯期常數如 `42 / 0` 時才會警告 `-Wdiv-by-zero`）。
  - **Sanitizer 訊息**：開啟 `-fsanitize=address,undefined` 時，UBSan 會立即回報 `runtime error: division by zero`，緊接著 ASan 攔截到 `ERROR: AddressSanitizer: FPE`；若想連浮點除以零也抓出來，可額外加上 `-fsanitize=float-divide-by-zero`。
- **出事層級**：**執行期（runtime）**（整數除以零導致行程立刻非正常終止且跳過解構子與 `catch`；浮點除以零則靜默污染計算結果）。

### 2.1 相關語言規則地圖

```text
C++98  [expr.mul]/4 整數 / 與 % 除以零       ---- 語言標準明定為未定義行為（UB），不是 C++ 例外（本篇核心）
C++98  std::invalid_argument / try-catch     ---- 事前檢查除數並主動拋出標準 C++ 例外
C++11  <cfenv> (FE_DIVBYZERO / FE_INVALID)   ---- 查詢 IEEE 754 浮點硬體例外旗標
C++11  std::isfinite / std::isinf / isnan    ---- 檢查浮點運算結果是否為有限實數
C++17  std::optional<T>                      ---- 不想拋例外時的現代無例外錯誤回傳選擇
```

---

## 3. 判斷與修正流程

入口：在 code review 看到除法 `/`、取餘數 `%`，或看到有人用 `try / catch (...)` 包住算術運算企圖接住除以零。

```text
看到算術運算 a / b 或 a % b（除數 b 可能來自外部輸入或執行期計算）->
    有指望 try / catch (...) 自動接住硬體除以零嗎？
        有 -> ⚠ 錯誤假設！SIGFPE 不是 C++ 例外，會直接繞過 catch 並當機     ## 4.1 / 4.2
    確認運算型別：
        整數（int / long 等）->
            先檢查 if (b == 0)（若為有號型別，另留意 INT_MIN / -1 溢位）     ## 4.3 / 4.5
                外部不可信輸入（可恢復）-> 主動 throw std::invalid_argument  ## 4.3
                內部程式前置條件（呼叫端 bug）-> 使用 assert(b != 0)         ## 4.5
        浮點數（float / double，IEEE 754 平台）->
            確認業務邏輯是否允許 inf / -inf / nan？
                不允許 -> 事前檢查 b == 0.0（或極小閾值），事後檢驗 isfinite  ## 4.4 / 4.5
                允許 -> 明確文件化，並使用 std::isfinite / std::isnan 處理   ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：用 `catch (...)` 包住未檢查的整數取餘數（Listing 12.1）

> "However, when running this code, the programmer is surprised that their program still crashes with an FPE. For all their good intentions, nothing has been solved, and recovery is impossible. Some systems do not crash, but that does not mean the code ran correctly." — Ch12 §12.1 Mistake 91 / Problem

原書 `Listing 12.1` 展示了一位有風險意識、但誤解例外機制的開發者所寫的程式：他在 `divides()` 裡直接做 `a % b == 0`，卻期待 `main()` 的萬用 `catch (...)` 能夠攔截除以零錯誤：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 12.1，補上 #include <iostream>）
#include <iostream>

bool divides(int b, int a) {
    // ⚠ 若 b == 0，取餘數運算直接觸發未定義行為（Linux 上為 SIGFPE）
    return a % b == 0;
}

int main() {
    int x = 0;
    int y = 42;
    try {
        if (divides(x, y))
            std::cout << x << " divides " << y << '\n';
    } catch (...) {
        // ⚠ 萬用 catch 區塊根本不會執行
        std::cout << "probably divide by zero issue\n";
    }
    return 0;
}
```

結果程式根本沒有印出 `"probably divide by zero issue"`，而是直接收到作業系統訊號當機中止。

### 4.2 Analysis：為什麼萬用 `catch (...)` 完全沒反應？

> "What is initially surprising is that the catch-all exception handler does not respond to this exception. The purpose of a catch-all handler is to handle any exception that has not been caught. It is the universal catch clause, yet it fails in its attempt." — Ch12 §12.1 Mistake 91 / Analysis

`catch (...)` 的確能捕獲**所有由 C++ `throw` 拋出的例外物件**，但整數除以零發生的事情完全不在 C++ 例外系統之內：
1. 在 x86_64 處理器上，`a % b` 會編譯成有號除法指令 `idiv`。當除數為 `0` 時，CPU 立刻觸發硬體陷阱 `#DE`（Divide Error）。
2. 作業系統核心接手此硬體陷阱，並對行程送出 POSIX 訊號 **`SIGFPE`**（歷史名稱為 Floating-Point Exception，實際上涵蓋所有整數與浮點算術錯誤）。
3. 由於 `SIGFPE` 是作業系統訊號而非 C++ 例外，控制流程直接繞過整個 `try / catch` 區塊，作業系統依預設處置中止行程（回傳結束碼 `136`，即 `128 + 8`）。

### 4.3 Solution：事前檢查除數並主動拋出 C++ 例外（Listing 12.2）

> "The CPU determines that a divide-by-zero operation is in effect and balks. In C++, this raises a signal, which triggers a signal floating-point exception (SIGFPE) handler. This signal is not a C++ exception; therefore, the universal catch block does not execute." — Ch12 §12.1 Mistake 91 / Solution

雖然理論上可以註冊自訂的 `SIGFPE` 訊號處理函式（signal handler），但訊號發生後幾乎不可能安全地把控制流程恢復回正常的 C++ 執行點（且在訊號處理函式中能安全呼叫的函式極度受限）。唯一正途是在執行除法之前主動檢查除數，並透過標準 C++ 例外（如 `std::invalid_argument`）把錯誤轉成語言層級可預測、可恢復的控制流：

```cpp
// 正確寫法（改寫自原書 Listing 12.2，補齊標頭檔並改以 const 參考捕獲例外）
#include <iostream>
#include <stdexcept>

bool divides(int b, int a) {
    // 事前攔截除以零，避免觸發硬體錯誤與未定義行為
    if (b == 0)
        throw std::invalid_argument("divisor is zero");
    return a % b == 0;
}

int main() {
    int x = 0;
    int y = 42;
    try {
        if (divides(x, y))
            std::cout << x << " divides " << y << '\n';
    } catch (const std::invalid_argument& ex) { // 以 const 參考捕獲（避免切片與複製）
        std::cout << ex.what() << '\n';
    }
    return 0;
}
```

如此一來，當 `b == 0` 時會正常觸發 C++ 堆疊展開（stack unwinding）、清理沿途的區域物件（維持 RAII），並讓外層 `catch` 區塊以一致的方式記錄錯誤或恢復執行。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch12/code/m091-int-divzero-bad.cpp`](code/m091-int-divzero-bad.cpp) 與 [`notes/ch12/code/m091-divzero-fixed.cpp`](code/m091-divzero-fixed.cpp)）。

**1. 錯誤版（無 sanitizer）：編譯 0 警告，執行期直接觸發 `SIGFPE`（exit 136），完全繞過 `catch (...)`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch12/code/m091-int-divzero-bad.cpp -o /tmp/m091-bad && /tmp/m091-bad
Floating point exception (core dumped)
exit code: 136
```

**2. 錯誤版（開啟 ASan／UBSan）：UBSan 直接點出第 7 行 `division by zero`，ASan 攔截 `FPE`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch12/code/m091-int-divzero-bad.cpp -o /tmp/m091-bad-ubsan && /tmp/m091-bad-ubsan
notes/ch12/code/m091-int-divzero-bad.cpp:7:14: runtime error: division by zero
AddressSanitizer:DEADLYSIGNAL
=================================================================
==43856==ERROR: AddressSanitizer: FPE on unknown address 0x55f7618b03de (pc 0x55f7618b03de bp 0x7ffef2771c80 sp 0x7ffef2771c60 T0)
    #0 0x55f7618b03de in divides(int, int) notes/ch12/code/m091-int-divzero-bad.cpp:7
    #1 0x55f7618b0419 in main notes/ch12/code/m091-int-divzero-bad.cpp:14
...
SUMMARY: AddressSanitizer: FPE notes/ch12/code/m091-int-divzero-bad.cpp:7 in divides(int, int)
==43856==ABORTING
```

**3. 修正版＋IEEE 754 浮點數除以零實測（含 `-fsanitize=address,undefined`）：整數例外安全捕獲，浮點數靜默產出 `inf` / `-inf` / `-nan`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch12/code/m091-divzero-fixed.cpp -o /tmp/m091-fixed && /tmp/m091-fixed
=== 1. 事前檢查並拋出 C++ 例外 ===
caught exception: divisor is zero
6 divides 42
-1 divides INT_MIN (safe)

=== 2. IEEE 754 浮點數除以零（不觸發 SIGFPE，改產出 inf / -inf / nan）===
IEEE 754 (is_iec559): true
 1.0 / 0.0 = inf (isfinite=false, FE_DIVBYZERO=true)
-1.0 / 0.0 = -inf (isinf=true)
 0.0 / 0.0 = -nan (isnan=true, FE_INVALID=true)
```

若額外開啟 `-fsanitize=float-divide-by-zero`，UBSan 也會替浮點數除以 `0.0` 發出警訊（但預設仍繼續產出 IEEE 754 特殊值）：

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=float-divide-by-zero notes/ch12/code/m091-divzero-fixed.cpp -o /tmp/m091-fdiv && /tmp/m091-fdiv
...
notes/ch12/code/m091-divzero-fixed.cpp:42:26: runtime error: division by zero
notes/ch12/code/m091-divzero-fixed.cpp:45:27: runtime error: division by zero
notes/ch12/code/m091-divzero-fixed.cpp:48:28: runtime error: division by zero
 1.0 / 0.0 = inf (isfinite=false, FE_DIVBYZERO=true)
-1.0 / 0.0 = -inf (isinf=true)
 0.0 / 0.0 = -nan (isnan=true, FE_INVALID=true)
```

### 4.5 筆者補充：第二個 `SIGFPE` 邊界陷阱與原書小註記

*(筆者補充)* 實務上寫除法防禦還需要注意以下四點：

1. **不只 `b == 0`——`INT_MIN / -1` 與 `INT_MIN % -1` 也會觸發 `SIGFPE`**：在二補數（two's complement）架構上，32 位元有號整數範圍為 `-2,147,483,648`（`INT_MIN`）到 `2,147,483,647`（`INT_MAX`）。計算 `INT_MIN / -1` 的商 `+2,147,483,648` 超出 `int` 上限，依標準 `[expr.mul]/4` 屬有號整數溢位（UB）；在 x86_64 上 `idiv` 指令一樣會觸發 `#DE` → `SIGFPE` 當機！因此本機範例 `m091-divzero-fixed.cpp` 同時防禦了 `a == INT_MIN && b == -1`。
2. **IEEE 754 浮點數除以 `0.0` 的行為差異**：在遵守 IEEE 754（`std::numeric_limits<double>::is_iec559 == true`）的平台上，非零浮點數除以 `0.0` 產生 `±inf`（設定 `FE_DIVBYZERO`），`0.0 / 0.0` 產生 `NaN`（設定 `FE_INVALID`），**預設不會發送 `SIGFPE`**。若程式不預期處理無限大或非數值，務必在除法前檢查除數、或在關鍵計算後以 `std::isfinite()` 把關。
3. **無例外（no-exception）替代方案**：在禁用例外（`-fno-exceptions`）或高頻熱路徑中，可用 `std::optional<bool>`（C++17）或 `std::expected`（C++23）表達「運算失敗」，或針對不該發生的內部違規使用 `assert(b != 0)`（見 Mistake 83）。
4. **原書小註記／勘誤**：
   - `Listing 12.1` 省略 `#include <iostream>`；`Listing 12.2` 省略 `#include <iostream>` 與 `#include <stdexcept>`。
   - `Listing 12.2` 的 `catch(std::invalid_argument ex)` 以**傳值（by value）**捕獲例外，違背前文 Mistake 81 的原則，建議改為 `catch (const std::invalid_argument& ex)`。
   - `Solution` 段落將預設 `SIGFPE` 處理歸因於「C++ runtime code」，精確而言 `SIGFPE` 是 POSIX 作業系統訊號，預設處置（`SIG_DFL`）係由作業系統核心直接終止行程；且整數除以零觸發的 `SIGFPE` 源於 CPU 整數除法陷阱 `#DE`，與 IEEE 754 浮點規範（預設產出 `inf`/`nan` 而非送出訊號）並不相同。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 浮點例外訊號（`SIGFPE`） | POSIX 作業系統的算術錯誤訊號（編號 8），雖名為 floating-point exception，但整數除以零與 `INT_MIN / -1` 亦會觸發 |
| 取餘數運算子（modulus operator, `%`） | 計算整數除法餘數的運算子，除數為 `0` 時與 `/` 相同皆為 UB |
| 堆疊展開（stack unwinding） | 拋出 C++ 例外後，執行期系統沿呼叫堆疊逐層呼叫區域物件解構子的機制（`SIGFPE` 不會觸發此機制） |
| IEEE 754（IEC 60559） | 定義二進位浮點數表示法、`±inf`、`NaN` 與浮點例外旗標（`FE_DIVBYZERO`、`FE_INVALID`）的國際標準 |
| `NaN`（Not a Number） | IEEE 754 用以表示未定型運算結果（如 `0.0 / 0.0`）的特殊浮點值，與任何值（含自身）比較皆為 `false` |

---

## 6. 重點整理

**原書 Recommendations**
- 謹慎區分術語含義，切勿以為所有稱作「exception」的機制都是 C++ 的 `try / catch` 例外。
- 若想深入理解電腦中浮點數的表示法、限制與特殊值，建議瀏覽 IEEE 754 標準。
- 牢記電腦數值型別皆有上下界（例如 32 位元有號整數範圍僅為 `-2,147,483,648` 至 `2,147,483,647`），務必防範上溢（overflow）、下溢（underflow）與除以零。

**筆者實務補充**
- 整數 `/` 與 `%` 前務必守住 `b == 0`（及有號型別的 `INT_MIN` 配 `-1`）；浮點數除法若不允許 `inf`／`nan`，除了事前檢查外也可用 `std::isfinite()` 驗證，測試期開啟 `-fsanitize=undefined`（必要時加 `-fsanitize=float-divide-by-zero`）。

- **See also**：
  - [Mistake 83：Failing to use assertions](../ch11/m083-failing-to-use-assertions.md)（針對內部前置條件違規的更積極防禦手段）
  - [Mistake 81：Failing to throw by value and catch by reference](../ch10/m081-failing-to-throw-by-value-and-catch.md)（修正 `Listing 12.2` 傳值捕獲例外的細節）
  - [Mistake 98：Wrongly comparing floating-point values](m098-wrongly-comparing-floating-point-values.md)（更多 IEEE 754 浮點數行為陷阱）
- **所以呢**：學會分辨硬體訊號與語言例外後，下一篇 Mistake 92 要看另一個靠「肌肉記憶」寫程式時極易中招的控制流陷阱——**在 `while` 迴圈裡用 `continue`，為何一不小心就寫出無窮迴圈？**
