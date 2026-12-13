# Mistake 41：錯誤的類別成員初始化順序（Incorrect class initialization order）

> 原書：Ch6 §6.6（Part 2 Transitional C++ ／ 第 6 章 Better premodern C++）｜分類：效能（performance）／有效性（effectiveness）｜最低標準：C++98

C++ 建構子的成員初始化串列（member initializer list）看起來像是照你寫的順序由左到右執行，但事實並非如此：**編譯器永遠嚴格依照類別裡「成員變數的宣告順序」來初始化**。只要某個較早宣告的成員在初始化串列中引用了較晚宣告的成員，它讀到的就是尚未建構的垃圾記憶體——輕則算出錯誤數字，重則當場拋出 `std::bad_alloc` 或崩潰。

---

## 1. 基本概念

- **初始化順序由宣告順序決定（C++ `[class.base.init]`）**：不論建構子的初始化串列怎麼排列，物件建構順序永遠固定為「基底類別 → 非靜態資料成員（依類別定義中由上而下的宣告順序）→ 建構子本體」。
- **為什麼語言非這樣規定不可？** *(筆者補充)*：一個類別可以有多個建構子（各自能寫不同順序的初始化串列），但**只能有一個解構子**；為了保證解構永遠嚴格依照建構的**相反順序**進行，所有建構子都必須遵循同一套固定建構順序——也就是類別內的宣告順序。
- **初始化串列 vs 建構子本體賦值**：若不在初始化串列裡初始化類別型別成員（如 `std::string`），編譯器仍會先在進入建構子本體前呼叫它們的預設建構子（default constructor），進入本體後再呼叫指定運算子（`operator=`），等於白做兩倍工；且 `const`、參考（`T&`）與無預設建構子的成員根本不能在建構子本體賦值。
- **三種成員初始化寫法比較** *(筆者補充)*：

| 寫法 | 執行次數（以 5 個 `std::string` 為例） | 會踩未初始化順序 UB 嗎？ | 支援 `const`／參考成員 |
| --- | --- | --- | --- |
| 初始化串列與宣告順序不符（Listing 6.11） | 第 1 步就崩潰（UB） | **會（直接讀未建構成員）** | 是 |
| 全部改放建構子本體賦值（Listing 6.12） | 5 次 default ctor＋5 次 assign＋1 次暫時建構＝**11 次** | 不會（但效能差） | **否** |
| 調整宣告順序＋對齊初始化串列（Listing 6.13） | 5 次直接建構＝**5 次** | 不會（且 `-Wreorder` 0 警告） | **是** |
| 乾脆不存相依欄位，改由 `const` 方法即時計算 | 4 次直接建構 | **從根源消滅相依順序問題** | 是 |

> "The developer made a mistake in this assumption; although the full instance variable seems to be initialized last, the compiler writes code to initialize the variables in declaration order. Therefore, full is initialized first, before any of the others. The concatenation of these uninitialized variables causes an exception or other nasty behavior." — Ch6 §6.6 Mistake 41 / Analysis

---

## 2. 錯誤長什麼樣（全景）

![Mistake 41：成員初始化順序由「宣告順序」決定，而非「初始化串列順序」](figs/m041-init-order.png)

- **辨識特徵（code smell）**：
  - 類別定義中，相依於其他成員的組合欄位（如 `full`、`area`、`end`）被宣告在它所依賴的原始欄位（如 `first`/`title`、`width`/`height`）上方。
  - 初始化串列的順序與類別成員宣告順序不一致。
  - 編譯器警告：開啟 `-Wall`（含 `-Wreorder`）時，`g++` 會立即警告 `'Person::title' will be initialized after 'std::string Person::full' [-Wreorder]`；對基本型別還可能連帶觸發 `-Wuninitialized`。
  - Sanitizer 訊息：在 `Listing 6.11` 裡，尚未建構的 `std::string` 內部長度欄位是堆疊垃圾值，嘗試串接配置記憶體時，ASan 立刻報出 `ERROR: AddressSanitizer: requested allocation size 0x7f33... exceeds maximum supported size`（無 ASan 時則拋出 `std::bad_alloc` 或 `SIGSEGV`）。
- **出事層級**：**執行期（runtime）**（讀取未建構物件屬未定義行為，視成員型別表現為垃圾數值、`std::bad_alloc` 或崩潰；開啟 `-Wall` 可在編譯期靠 `-Wreorder` 攔截）。

### 2.1 相關語言規則地圖

```text
C++98  [class.base.init] 初始化順序規則    ---- 成員永遠依宣告順序建構、反序解構（本篇核心）
C++98  -Wreorder（包含於 -Wall）          ---- 編譯期抓出初始化串列與宣告順序不一致
C++11  類別內成員預設初始值（NSDMI）       ---- 仍遵循相同宣告順序（見 Mistake 5）
C++11  建構子本體 vs 初始化串列            ---- 避免 default ctor + assign 雙重成本（見 Mistake 60）
```

---

## 3. 判斷與修正流程

入口：在 code review 看到建構子的成員初始化串列，或編譯器跳出 `-Wreorder` 警告。

```text
檢視建構子的成員初始化串列 ->
    初始化串列中，某成員的初始值是否依賴另一個成員變數？
        是 -> 先問：這個衍生欄位（如 full / area）真的需要存成成員嗎？
                  不需要 -> 刪掉該成員，改用 const 計算型 accessor（見 Mistake 51） ## 4.5
                  需要存 -> 調整類別成員宣告順序：把被依賴的成員放前面、相依成員放後面 ## 4.3
                            （或者直接用建構子參數 f/m/l/t 組合，不引用成員變數！）    ## 4.5
        否 -> 仍應讓初始化串列的書寫順序與類別宣告順序完全一致（消除 -Wreorder）       ## 4.3
    有人想把初始化全移進建構子本體來「掌控順序」？
        -> 勸退！會付出 default ctor + assign 兩倍成本，也無法用於 const／參考成員     ## 4.2 / 4.4
```

![Mistake 41：建構子本體賦值（Listing 6.12）vs 初始化串列（Listing 6.13）](figs/m041-cost-flow.png)

---

## 4. 詳細分析

### 4.1 Problem：把 `full` 宣告在最上方，卻在初始化串列最後才寫它（Listing 6.11）

> "When the code is run on my system, a std::bad_alloc exception is thrown. A developer would fix this error. This result is one possible effect of this problem; your system may behave differently. Regardless, the code has a problem that results in undefined behavior." — Ch6 §6.6 Mistake 41 / Problem

⚠ 錯誤示範（節錄自原書 `Listing 6.11`，完整範例見 [`notes/ch06/code/m041-wrong-init-order.cpp`](code/m041-wrong-init-order.cpp)）：

```cpp
struct Person {
    std::string full;   // ⚠ 宣告在第 1 位 -> 實際上會最先初始化！
    std::string first;
    std::string middle;
    std::string last;
    std::string title;
    // ⚠ 開發者誤以為 full 會最後執行，其實此時 title/first/middle/last 全都還沒建構！
    Person(std::string f, std::string m, std::string l, std::string t) :
        first(f), middle(m), last(l), title(t),
        full(title + ' ' + first + ' ' + ' ' + middle + ' ' + last) {}
};
```

因為 `full` 宣告在第一行，它會第一個執行 `title + ' ' + ...`，把四個根本還沒執行過建構子的 `std::string` 垃圾記憶體拿來做字串串接，瞬間引爆 UB。

### 4.2 Analysis：躲進建構子本體雖能跑，卻付出兩倍成本（Listing 6.12）

> "The compiler ensures all class instances are initialized using their default constructor. Therefore, all instance variables are initialized to their default value in the initializer list. After this initialization, the constructor body is executed, and parameter values are assigned to the existing instances. This is twice the cost for each operation" — Ch6 §6.6 Mistake 41 / Analysis

原書 `Listing 6.12` 示範了新手常見的「逃避式修正」——把初始化串列整個刪掉，全部改寫在建構子本體裡做 `first = f; ... full = title + ...;`。這麼做雖然不再踩未建構順序 UB，但編譯器還是會先替五個 `std::string` 全數執行一次預設建構子，進本體後再逐一賦值，白白把 5 次建構膨脹成 11 次建構／指定操作。

### 4.3 Solution：調整成員宣告順序，並堅持使用初始化串列（Listing 6.13）

> "Since the compiler will use the initialization list form for initializing every class-based instance variable (not primitives) in the declaration of this class, if order is important, the ideal approach is to sequence the variables in the order in which they should be initialized." — Ch6 §6.6 Mistake 41 / Solution

將 `full` 移到類別宣告的最後一行，讓「宣告順序」與「初始化串列順序」完全對齊（節錄自原書 `Listing 6.13`）：

```cpp
struct Person {
    std::string first;
    std::string middle;
    std::string last;
    std::string title;
    std::string full; // 移到最後宣告：前 4 個成員都已完整建構
    Person(std::string f, std::string m, std::string l, std::string t) :
        first(f), middle(m), last(l), title(t),
        full(title + ' ' + first + ' ' + middle + ' ' + last) {}
};
```

### 4.4 實測（本機編譯執行）

以下以本機 `g++ 11.4.0` 搭配 `-fsanitize=address,undefined` 實測順序錯置版（[`m041-wrong-init-order.cpp`](code/m041-wrong-init-order.cpp)）與建構次數對照版（[`m041-body-vs-initlist.cpp`](code/m041-body-vs-initlist.cpp)）：

**1. 錯誤版：`-Wreorder`／`-Wuninitialized` 警告、`BadRect` 算出垃圾 `area=0`、`Person` 觸發 ASan 崩潰**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m041-wrong-init-order.cpp -o /tmp/m041-bad && /tmp/m041-bad
notes/ch06/code/m041-wrong-init-order.cpp:11:9: warning: ‘BadRect::height’ will be initialized after [-Wreorder]
notes/ch06/code/m041-wrong-init-order.cpp:23:17: warning: ‘Person::title’ will be initialized after [-Wreorder]
notes/ch06/code/m041-wrong-init-order.cpp:14:55: warning: ‘*this.BadRect::width’ is used uninitialized [-Wuninitialized]

=== 範例 A：整數成員順序錯置（讀取未初始化成員）===
width=6, height=7, area=0（預期 42，實為未初始化垃圾運算）

=== 範例 B：原書 Listing 6.11（未建構 std::string 串接）===
==49967==ERROR: AddressSanitizer: requested allocation size 0x7f336ea2ada2 exceeds maximum supported size of 0x10000000000
SUMMARY: AddressSanitizer: allocation-size-too-big
==49967==ABORTING
```

**2. 建構子本體賦值（Listing 6.12）vs 初始化串列對齊（Listing 6.13）操作次數實測**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m041-body-vs-initlist.cpp -o /tmp/m041-good && /tmp/m041-good
Listing 6.12（建構子本體賦值） -> default_ctor=5, value_ctor=1, copy_ctor=0, copy_assign=4, move_assign=1（合計 11 次操作）
  p1.full = Hon. Hank M. Hye
Listing 6.13（初始化串列對齊） -> default_ctor=0, value_ctor=1, copy_ctor=4, copy_assign=0, move_assign=0（合計 5 次操作）
  p2.full = Hon. Hank M. Hye
修正版 Person.full = Hon. Hank M. Hye
```

實測清楚印證：建構子本體賦值總計執行 **11 次**操作（含 5 次白做的 default ctor），調整宣告順序並用初始化串列只要 **5 次**直接建構。

### 4.5 筆者補充：比「排對順序」更防呆的兩個做法

*(筆者補充)*
1. **用建構子參數而不是成員變數來算 `full`**：若真的要存 `full`，把 `full(t + ' ' + f + ' ' + m + ' ' + l)` 寫成引用**參數**而非成員，就完全消除了對成員宣告順序的隱性相依（日後就算別人重排類別成員也不會爆炸）；建構子參數改接 `const std::string&` 還能再省一次按值傳參複製。
2. **優先考慮根本不存衍生欄位**：如同 [Mistake 51](../ch08/m051-writing-nonessential-accessors.md) 所提，若 `full` 只是四個欄位的拼接，改寫成 `std::string fullName() const` 即時計算，既省記憶體又不會在未來修改姓氏後發生資料不同步。
3. **原書小註記**：`Listing 6.11`–`6.13` 皆省略 `#include <iostream>`／`<string>`，且三段程式碼裡 `first + ' ' + ' ' + middle` 都多打了一個多餘的 `+ ' '`（在名字與中間名間印出兩個空白）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 成員初始化串列（member initializer list） | 寫在建構子參數列冒號 `:` 後方的成員初始化語法，於進入建構子本體前直接建構各成員 |
| 宣告順序（declaration order） | 資料成員在類別定義中由上而下出現的順序，是 C++ 唯一採信的成員建構順序 |
| `-Wreorder` | GCC／Clang 內含於 `-Wall` 的警告選項，專門抓出初始化串列與宣告順序不一致之處 |
| 預設建構子（default constructor） | 不需引數的建構子；若成員未出現在初始化串列中，編譯器會自動呼叫它 |

---

## 6. 重點整理

**原書 Recommendations**
- 盡可能避免維護相依於其他欄位的組合成員變數；若確實需要，務必讓所有被依賴的零件成員宣告在前面。
- 所有成員變數都應透過初始化串列初始化——就算你沒寫，編譯器還是會暗中替類別成員產生預設初始化串列。
- 務必開啟編譯器警告（至少 `-Wall`），`-Wreorder` 是最早也最可靠能攔下這類順序 bug 的防線。

**筆者實務補充**
- 在初始化串列中優先使用「建構子參數」而非「其他成員」來計算初始值，並把 `-Werror=reorder` 加入 CI，徹底杜絕日後有人整理欄位排版時不小心弄出 UB。

- **See also**：
  - [Mistake 5：Not using in-class initializers](../ch02/m005-not-using-in-class-initializers.md)（C++11 類別內成員預設初始值）
  - [Mistake 51：Writing nonessential accessors](../ch08/m051-writing-nonessential-accessors.md)（衍生值改由計算型 accessor 產出而非冗餘儲存）
  - [Mistake 60：Failing to initialize all instance variables](../ch08/m060-failing-to-initialize-all-instance-variables.md)（透過初始化串列一次完成所有成員初始化）
  - [Mistake 100：Ignoring compiler warnings](../ch12/m100-ignoring-compiler-warnings.md)（開啟 `-Wall` 攔截 `-Wreorder` 等致命警告）
- **所以呢**：把單一類別的成員初始化搞定後，下一篇 [Mistake 42](m042-adding-nonvalue-types-to-containers.md) 要把物件放進 STL 容器——看看為什麼把衍生類別物件直接塞進 `std::vector<Base>` 會發生物件切片，以及在 Modern C++ 中該怎麼安全存放多型元素。
