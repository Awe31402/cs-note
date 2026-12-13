# Mistake 75：從解構子往外拋出例外（Throwing exceptions from destructors）

> 原書：Ch10 §10.3（Part 3 Classic (premodern) C++ ／ 第 10 章 Exceptions and resources）｜分類：正確性與有效性（correctness, influencing effectiveness）｜最低標準：C++98（C++11 起解構子預設為 `noexcept(true)`，規則更嚴格）

學會「建構子該拋例外」之後，很多人會直覺套用到解構子（destructor）上；但只要例外逃出解構子函式體，在 C++11 以後無論當下有沒有其他例外，都會因為解構子隱含 `noexcept(true)` 而立刻呼叫 `std::terminate()` 中止程式；即使刻意標成 `noexcept(false)`（或在 C++98 模式下），只要該解構子是在堆疊展開（stack unwinding）期間被呼叫，雙重例外衝突一樣會直接觸發 `std::terminate()` 墜毀。

---

## 1. 基本概念

- **解構子的兩種觸發時機**：一個局部物件的解構子會在兩種情境下被呼叫——(1) **正常離開作用域（normal exit）**，以及 (2) **因例外發生而進行堆疊展開（stack unwinding / error termination）**。解構子寫作時無從保證呼叫端一定處於正常流程。
- **堆疊展開期間的雙重例外（active exception collision）**：當第一個例外已經被拋出、執行期正在沿呼叫堆疊逐一銷毀局部物件時，若某個解構子又拋出第二個未捕獲例外，C++ 執行期不可能同時傳遞兩個例外，標準規定必須立刻呼叫 `std::terminate()`（預設呼叫 `std::abort()` 直接終止行程，不做後續堆疊展開，以保留當機現場供除錯器檢視）。
- **C++11 關鍵演進：解構子隱含 `noexcept(true)`** *(筆者補充)*：自 C++11 起，凡是未顯式標註 `noexcept(false)`（且所有基底類別與成員解構子皆為 `noexcept(true)`）的解構子，語言自動視其為 `noexcept(true)`。一旦有例外企圖離開解構子函式體，**連正常退出作用域都會立刻呼叫 `std::terminate()`**，根本撐不到堆疊展開。
- **「在解構子內拋出（throwing in）」vs「從解構子往外拋出（throwing from）」**：解構子呼叫的輔助函式內部也許會拋例外，這無法完全避免；但解構子必須自己用 `try { ... } catch (...)` 攔截並吞掉（例如寫入日誌），確保**零例外逃出解構子邊界**。
- **四種解構子例外處置行為對照**：

| 解構子寫法／標準 | 正常離開作用域時拋例外 | 堆疊展開期間拋例外 | 編譯器警告（`g++ 11.4 -Wall`） | 建議度 |
| --- | --- | --- | --- | --- |
| `~T() { throw ...; }`（C++98） | 碰巧被外層 `catch` 接住（埋下地雷） | **呼叫 `std::terminate()` 崩潰** | 無 | 絕對禁止 |
| `~T() { throw ...; }`（C++11–C++20，本篇實測重點） | **立刻呼叫 `std::terminate()` 崩潰**（因隱含 `noexcept`） | **立刻呼叫 `std::terminate()` 崩潰** | `-Wterminate` 警告 | 絕對禁止 |
| `~T() noexcept(false) { throw ...; }`（C++11+） | 勉強被外層 `catch` 接住 | **呼叫 `std::terminate()` 崩潰**（且破壞標準容器保證） | 無 | 極度危險，幾乎永不應使用 |
| `~T() noexcept { try { ... } catch (...) { log(); } }`（本篇正解） | 內部捕獲記錄，正常返回 | 內部捕獲記錄，原例外順利抵達外層 `catch` | 無（0 警告） | **唯一安全做法**（另可搭配公開 `close()`/`flush()`） |

> "When an exception is in progress, a second one being thrown causes the terminate function to be called. The default behavior of the std::terminate function call is to abort execution at that point without stack unwinding by calling std::abort." — Ch10 §10.3 Mistake 75 / Analysis

---

## 2. 錯誤長什麼樣（全景）

![Mistake 75：解構子拋出例外的兩條致命路徑 vs 正確內部捕獲](figs/m075-dtor-terminate.png)

- **辨識特徵（code smell）**：
  - 在 `~ClassName()` 裡直接寫 `throw`，或呼叫可能拋出例外的函式（如資料庫提交、檔案 flush、網路關閉、`std::string` 格式化後丟錯）卻沒有包 `try { ... } catch (...)`。
  - 編譯器警告：在 C++11/14/17/20 下開啟 `-Wall`，`g++` 會對解構子裡直接寫的 `throw` 發出 `warning: 'throw' will always call 'terminate' [-Wterminate]` 並附註 `note: in C++11 destructors default to 'noexcept'`。但請注意：**如果 `throw` 藏在解構子呼叫的另一個函式裡面，編譯器通常無法靜態抓出來**！
  - 執行期訊息：程式直接印出 `terminate called after throwing an instance of ...` 與 `Aborted`（Linux 退出碼 `134`，`SIGABRT`），外層即使有 `catch (...)` 也完全無法攔截。
- **出事層級**：**執行期（runtime）**（立即以 `std::terminate()` → `std::abort()` 暴力終止行程，跳過所有尚未執行的清理與外層錯誤恢復邏輯）。

### 2.1 相關語言規則地圖

```text
C++98  stack unwinding / std::terminate()  ---- 已有活躍例外時解構子再拋出即呼叫 std::terminate()
C++11  implicitly noexcept(true) dtor      ---- 解構子預設為 noexcept(true)，連正常路徑逃出也立刻 terminate（關鍵！）
C++11  noexcept(false)                     ---- 雖可關閉預設 noexcept，仍躲不過堆疊展開雙重例外崩潰
C++17  std::uncaught_exceptions()          ---- 取代已移除的 std::uncaught_exception()，用於判斷是否處於展開期（筆者補充）
```

---

## 3. 判斷與修正流程

入口：在 code review 看到解構子內有 `throw` 語句，或呼叫了未標記 `noexcept` 的清理函式（I/O、網路、DB、記憶體配置）。

```text
審查 ~ClassName() 的實作 ->
    解構子本身直接寫了 throw？
        是 -> 移除 throw；錯誤不該透過解構子往外回報                             ## 4.1 / 4.2
              (C++11+ 下即使正常退出也會因預設 noexcept 直接 std::terminate()!)   ## 4.4 / 4.5
        否 ->
            解構子內呼叫的清理函式有可能拋出例外嗎？
                不可能（皆為 noexcept，例如 delete、釋放鎖、關閉 OS fd）-> 安全    ## 4.3
                有可能（如 flush 緩衝區、關閉連線、寫回磁碟）->
                    步驟 1：將可能失敗的清理作業包在 try { ... } catch (...) 內，
                           於 catch 中只記錄日誌，絕不 rethrow                    ## 4.3 / 4.4
                    步驟 2：若呼叫端需要得知清理失敗並做恢復 ->
                           額外提供公開的 close() / flush() 成員函式讓呼叫端主動呼叫，
                           解構子只負責 noexcept 兜底清理                         ## 4.4 / 4.5
```

![Mistake 75："Trouble Ahead" 堆疊展開時序對照（錯誤 vs 修正）](figs/m075-dtor-seq.png)

---

## 4. 詳細分析

### 4.1 Problem：在解構子直接拋出例外（Listing 10.3）

> "If a Page is destroyed with no valid Paragraph, it is considered an error. This situation seems to be an ideal time to throw an exception." — Ch10 §10.3 Mistake 75 / Problem

原書 `Listing 10.3` 示範一位剛學會例外處理的開發者，把「檢查錯誤就拋例外」直接照搬進 `Page::~Page()`：如果物件銷毀時 `pgph` 仍是空指標，就拋出 `std::string("destructor")`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 10.3，補上標頭檔以便編譯）
#include <iostream>
#include <string>

struct Paragraph {};

class Page {
private:
    std::string title;
    Paragraph* pgph;
public:
    Page(const std::string& title) : title(title), pgph(0) {}
    ~Page() {
        // ⚠ 錯誤：從解構子往外拋出例外
        // C++11 起解構子隱含 noexcept(true)，執行到這行必觸發 std::terminate()！
        if (pgph == 0)
            throw std::string("destructor");
        delete pgph;
    }
};

int main() {
    // 第一段：正常離開作用域銷毀 Page（C++98 碰巧能被 catch；C++11+ 直接秒崩！）
    try {
        Page p("Catching Up");
    } catch (const std::string& ex) {
        std::cout << "Exception caught: " << ex << '\n';
    }
    // 第二段：先拋出 "try block"，堆疊展開銷毀 Page 時又拋出 "destructor" -> 雙重例外崩潰
    try {
        Page p("Trouble Ahead");
        throw std::string("try block");
    } catch (const std::string& ex) {
        std::cout << "Exception caught: " << ex << '\n';
    }
    return 0;
}
```

原書指出程式在第二段 `"Trouble Ahead"` 會直接 `Aborted` 終止——而正如 §4.4 本機實測所證實的，**在現代 C++11–C++20 編譯器下，狀況甚至比原書描述的更慘烈：連第一段 `"Catching Up"` 都撐不過，程式在離開第一個 `try` 區塊當下就會直接 `std::terminate()`**！

### 4.2 Analysis：為什麼解構子拋例外注定引爆 `std::terminate()`

> "Destructors are especially vulnerable to this danger, since they are called under two conditions: normal termination and error termination. This unexpected behavior manifests when a destructor that throws is called under error conditions." — Ch10 §10.3 Mistake 75 / Analysis

原書從「雙重例外衝突」的角度剖析了根本原因（在 C++98 或顯式宣告 `~Page() noexcept(false)` 時特別清楚）：
1. **第一段 `"Catching Up"` 的虛假安全感**：在舊標準下，離開第一個 `try` 區塊時沒有任何其他例外正在進行，因此解構子拋出的例外「碰巧」能被外層 `catch` 攔下——這反而給了開發者「原來解構子也能拋例外」的致命錯覺。
2. **第二段 `"Trouble Ahead"` 的雙重例外碰撞**：`try` 區塊主動拋出 `"try block"` 後，C++ 執行期必須先執行堆疊展開（銷毀局部物件 `p`）才能跳進外層 `catch`。偏偏這時 `~Page()` 又拋出第二個例外 `"destructor"`。由於同時存在兩個未捕獲例外，C++ 無法抉擇，只能直接呼叫 `std::terminate()` → `std::abort()`。
3. **為什麼 `std::abort()` 不繼續展開堆疊**：正如原書所述，直接中止可保留當機那一刻的完整呼叫堆疊與記憶體現場，方便工程師事後以除錯器（例如 `gdb`；原書此處微誤植為 `dbg`）追查真正肇因。

而在 **C++11 之後**，委員會乾脆直接把解構子預設為 `noexcept(true)`，讓這顆定時炸彈在第一時間就暴露出來，並允許編譯器在編譯期就發出 `-Wterminate` 警告。

### 4.3 Solution：區分「在內部拋」與「往外拋」——以 `try/catch(...)` 封鎖解構子邊界（Listing 10.4）

> "The key is the difference between throwing in a destructor and throwing from a destructor. If the destructor executes code that throws, the destructor cannot control that behavior and may become a victim of the termination call." — Ch10 §10.3 Mistake 75 / Solution

> "The necessary approach for destructor code that potentially (or actually) throws is to wrap the code in a try block. The code in listing 10.4 shows this approach; it captures any exception and, presumably, logs the problem but does not rethrow the current exception or throw a different one." — Ch10 §10.3 Mistake 75 / Solution

原書 `Listing 10.4` 的修正原則簡潔而堅決：**任何可能拋出例外的解構子程式碼，都必須包進 `try { ... } catch (...)` 裡**；可以在 `catch (...)` 前面先寫具體型別的 `catch` 做細緻記錄，但最後一定要有兜底的 `catch (...)`，且**絕不可重新拋出（rethrow）或再拋新例外**：

```cpp
// 正確寫法（節錄自原書 Listing 10.4，補上標頭檔與 noexcept）
class Page {
private:
    std::string title;
    Paragraph* pgph;
public:
    Page(const std::string& title) : title(title), pgph(0) {}
    ~Page() noexcept {
        try {
            if (pgph == 0)
                throw std::string("destructor"); // 仍在內部拋出，但絕不讓它逃出函式體
            delete pgph;
        } catch (...) {
            // 吞掉並記錄錯誤，絕不 rethrow，確保堆疊展開安全繼續
            std::cout << "ERROR: exception captured in destructor\n";
        }
    }
};
```

如此一來，無論 `Page` 是正常離開作用域，還是在處理 `"try block"` 例外的堆疊展開過程中被銷毀，`~Page()` 都會把內部錯誤攔截下來轉成日誌，然後安靜返回，讓外層 `catch` 順利接住原本的 `"try block"` 例外。

### 4.4 實測（本機編譯執行）

以下以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 進行四組實測，完整驗證 **C++20 預設 `noexcept` 秒崩**、**C++98 行為**、**`noexcept(false)` 堆疊展開雙重例外崩潰**，以及 **Listing 10.4 修正版**（程式碼見 [`m075-dtor-throw-cpp20.cpp`](code/m075-dtor-throw-cpp20.cpp)、[`m075-dtor-throw-unwinding.cpp`](code/m075-dtor-throw-unwinding.cpp) 與 [`m075-dtor-catch-good.cpp`](code/m075-dtor-catch-good.cpp)）。

**1. 原書 `Listing 10.3` 直接以 `-std=c++20` 編譯執行：編譯器警告 `-Wterminate`，第一段就直接崩潰！**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch10/code/m075-dtor-throw-cpp20.cpp -o /tmp/m075-cpp20 && /tmp/m075-cpp20
notes/ch10/code/m075-dtor-throw-cpp20.cpp: In destructor ‘Page::~Page()’:
notes/ch10/code/m075-dtor-throw-cpp20.cpp:17:13: warning: ‘throw’ will always call ‘terminate’ [-Wterminate]
   17 |             throw std::string("destructor");
      |             ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
notes/ch10/code/m075-dtor-throw-cpp20.cpp:17:13: note: in C++11 destructors default to ‘noexcept’
terminate called after throwing an instance of 'std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> >'
Aborted (core dumped)
exit_code=134
```

注意：**`Exception caught: destructor` 根本沒有印出**！因為 C++11 起解構子隱含 `noexcept(true)`，第一段 `"Catching Up"` 離開 `try` 區塊當下就立刻呼叫 `std::terminate()`。

**2. 同一份 `Listing 10.3` 改用 `-std=c++98`（或在 C++20 刻意標 `~Page() noexcept(false)`）：完全重現原書的雙重例外崩潰**

```text
$ g++ -std=c++98 -Wall -Wextra -O0 -g notes/ch10/code/m075-dtor-throw-cpp20.cpp -o /tmp/m075-cpp98 && /tmp/m075-cpp98
Exception caught: destructor
terminate called after throwing an instance of 'std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> >'
Aborted (core dumped)
exit_code=134

$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch10/code/m075-dtor-throw-unwinding.cpp -o /tmp/m075-unwind && /tmp/m075-unwind
Exception caught: destructor
terminate called after throwing an instance of 'std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> >'
Aborted (core dumped)
exit_code=134
```

這組對照直接印證了原書的輸出是在 C++98 語意下跑出的結果，也證明就算你在 C++20 刻意寫 `noexcept(false)` 避開了第一段崩潰，第二段堆疊展開時的雙重例外依然無解。

**3. 修正版（`Listing 10.4`＋實務兩階段 `flush()` 模式，搭配 ASan／UBSan）：0 警告、不崩潰、原例外順利捕獲**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch10/code/m075-dtor-catch-good.cpp -o /tmp/m075-good && /tmp/m075-good
=== 1. 原書 Listing 10.4：解構子內捕獲，不逃出函式體 ===
ERROR: exception captured in destructor (Catching Up)
ERROR: exception captured in destructor (Trouble Ahead)
Exception caught: try block

=== 2. 實務進階：公開 flush() 主動回報錯誤 + 解構子 noexcept 兜底 ===
呼叫端成功攔截 flush() 錯誤：cannot flush unnamed document
[Document] fallback log in dtor: cannot flush unnamed document
```

### 4.5 筆者補充：兩階段清理模式、`std::uncaught_exceptions()` 與原書勘誤

*(筆者補充)* 以下四點在現代 C++ 實務上極為關鍵：

1. **「兩階段清理」模式（如 `std::fstream::close()`）**：如果資源關閉時真的可能失敗（例如寫檔 flush 磁碟滿了、資料庫交易 commit 失敗），而且呼叫端**需要知道並處理這個失敗**，標準做法是**額外提供一個可拋例外的公開 `close()` 或 `flush()` 成員函式**（參見 §4.4 第 2 段的 `Document::flush()`）。讓關心錯誤的呼叫端在離開作用域前主動呼叫 `close()` 並捕獲例外；若呼叫端忘了呼叫，解構子仍作為 `noexcept` 兜底安全網，把失敗吞下並寫日誌，絕不崩潰。
2. **為何 `~T() noexcept(false)` 在標準容器裡也是大災難**：STL 容器（如 `std::vector<T>`）與標準演算法普遍預設型別的解構子不拋例外；依據 C++ 標準 `[res.on.functions]`，只要傳給標準函式庫元件的型別在解構時拋出例外，行為直接就是**未定義行為（UB）**。
3. **C++17 `std::uncaught_exceptions()` 的正確用途**：C++98 曾提供 `bool std::uncaught_exception()`（C++17 廢棄、C++20 移除），C++17 改為回傳整數計數的 `int std::uncaught_exceptions()`。它可用於實作 Scope Guard（例如比較進入作用域與離開作用域時的計數，決定「出錯時 rollback、沒出錯時 commit」），但**請不要拿它當成「沒其他例外時就在解構子拋例外」的藉口**——在 C++11+ 解構子預設 `noexcept(true)` 且與 STL 契約衝突，讓解構子保持不拋例外仍是最穩健的鐵律。
4. **注意 `catch (...)` 裡本身也不能再拋例外**：在 `Listing 10.4` 的 `catch (...)` 裡呼叫了 `std::cout << ...`；若該串流被開啟了 `exceptions()` 錯誤旗標或系統日誌函式配置記憶體失敗拋出 `std::bad_alloc`，仍會逃出解構子觸發 `std::terminate()`。實務上在解構子的 `catch (...)` 內應優先使用不配置記憶體、不拋例外的底層日誌方式（例如 `std::fprintf(stderr, ...)`）。
5. **原書小註記／勘誤**：
   - **重要標準差異**：原書 `Listing 10.3` 宣稱第一段 `Page p("Catching Up")` 會印出 `Exception caught: destructor`、到第二段才 `Aborted`，並未提及 **C++11 起解構子隱含 `noexcept(true)`** 的規則；實測用 `-std=c++11`～`-std=c++20` 編譯原書程式碼時，`g++` 會警告 `-Wterminate` 且第一段就立刻呼叫 `std::terminate()`（僅 `-std=c++98` 或加上 `noexcept(false)` 才重現原書輸出）。
   - `Listing 10.3` 與 `Listing 10.4` 省略 `#include <iostream>` 與 `<string>`；且範例拋出 `std::string` 而非繼承自 `std::exception` 的型別（標準建議拋出 `std::exception` 衍生型別，詳見 Mistake 81）。
   - `Analysis` 第 3 段將除錯器 `gdb` 誤植為 `"debuggers (e.g., dbg)"`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 堆疊展開（stack unwinding） | 例外拋出後，C++ 執行期沿呼叫堆疊逆序銷毀各層局部物件、尋找對應 `catch` 區塊的過程 |
| `std::terminate()` | C++ 執行期遭遇無法處理的例外違規（如雙重例外或違反 `noexcept`）時呼叫的終止處理函式，預設呼叫 `std::abort()` |
| 隱含 `noexcept(true)`（implicitly `noexcept`） | C++11 起所有使用者宣告或預設產生的解構子，若未特別指定即自動具備不拋例外規格 |
| 全捕獲區塊（`catch (...)`） | 能攔截任何型別例外的通用 `catch` 語句，常用於解構子內兜底防止例外外洩 |
| 兩階段清理（two-phase cleanup） | 提供可拋例外的公開 `close()`/`flush()` 讓呼叫端主動處理清理錯誤，解構子則做 `noexcept` 兜底的設計模式 |
| `std::uncaught_exceptions()` | C++17 新增函式，回傳目前執行緒上正處於堆疊展開中的未捕獲例外數量 |

---

## 6. 重點整理

**原書 Recommendations**
- 絕不要從解構子往外拋出例外（do not throw exceptions **from** a destructor）；此時系統很可能已經有另一個例外正在處理中，會立刻導致程式強制終止。
- 如果解構子內執行的程式碼可能拋出例外，務必用 `try` 區塊包裹並以 `catch (...)` 捕獲，將其轉為日誌（或類似紀錄）訊息，**絕不重新拋出（rethrow）**。

**筆者實務補充**
- 牢記 C++11 起解構子預設就是 `noexcept(true)`：不要用 `noexcept(false)` 試圖繞過它；若呼叫端真的需要得知清理失敗（如 I/O flush），請提供公開的 `close()`／`flush()` 函式把錯誤提早在解構前處理完畢。

- **See also**：
  - [Mistake 2：Using empty exception specifications](../ch02/m002-using-empty-exception-specifications.md)（`noexcept` 與 `std::terminate()` 行為詳解）
  - [Mistake 57：Failing to use virtual destructors in polymorphic base classes](../ch08/m057-failing-to-use-virtual-destructors-in-polymorphic.md)（多型基底類別解構子的另一條鐵律）
  - [Mistake 74：Not throwing exceptions from constructors](m074-not-throwing-exceptions-from-constructors.md)（為什麼建構子與解構子的例外規則正好相反）
  - [Mistake 76：Allowing resource leaks when using exceptions](m076-allowing-resource-leaks-when-using-exceptions.md)（例外處理期間如何避免動態資源洩漏）
  - [Mistake 77：Failing to use the RAII pattern](m077-failing-to-use-the-raii-pattern.md)（以 RAII 全面解決例外與資源清理問題）
- **所以呢**：確立了「建構子該拋、解構子絕不往外拋」兩條黃金原則之後，下一個立刻浮現的實務難題是——**如果建構子裡已經手動配置了動態資源，接著在中途拋出例外，這些資源會不會全部洩漏？** 下一篇 **Mistake 76** 就來現場解剖例外期間的資源洩漏陷阱。
