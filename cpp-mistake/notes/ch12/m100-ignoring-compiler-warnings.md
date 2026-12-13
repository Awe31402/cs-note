# Mistake 100：忽視編譯器警告（Ignoring compiler warnings）

> 原書：Ch12 §12.10（Part 3 Classic (premodern) C++ ／ 第 12 章 General coding）｜分類：正確性（correctness，主要）、可讀性（readability，次要）、有效性（effectiveness，次要）｜最低標準：C++98（與標準版本無關；C++17 `[[maybe_unused]]`、`[[nodiscard]]` 可作進階搭配）

「反正編譯會過、只是 warning 而已」是 C++ 專案累積技術債最快的一條捷徑。許多編譯器警告背後藏著未初始化指標、型別窄化、變數遮蔽甚至離奇的拼字陷阱——只要一開始默許幾條「看起來無害」的警告留下來，很快就會膨脹成成千上萬條雜訊，把真正會讓線上服務崩潰的致命警訊徹底淹沒。

---

## 1. 基本概念

- **編譯器預設警告極度寬鬆**：為了相容數十年前的舊程式碼，GCC、Clang、MSVC 在**預設不加任何旗標**時幾乎保持靜默，連使用未初始化變數或未使用變數都不一定會提醒。
- **「`-Wall`」不是「All」**：這是 GCC／Clang 歷史上最容易誤會的旗標名稱——`-Wall` 只開啟最常見的一組警告，像未使用參數要靠 `-Wextra`，隱式精度流失要靠 `-Wconversion`，同名遮蔽要靠 `-Wshadow`，非標準擴充要靠 `-Wpedantic`。
- **主流編譯器常用警告防線對照** *(筆者補充)*：

| 防線層級 | GCC / Clang 旗標 | MSVC 對應旗標 | 主要攔截的問題類型 |
| --- | --- | --- | --- |
| 基本必開 | `-Wall -Wextra` | `/W4`（最低 `/W3`） | 未初始化變數、未使用變數／參數／標籤、有號無號比較、非虛擬解構子刪除 |
| 嚴謹標準 | `-Wpedantic` | `/permissive-` | 抓出 C99 VLA 等非 ISO C++ 編譯器私有擴充，確保跨平台可攜性 |
| 深度防雷 | `-Wconversion -Wshadow` | `/W4`＋額外規則 | 浮點／整數隱式窄化截斷、內外層區域變數或成員遮蔽 |
| 鎖死防線 | `-Werror`（建議放 CI） | `/WX` | 將警告升級為編譯錯誤，徹底阻斷新警告回流程式碼庫 |

> "Compiler warnings are meant for a purpose; ignoring them is unreasonable, since some lead to undefined behavior. Many warnings do not affect the operational characteristics of a program, but in some cases, they might; leaving them in can be dangerous." — Ch12 §12.10 Mistake 100

---

## 2. 錯誤長什麼樣（全景）

![C++ 編譯期警告與靜態分析四層防線漏斗圖](figs/m100-warning-funnel.png)

- **辨識特徵（code smell）**：
  - 建置腳本（`Makefile` / `CMakeLists.txt`）完全沒設定 `-Wall -Wextra`（或 MSVC `/W4`），只跑裸的 `g++ foo.cpp`。
  - 建置時終端機狂刷數百行黃字 warning，團隊習以為常直接捲到底只看有沒有 `error:`（原書作者甚至分享過曾接手一個高達 **21,283 條警告、跨 48 類** 的專案，光未使用變數就佔 5,176 條）。
  - 程式碼裡混雜未初始化指標、重構殘留的未使用參數與變數、`NULL` 誤當整數比較、甚至單冒號筆誤 `std:cout`（搭配 `using namespace std;` 時會被合法解析成 `goto` 標籤 `std:`！）。
- **出事層級**：**編譯期（compile time）已發出求救訊號，若被忽略就直奔執行期（runtime）炸成 UB／崩潰，並在維護期（maintainability）造成嚴重警告疲勞**。

### 2.1 相關語言規則地圖

```text
GCC/Clang  -Wall -Wextra                     ---- 基本必開防線（捕獲未初始化、未使用、指標算術等）
GCC/Clang  -Wpedantic -Wconversion -Wshadow  ---- 嚴格 ISO 標準、隱式窄化與變數遮蔽（參見 M61 / M99）
GCC/Clang  -Werror / -isystem                ---- 警告轉錯誤鎖死防線；-isystem 隔離第三方標頭警告
C++17      [[maybe_unused]] / [[nodiscard]]  ---- 標準屬性：精準表達刻意未使用或不可忽略回傳值
Tools      Cppcheck / clang-tidy / ASan/UBSan---- 補足編譯器看不到的深層靜態與執行期錯誤
```

---

## 3. 判斷與修正流程

入口：接手新專案、建立 CI 流程，或編譯時畫面上冒出編譯器警告。

```text
建立或維護 C++ 專案建置設定 ->
    是全新專案嗎？
        是 -> 第一天就開啟 -Wall -Wextra -Wpedantic（視團隊加 -Wconversion -Wshadow）
              並在 CI 啟用 -Werror 保持「零警告紀律」                    ## 4.3 / 4.4
        否（既有舊專案已累積大量警告）->
            一次全開 -Werror 會造成警告疲勞與無法建置！
            改採「漸進清零策略」：
                1. 優先修復會導致 UB 的警告（-Wuninitialized 等）       ## 4.1 / 4.2
                2. 一次開啟一個警告類別（如 -Wunused-variable）分批清零  ## 4.2 / 4.3
                3. 外部第三方函式庫用 -isystem 或局部 pragma 隔離警告   ## 4.5
                4. 全部歸零後，再於 CI 啟用 -Werror 防止回流             ## 4.3 / 4.4
    編譯器已經零警告了，就代表程式 100% 正確嗎？
        不是！-> 再加上靜態分析（Cppcheck / clang-tidy）與 Sanitizer    ## 4.3 / 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：預設編譯幾乎無聲，打開 `-Wall -Wextra` 才原形畢露（Listing 12.19）

> "The code in listing 12.19 compiles fine and produces only one warning (on my system; yours may vary). The compilation does not specify any additional checking. Given this relatively benign warning, it is tempting to continue development. After ignoring these apparently harmless warnings long enough, they accumulate until they become unmanageable." — Ch12 §12.10 Mistake 100 / Problem

原書 `Listing 12.19` 刻意濃縮了多種常見錯誤——未初始化指標、把 `NULL` 當整數比大小、未使用的變數與參數——但在預設編譯下竟然只冒出 1 條警告就順利產生執行檔：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 12.19，補上 <cstddef> 與 <iostream>）
#include <cstddef>
#include <iostream>

int compute(int* x, int y) {
    int* pos = x;       // ⚠ 未使用變數
    if (*x > NULL)      // ⚠ NULL 誤用於整數算術比較
        return *x + *x;
    return 0;
}

int main() {
    int* x;                  // ⚠ 未初始化指標，直接解參考屬 UB！
    int res = compute(x, 0); // ⚠ 傳入未初始化指標，且回傳值 res 完全沒用
    std::cout << "hello, world\n";
    return 0;
}
```

如果不開 `-Wall -Wextra`，這份充滿未定義行為的程式只會發出 1 條 `-Wpointer-arith` 警告便放行過關，一執行就在 `*x` 處隨時崩潰。

### 4.2 Analysis：每條警告背後往往藏著真正的設計問題或筆誤

> "Seemingly benign warnings can indicate several problems. First, unused parameters or variables may be evidence of refactoring code done to simplify the code base. If so, every function call must supply that extra useless parameter, confusing its meaning and increasing complexity." — Ch12 §12.10 Mistake 100 / Analysis

編譯器警告絕不是囉嗦的格式檢查，每一類警告通常都對應四種真實風險之一：
1. **重構沒收乾淨的殘留物**：未使用的參數（`y`）與變數（`pos`、`res`）往往代表介面早已簡化，卻還逼著所有呼叫端傳無意義的 `0`，或者其實忘了把計算結果接起來用。
2. **立即引發未定義行為的嚴重 bug**：未初始化變數（`int* x;`）被直接傳進 `compute` 解參考，幾乎永遠都是需要立刻修正的致命錯誤。
3. **觀念誤解**：寫出 `*x > NULL` 代表開發者混淆了空指標常數與整數 `0`（對應 [Mistake 7](../ch02/m007-failing-to-use-nullptr.md) 與 [Mistake 28](../ch05/m028-misunderstanding-null.md)）。
4. **無心的拼字陷阱**：例如原書警告輸出中出現的 `std:cout`（單冒號），搭配 `using namespace std;` 時竟會被解析成未使用的 `goto` 標籤 `std:` 而合法通過編譯——沒有 `-Wall` 的 `-Wunused-label` 根本難以察覺！

### 4.3 Solution：逐一清零警告、視情況開啟 `-Werror` 並搭配靜態分析（Listing 12.20）

> "Each warning should be considered a problem to be solved. Correcting the program text and moving on is usually easy in cases of typos. Consider whether unused variables or parameters are no longer needed or a cleanup step was needed during refactoring. When uninitialized variables are discovered, fix them immediately!" — Ch12 §12.10 Mistake 100 / Solution

面對警告的正確態度不是「加轉型或註解把它消音」，而是逐條釐清根因並修正程式碼：初始化指標 `x`、移除把 `NULL` 當整數比較的寫法、確實使用參數與回傳值。原書 `Listing 12.20` 清理後的結構如下（本機實測版另補上 `nullptr` 檢查與 `const`）：

```cpp
// 正確寫法（對照原書 Listing 12.20，補上標頭檔與 nullptr 防護）
#include <iostream>

int compute(const int* x, int y) {
    if (x == nullptr)
        return 0;
    if (*x > 0)
        return *x + y;
    return *x;
}

int main() {
    int n = 42;
    int* x = &n;
    int res = compute(x, 0);
    std::cout << res << " hello, world\n";
    return 0;
}
```

作者特別誠實地提醒：**零警告並不「證明」程式絕對正確**（例如邏輯公式寫錯編譯器看不出來），但它能在成本最低的編譯階段就掃清大量顯而易見的炸彈；此外也應善用 **Cppcheck**、**clang-tidy** 等靜態分析工具進一步把關。

### 4.4 實測（本機編譯執行）

以下以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 與 `clang++ 14.0.0` 實際編譯執行（完整程式碼見 [`notes/ch12/code/m100-warnings-bad.cpp`](code/m100-warnings-bad.cpp)、[`notes/ch12/code/m100-warnings-extra.cpp`](code/m100-warnings-extra.cpp) 與 [`notes/ch12/code/m100-warnings-clean.cpp`](code/m100-warnings-clean.cpp)）。

**1. `Listing 12.19` 對比：預設 `g++`（僅 1 條）vs `g++ -Wall -Wextra`（5 條）vs `clang++ -Wall -Wextra`（5 條且附修正提示）**

```text
$ g++ -std=c++20 notes/ch12/code/m100-warnings-bad.cpp -o /tmp/m100-bad1
notes/ch12/code/m100-warnings-bad.cpp: In function ‘int compute(int*, int)’:
notes/ch12/code/m100-warnings-bad.cpp:7:14: warning: NULL used in arithmetic [-Wpointer-arith]
    7 |     if (*x > NULL)      // ⚠ NULL 用於整數算術比較 [-Wpointer-arith]
      |              ^~~~

$ g++ -std=c++20 -Wall -Wextra notes/ch12/code/m100-warnings-bad.cpp -o /tmp/m100-bad2
notes/ch12/code/m100-warnings-bad.cpp:7:14: warning: NULL used in arithmetic [-Wpointer-arith]
notes/ch12/code/m100-warnings-bad.cpp:6:10: warning: unused variable ‘pos’ [-Wunused-variable]
notes/ch12/code/m100-warnings-bad.cpp:5:25: warning: unused parameter ‘y’ [-Wunused-parameter]
notes/ch12/code/m100-warnings-bad.cpp:14:9: warning: unused variable ‘res’ [-Wunused-variable]
notes/ch12/code/m100-warnings-bad.cpp:14:22: warning: ‘x’ is used uninitialized [-Wuninitialized]

$ clang++ -std=c++20 -Wall -Wextra notes/ch12/code/m100-warnings-bad.cpp -o /tmp/m100-bad4
notes/ch12/code/m100-warnings-bad.cpp:7:12: warning: comparison between NULL and non-pointer ('int' and NULL) [-Wnull-arithmetic]
...
notes/ch12/code/m100-warnings-bad.cpp:14:23: warning: variable 'x' is uninitialized when used here [-Wuninitialized]
notes/ch12/code/m100-warnings-bad.cpp:13:11: note: initialize the variable 'x' to silence this warning
    int* x;
          ^
           = nullptr
5 warnings generated.
```

**2. 進階旗標實測（`m100-warnings-extra.cpp`）：預設 `g++` 竟然 0 警告！打開嚴格旗標一次現形 4 類問題，`-Werror` 立即擋下建置**

```text
$ g++ -std=c++20 notes/ch12/code/m100-warnings-extra.cpp -o /tmp/m100-e0 && /tmp/m100-e0
inner total = 42
truncated = 3, outer total = 100
vla[0] = 7
hello from label trap

$ g++ -std=c++20 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror notes/ch12/code/m100-warnings-extra.cpp -o /tmp/m100-e2
notes/ch12/code/m100-warnings-extra.cpp:9:13: error: declaration of ‘total’ shadows a previous local [-Werror=shadow]
notes/ch12/code/m100-warnings-extra.cpp:15:21: error: conversion from ‘double’ to ‘int’ may change value [-Werror=float-conversion]
notes/ch12/code/m100-warnings-extra.cpp:20:9: error: ISO C++ forbids variable length array ‘vla’ [-Werror=vla]
notes/ch12/code/m100-warnings-extra.cpp:26:5: error: label ‘std’ defined but not used [-Werror=unused-label]
cc1plus: all warnings being treated as errors
```

**3. 清理後的程式（`m100-warnings-clean.cpp`）：雙編譯器最嚴格旗標＋`-Werror` 皆 0 警告通過**

```text
$ g++ -std=c++20 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -O0 -g notes/ch12/code/m100-warnings-clean.cpp -o /tmp/m100-clean && /tmp/m100-clean
42 hello, world

$ clang++ -std=c++20 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -O0 -g notes/ch12/code/m100-warnings-clean.cpp -o /tmp/m100-clean2 && /tmp/m100-clean2
42 hello, world
```

### 4.5 筆者補充：CI `-Werror` 策略、第三方標頭隔離與原書勘誤

*(筆者補充)*

1. **`-Werror` 應該開在 CI，而非直接寫死給下游發行版打包者**：在自家團隊開發與 CI 流水線開啟 `-Werror` 非常有效，能確保 PR 零警告合入；但若是開源函式庫的預設建置腳本，把 `-Werror` 寫死會導致使用者升級新版 GCC／Clang（新增了更聰明的警告）時無辜編譯失敗。業界最佳實務是透過 CMake 選項（如 `-DENABLE_WERROR=ON`）只在自家 CI 啟用。
2. **第三方標頭的警告隔離**：除了原書建議用包裝標頭加 `#pragma GCC diagnostic push/ignored/pop`（或 MSVC `#pragma warning(push/disable/pop)`），在 GCC／Clang 建置系統中更乾淨的作法是將外部函式庫的 include 路徑改用 **`-isystem`**（CMake `target_include_directories(... SYSTEM ...)`），編譯器便會自動忽略第三方標頭內的警告而不放寬自己程式碼的標準。
3. **用 C++17 標準屬性與編譯器溝通**：如果某個回呼函式的參數確實刻意不用，請標上 `[[maybe_unused]]`（或直接省略參數名稱 `int compute(const int* x, int)`）；如果某個回傳值絕不該被呼叫端忽略（如錯誤碼或工廠函式），請標上 `[[nodiscard]]`，主動把商業邏輯變成編譯器警告。
4. **原書小註記／勘誤**：
   - `Listing 12.19` 與 `Listing 12.20` 省略 `#include <iostream>`（`Listing 12.19` 亦省略 `<cstddef>`）。
   - **程式碼與編譯器輸出不同步**：`Listing 12.19` 正文第 13 行印的是正確雙冒號 `std::cout << "hello, world\n";`，但緊接其後的編譯器輸出卻顯示 `warning: label 'std' defined but not used [-Wunused-label]` 且引文為單冒號 `std:cout`。原因是作者實測的 `warning-bad.cpp` 原本有 `using namespace std;` 加上單冒號筆誤 `std:cout`，事後排版改寫成 `std::cout` 卻未重跑編譯輸出（本筆記特以 `m100-warnings-extra.cpp` 完整重現該經典標籤陷阱）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 編譯器警告（compiler warning） | 編譯器在語法仍合法但發現高度可疑、易出錯或可能導致 UB 的寫法時發出的診斷訊息 |
| 警告疲勞（alert fatigue） | 專案累積過多未處理警告，導致開發者對所有診斷訊息視而不見的現象 |
| `-Werror` / `/WX` | 編譯器選項，將所有啟用的警告升級為編譯錯誤以阻止建置通過 |
| 靜態程式碼分析（static code analysis） | 在不執行程式的前提下分析原始碼以發掘深層缺陷的工具（如 Cppcheck、clang-tidy） |
| 系統標頭路徑（`-isystem`） | 指示 GCC／Clang 將指定目錄視為系統或外部標頭，藉此抑制第三方函式庫產生的警告 |

---

## 6. 重點整理

**原書 Recommendations**
- 開啟團隊能承受的最高等級編譯器警告——開太低會漏抓致命錯誤，開太高則可能因雜訊過多引發警告疲勞（alert fatigue）。
- 在實務可行範圍內不要忽視任何錯誤與警告：bug 越早被抓出來，修復成本越低。
- 面對外部第三方函式庫或專案產生的警告，應將特定警告僅侷限於該外部程式碼關閉（例如透過包裝標頭檔局部停用），不要放寬整個專案的警告等級。
- 只要條件允許，搭配靜態程式碼分析工具（如開源的 Cppcheck 或商業工具）來發掘編譯器看不到的深層錯誤。

**筆者實務補充**
- 以「`-Wall -Wextra -Wpedantic` 起步 → 視需求補 `-Wconversion -Wshadow` → 既有專案分批清零 → CI 上鎖 `-Werror` → 測試跑 `ASan`/`UBSan`」作為標準工程防線，並善用 `-isystem` 與 `[[maybe_unused]]`／`[[nodiscard]]` 維持訊噪比。

- **See also**：
  - [Mistake 7：Failing to use nullptr](../ch02/m007-failing-to-use-nullptr.md)與 [Mistake 28：Misunderstanding NULL](../ch05/m028-misunderstanding-null.md)（`Listing 12.19` 中 `*x > NULL` 的根源）
  - [Mistake 60：Failing to initialize all instance variables](../ch08/m060-failing-to-initialize-all-instance-variables.md)（未初始化狀態的危害）
  - [Mistake 61：Misunderstanding variable shadowing](../ch09/m061-misunderstanding-variable-shadowing.md)（`-Wshadow` 專抓的同名遮蔽陷阱）
  - [Mistake 99：Floating-point to integer assignment](m099-floating-point-to-integer-assignment.md)（`-Wconversion` 專抓的隱式浮點截斷陷阱）
- **所以呢**：到這裡，我們走完了《*100 C++ Mistakes and How to Avoid Them*》全書一百個錯誤的最後一站——從 Part 1 的 Modern C++ 語意與智慧指標、Part 2 告別危險的 C 習慣、Part 3 守護類別不變式、資源 RAII、例外安全與函式設計，一路走到第 12 章的底層數值與通用陷阱。**這 100 個錯誤表面各異，背後其實指向同一條工程信念：把意圖寫進型別系統與最小介面裡，善用編譯器警告、靜態分析與 Sanitizer 在第一時間替你守門——因為 C++ 賦予你的強大力量，唯有搭配嚴謹的紀律與工具防線，才能真正化為可靠、長壽的軟體。**
