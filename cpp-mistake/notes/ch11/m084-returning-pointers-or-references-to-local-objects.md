# Mistake 84：回傳區域物件的指標或參考（Returning pointers or references to local objects）

> 原書：Ch11 §11.4（Part 3 Classic (premodern) C++ ／ 第 11 章 Functions and coding）｜分類：正確性／可讀性／效能（correctness, readability & performance）｜最低標準：C++98

為了省下函式回傳時的「一次複製開銷」，不少人會把函式內建立的區域物件改成回傳指標（pointer）或參考（reference）。但只要函式一返回，該區域物件就已經被解構、其所屬的堆疊框架（stack frame）也已回收失效；呼叫端拿到的是懸垂指標／參考（dangling pointer/reference），存取它不只屬於未定義行為（undefined behavior, UB），最可怕的是有時竟會「剛好沒當機、印出殘缺甚至看似正常的資料」，讓 bug 潛伏到線上才引爆。

---

## 1. 基本概念

- **堆疊框架（stack frame）與自動儲存期（automatic storage duration）**：每次呼叫函式時，系統會在呼叫堆疊（call stack）上為該次呼叫配置一塊專屬框架，用來存放參數與區域變數。一旦函式返回（正常 `return` 或拋出例外），所有區域物件會依宣告相反順序執行解構子，整個堆疊框架隨即失效並歸還給後續函式呼叫重複使用。
- **懸垂參考／懸垂指標（dangling reference / dangling pointer）**：指向一個生命週期已經結束之物件的參考或指標。對其進行任何讀取或寫入都構成 C++ 標準下的未定義行為（UB）。
- **回傳值最佳化（RVO / NRVO）與隱式移動（implicit move）**：對於在函式內建立的具名區域物件並以傳值（return by value）回傳，編譯器通常會套用**具名回傳值最佳化（Named Return Value Optimization, NRVO）**，直接把物件建構在呼叫端的回傳槽位中（0 複製、0 移動）；即使某些條件下無法套用 NRVO，從 C++11 起語言也規定回傳區域變數時優先使用**移動建構子（move constructor）**而非深複製。
- **函式回傳物件的四種方式比較** *(筆者補充)*：

| 回傳方式 | 對象物件位置 | 安全性 | 效能與所有權成本 | 適用時機 |
| --- | --- | --- | --- | --- |
| 回傳區域變數的參考／指標（`const T&` / `const T*`） | 函式區域堆疊（已銷毀） | **⚠ 嚴重 UB（懸垂）** | 看似快，實則無效 | **永遠禁止**（本篇主角） |
| 傳值回傳區域變數（`T`） | 呼叫端回傳槽位 | **安全（無 UB）** | NRVO 達 0 複製；C++11+ 兜底 move | **回傳函式內新建物件的標準做法** |
| 以 `new` 配置於堆積並回傳裸指標（`T*`） | 堆積（heap） | 無懸垂，但易漏記憶體 | 動態配置開銷＋呼叫端須記住 `delete` | 應避免；真需堆積所有權應回傳 `std::unique_ptr<T>`（M78） |
| 回傳壽命長於函式的既有物件參考（如 `*this`、類別成員、傳入的參考參數） | 外部／物件本身 | 只要宿主仍存活即安全 | 零複製 | `operator=`、`operator<<`、容器 `operator[]` 等 |

> "The ability to create values or objects in one place and transfer them to other areas is a powerful technique that modularizes code." — Ch11 §11.4 Mistake 84

---

## 2. 錯誤長什麼樣（全景）

![Mistake 84：回傳區域物件參考／指標的堆疊懸垂 vs 傳值回傳（NRVO）](figs/m084-stack-dangling.png)

- **辨識特徵（code smell）**：
  - 函式回傳型別是 `T&`、`const T&`、`T*` 或 `const T*`（或是 C++17 `std::string_view` / C++20 `std::span` 這類非擁有型視圖），而 `return` 的對象卻是在函式體內新宣告的區域變數（或是由該區域變數衍生出來的指標／視圖）。
  - 編譯器警告：直接回傳區域變數時，開啟 `-Wall`（`-Wreturn-local-addr`）`g++` 會立刻警告 `warning: reference to local variable 'combined' returned` 或 `address of local variable 'combined' returned`——**但只要經過一層輔助函式轉發參考或包進 `std::string_view`，靜態警告就可能完全失效！**
  - Sanitizer 訊息：開啟 `-fsanitize=address,undefined` 並加上 `ASAN_OPTIONS=detect_stack_use_after_return=1` 執行，ASan 會直接抓出 `ERROR: AddressSanitizer: stack-use-after-return`，並明確指出越界存取落在已返回函式的區域變數 `'combined'` 內。
- **出事層級**：**執行期（runtime）**（未定義行為：幸運時立即 `SIGSEGV` 當機，不幸時靜默印出亂碼或看似正常的殘留記憶體，成為最難追查的偶發性 bug）。

### 2.1 相關語言規則地圖

```text
C++98  自動儲存期與懸垂參考／指標 [basic.life] ---- 區域物件離開作用域即解構，繼續存取為 UB（本篇核心）
C++98  RVO / NRVO（Copy Elision）              ---- 傳值回傳可由編譯器省略複製建構（見 Mistake 63）
C++11  Implicit Move on Return                 ---- 即使未觸發 NRVO，return local 仍優先移動而非深複製（見 M1）
C++11  std::unique_ptr<T>                      ---- 真需在堆積配置物件回傳時，用智慧指標取代裸指標（見 M8、M78）
C++17  std::string_view / C++20 std::span      ---- 非擁有視圖本質等同指標，指向區域 std::string 一樣會懸垂（筆者補充）
```

---

## 3. 判斷與修正流程

入口：在 code review 看到函式回傳參考（`T&` / `const T&`）、指標（`T*`）或非擁有視圖（`std::string_view` / `std::span`）。

```text
檢查 return 語句回傳的目標物件是在哪裡建立的？
    函式內部宣告的區域變數（或以區域變數作為底層緩衝的 view/ptr）->
        絕對不可回傳其指標、參考或視圖！（離開函式即解構與回收堆疊）         ## 4.1 / 4.2
        修正方式：
            一般值型別／容器／std::string ->
                直接改為「傳值回傳（return by value）」                        ## 4.3
                （享受 NRVO 零複製與 C++11 隱式 move，實測驗證無額外複製）     ## 4.4
            多型物件或體積極大、確實需在堆積配置 ->
                不要回傳裸指標（避免洩漏），改回傳 std::unique_ptr<T>          ## 4.3 / 4.5
    函式外部已存在、且生命週期保證長於函式呼叫（例如 *this、成員變數、static）->
        可合法回傳參考（但仍須注意宿主物件生命週期與 const 正確性）            ## 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：為了省一次複製，回傳區域 `std::string` 的參考或指標（Listing 11.5）

> "The developer thought a function would make more sense in an output stream than creating a local object using operator+= and referencing that variable. The developer also saw this approach to minimize copying (a constructor and possibly a destructor call), thus improving performance." — Ch11 §11.4 Mistake 84 / Problem

原書 `Listing 11.5` 寫了一個字串串接函式 `catenate()`，開發者一方面希望在 `std::cout << catenate(msg1, msg2)` 裡寫起來順手，另一方面又想「少呼叫一次複製建構子與解構子」來提升效能，於是把回傳型別寫成了 `const std::string&`（並以註解示範同樣錯誤的指標版 `const std::string*`）：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 11.5，補上 #include <iostream> 與 <string> 以便編譯）
#include <iostream>
#include <string>

const std::string& catenate(const std::string& a, const std::string& b) {
    std::string combined(a);
    combined += b;
    // ⚠ 致命錯誤：combined 是區域變數，離開函式就已經解構並回收堆疊！
    return combined;
}

// 指標版本犯的是完全相同的錯：
// const std::string* catenate(const std::string& a, const std::string& b) {
//     std::string combined(a);
//     combined += b;
//     return &combined;
// }

int main() {
    std::string msg1 = "Hello, ";
    std::string msg2 = "world!";
    // ⚠ 未定義行為：輸出已經失效的區域物件參考
    std::cout << catenate(msg1, msg2) << '\n';
    return 0;
}
```

表面上呼叫點乾淨俐落，但這段程式從執行 `return combined;` 的那一刻起就已經跨入了未定義行為的深淵。

### 4.2 Analysis：堆疊框架失效後，「沒當機」其實比當機更慘

> "The catenate function creates a local std::string variable, combines the two parameters, and returns a pointer (or reference) to the local variable. The call site attempts to access the data. If the developer is lucky, the attempted access will cause a segmentation fault (or similar) and crash the program." — Ch11 §11.4 Mistake 84 / Analysis

`catenate()` 返回的瞬間，在幕後發生了兩件關鍵的事：
1. **區域物件立即解構**：`combined` 的解構子 `~basic_string()` 被呼叫。如果字串夠長而配置了堆積緩衝，該堆積記憶體會被歸還給配置器；即使字串較短落在 `std::string` 的短字串最佳化（SSO）內部緩衝，該物件在 C++ 語言模型中的生命週期也已經徹底終結。
2. **堆疊框架失效並開放覆寫**：`catenate()` 的堆疊框架被彈出（pop），原本存放 `combined` 的堆疊位址被標記為空閒區域，接下來呼叫 `operator<<` 時，新壓入的堆疊框架隨時可能把那塊記憶體覆蓋得面目全非。

原書點出最諷刺也最真實的工程現象：**如果程式立刻當機（segmentation fault），開發者其實是幸運的**——問題當場暴露；真正不幸的是「沒有當機」，因為原本堆疊上的位元組還沒被完全覆寫，程式在開發機上居然印出了預期結果，一路通過簡單測試並佈署上線，直到環境、最佳化等級或後續呼叫順序稍有變動才釀成無法重現的資料損毀。

### 4.3 Solution：改為傳值回傳，把效能交給編譯器（Listing 11.6）

> "This approach causes the copy constructor to be called, which incurs overhead (sometimes a destructor call). However, the copied result is correct and has no nasty undefined behavior. In most cases, return value optimization (RVO) can eliminate some of this overhead." — Ch11 §11.4 Mistake 84 / Solution

正確做法極為單純——把回傳型別的 `const ...&` 拿掉，**直接以傳值方式回傳 `std::string`**：

```cpp
// 正確寫法（節錄自原書 Listing 11.6，補上 #include <iostream> 與 <string>）
#include <iostream>
#include <string>

// 傳值回傳：語意安全無 UB，且現代編譯器可自動套用 NRVO 消除複製開銷
std::string catenate(const std::string& a, const std::string& b) {
    std::string combined(a);
    combined += b;
    return combined;
}

int main() {
    std::string msg1 = "Hello, ";
    std::string msg2 = "world!";
    std::cout << catenate(msg1, msg2) << '\n';
    return 0;
}
```

原書也提到另一種看似能「避開懸垂」的替代法：在函式內用 `new` 把物件建在堆積（heap）上再回傳指標。原書明確提醒這並不是好選擇——雖然消除了堆疊懸垂的 UB，卻把「誰該負責 `delete`」的新麻煩丟給呼叫端，既破壞可讀性又極易造成記憶體洩漏（若真需要堆積配置，應搭配現代 C++ 的 `std::unique_ptr`，見 Mistake 8 與 Mistake 78）。對一般值物件而言，**直接傳值回傳**就是最簡潔、安全且高效的唯一正解。

### 4.4 實測（本機編譯執行）

以下以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 完整實測「直接回傳區域參考／指標」、「間接轉發逃過靜態警告的懸垂參考」、以及「修正版傳值回傳＋NRVO 觀測」（完整程式碼見 [`notes/ch11/code/m084-return-local-ref.cpp`](code/m084-return-local-ref.cpp) 與 [`notes/ch11/code/m084-return-by-value.cpp`](code/m084-return-by-value.cpp)）：

**1. 錯誤版（直接回傳區域參考／指標）：編譯器發出 `-Wreturn-local-addr`，執行期立即 `SEGV`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch11/code/m084-return-local-ref.cpp -o /tmp/m084-bad
notes/ch11/code/m084-return-local-ref.cpp: In function ‘const string& catenateByRef(const string&, const string&)’:
notes/ch11/code/m084-return-local-ref.cpp:11:12: warning: reference to local variable ‘combined’ returned [-Wreturn-local-addr]
   11 |     return combined;
      |            ^~~~~~~~
notes/ch11/code/m084-return-local-ref.cpp: In function ‘const string* catenateByPtr(const string&, const string&)’:
notes/ch11/code/m084-return-local-ref.cpp:18:12: warning: address of local variable ‘combined’ returned [-Wreturn-local-addr]
   18 |     return &combined;
      |            ^~~~~~~~~

$ /tmp/m084-bad
Segmentation fault (core dumped)
$ /tmp/m084-bad ptr
Segmentation fault (core dumped)
```

*(註：GCC 11.4 偵測到直接回傳區域變數參考／指標時，會刻意將回傳位址改寫為空指標 `0`，所以在 UBSan 下會印出 `reference binding to null pointer` 並於零頁 `0x000000000008` 立即觸發 `SEGV`——這正是原書說的「幸運的當機」。)*

**2. 錯誤版（間接轉發 `return forwardRef(combined);`）：完全逃過編譯警告、裸跑印出殘缺亂碼且 `exit=0`，ASan 精準抓出 `stack-use-after-return`**

```text
$ /tmp/m084-bad indirect; echo "exit=$?"
Hello, w     
exit=0

$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch11/code/m084-return-local-ref.cpp -o /tmp/m084-bad-asan
$ ASAN_OPTIONS=detect_stack_use_after_return=1 /tmp/m084-bad-asan indirect
=================================================================
==42459==ERROR: AddressSanitizer: stack-use-after-return on address 0x7ff469cae130 at pc 0x7ff46e24008f ...
READ of size 13 at 0x7ff469cae130 thread T0
    #0 0x7ff46e24008e in __interceptor_fwrite ...
    #2 0x561642ac91b8 in main notes/ch11/code/m084-return-local-ref.cpp:41

Address 0x7ff469cae130 is located in stack of thread T0 at offset 48 in frame
    #0 0x561642ac89e4 in catenateIndirect(...) notes/ch11/code/m084-return-local-ref.cpp:26

  This frame has 1 object(s):
    [32, 64) 'combined' (line 27) <== Memory access at offset 48 is inside this variable
SUMMARY: AddressSanitizer: stack-use-after-return ...
==42459==ABORTING
```

看看裸跑的輸出：`Hello, w     `（後半段被 `operator<<` 的堆疊框架覆寫成空白／殘留位元組），程式卻若無其事地以 `exit=0` 正常結束！而開啟 `ASAN_OPTIONS=detect_stack_use_after_return=1` 後，ASan 直接點名這筆 13-byte 讀取踩進了已返回函式 `catenateIndirect` 的區域變數 `'combined'`。

**3. 修正版（Listing 11.6 傳值回傳 ＋ NRVO 追蹤）：0 警告、0 Sanitizer 錯誤、0 複製、0 移動**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch11/code/m084-return-by-value.cpp -o /tmp/m084-good && /tmp/m084-good
=== 1. 原書 Listing 11.6：安全傳值回傳 ===
Hello, world!
=== 2. 觀測 NRVO（傳值回傳不代表一定有複製開銷）===
  [ctor]  Hello, 
  result = Hello, world!
  [dtor]  Hello, world!
```

即使是在完全沒開最佳化的 **`-O0`** 下，`TrackedText result = makeGreeting(msg1, msg2);` 全程只印出 **1 次 `[ctor]` 與 1 次 `[dtor]`**——**0 次 `[copy]`、0 次 `[move]`**！這徹底打破「傳值回傳一定比較慢」的過時迷思。

### 4.5 筆者補充：NRVO、現代 C++ 隱蔽懸垂與原書勘誤

*(筆者補充)* 實務上還有三個延伸陷阱與兩處原書勘誤必須特別留意：

1. **NRVO 與 C++11 隱式移動（Implicit Move）**：原書 Solution 提到傳值回傳「會呼叫複製建構子，多數情況可由 RVO 消除」。更精確地說，回傳具名區域變數 `return combined;` 對應的是 **NRVO（Named Return Value Optimization）**（詳見 [Mistake 63](../ch09/m063-not-coding-for-return-value-optimization.md)）；而且自 C++11 起，即使在多分支回傳等無法觸發 NRVO 的情境，編譯器也會依 `[class.copy.elision]/3` 自動對區域變數套用**隱式移動（move）**而非深複製——千萬不要畫蛇添足寫成 `return std::move(combined);`，那反而會**破壞 NRVO**！
2. **現代 C++ 的新型態懸垂陷阱（`std::string_view`、lambda 捕獲）**：
   - 回傳指向區域 `std::string` 的 `std::string_view`（C++17）或指向區域陣列的 `std::span`（C++20），本質上和回傳 `const std::string*` 完全一樣，都是懸垂指標！
   - 把以參考捕獲區域變數的 lambda（如 `[&combined](){ return combined; }`）回傳到函式外，同樣是懸垂參考 UB。
3. **別把 `-Wreturn-local-addr` 當成萬靈丹**：如 §4.4 實測所示，只要經過一層參考轉發函式（例如 `std::min(combined, a)` 或自訂輔助函式），編譯器就未必發得出警告，務必在測試環境開啟 ASan（含 `detect_stack_use_after_return=1`）。
4. **原書小註記／勘誤**：
   - 原書 `Listing 11.5` 與 `Listing 11.6` 皆省略了 `#include <iostream>` 與 `#include <string>`（本機範例已補齊）。
   - **EPUB 排版殘留標記**：原書 `Listing 11.5` 的註解版指標函式第二行印出 `           [SA]const std::string& b) {`，其中的 **`[SA]`** 是出版排版流程殘留的換行／校對標記（並不屬於 C++ 語法）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 堆疊框架（stack frame） | 每次函式呼叫在呼叫堆疊上配置的記憶體區段，存放該次呼叫的參數與區域變數，返回即失效 |
| 懸垂指標／懸垂參考（dangling pointer / reference） | 指向生命週期已結束之物件的指標或參考，解參考或存取即屬未定義行為 |
| 堆疊釋放後使用（stack-use-after-return） | 函式返回後仍讀寫其已回收堆疊框架上的區域變數；可由 ASan 開啟 `detect_stack_use_after_return=1` 偵測 |
| 傳值回傳（return by value） | 函式以值型別回傳物件，由呼叫端擁有其完整生命週期，避免懸垂與手動記憶體管理 |
| 具名回傳值最佳化（NRVO, Named Return Value Optimization） | 編譯器將函式內具名區域回傳物件直接建構於呼叫端目標記憶體槽位、完全省略複製與移動的最佳化 |
| 隱式移動（implicit move） | C++11 起當 `return` 回傳區域變數且未觸發 NRVO 時，編譯器自動優先選用移動建構子而非複製建構子的規則 |

---

## 6. 重點整理

**原書 Recommendations**
- **永遠不要**回傳區域建立物件（locally created objects）的指標或參考；一律改以傳值回傳（return by value），讓編譯器透過 RVO／NRVO 最佳化效能。
- 徹底理解函式呼叫與返回如何影響堆疊記憶體（stack frame 的配置、區域物件解構與框架回收）。

**筆者實務補充**
- 同樣的鐵律也適用於 `std::string_view`、`std::span` 與以參考捕獲區域變數的 lambda；開發與 CI 測試務必開啟 `-Wall -Wextra`（注意 `-Wreturn-local-addr`）以及 `ASAN_OPTIONS=detect_stack_use_after_return=1`。

- **See also**：
  - [Mistake 63：Not coding for return value optimization](../ch09/m063-not-coding-for-return-value-optimization.md)（原書指定參考：如何寫出讓編譯器順利套用 RVO／NRVO 的函式）
  - [Mistake 1：Failing to use move semantics](../ch02/m001-failing-to-use-move-semantics.md)（即使未觸發 NRVO，移動語意如何讓傳值回傳依然低開銷）
  - [Mistake 78：Using raw pointers to resources](../ch10/m078-using-raw-pointers-to-resources.md)（為何不應改以 `new` 回傳裸指標來迴避區域變數生命週期問題）
- **所以呢**：學會用傳值安全回傳單一物件之後，那如果函式需要回傳**兩個以上的值**呢？下一篇 **Mistake 85** 將探討為何應該避免用輸出參數（output parameters）偷渡回傳值，改以更清晰的方式隔離輸入與輸出。
