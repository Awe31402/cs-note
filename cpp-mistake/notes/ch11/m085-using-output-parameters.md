# Mistake 85：使用輸出參數回傳多個值（Using output parameters）

> 原書：Ch11 §11.5（Part 3 Classic (premodern) C++ ／ 第 11 章 Functions and coding）｜分類：可讀性（readability）／有效性（effectiveness）｜最低標準：C++98（`std::tuple` 需 C++11、結構化繫結需 C++17）

當函式需要回傳兩個以上的計算結果時，許多從 C 語言轉過來的開發者會習慣把非 `const` 參考或指標塞進參數列充當「輸出參數（output parameter）」。這會強迫呼叫端先宣告未初始化的區域變數，且從呼叫點完全看不出哪些引數會被偷改，讓輸入與輸出混雜在一起，大幅增加閱讀與維護時的心智負擔。

---

## 1. 基本概念

- **輸出參數（output parameter）**：透過非 `const` 參考（`T&`）或非 `const` 指標（`T*`）傳入函式、由被呼叫函式負責寫入結果的參數。它把原本應該由回傳值承載的輸出，改以副作用（side effect）的形式偷偷寫回呼叫端的變數。
- **純函式（pure function）與單一資料流**：如原書 §11.1 所提倡，計算型函式應盡可能維持「輸入由參數進、結果由回傳值出」，讓呼叫端能直接將結果指派或初始化給變數（甚至宣告成 `const`），不依賴隱藏的狀態改寫。
- **回傳值最佳化（Return Value Optimization, RVO / NRVO）**：許多人擔心「回傳一個 `struct` 或 `std::tuple` 會不會多複製一次？」在 C++17 起，回傳純右值（prvalue）享有**保證的複製省略（guaranteed copy elision）**，編譯器會直接把回傳物件構造在呼叫端的記憶體位置上，實際上是 **0 次複製、0 次移動**。
- **C++ 回傳多值的五種常見寫法比較** *(筆者補充：整合原書討論與 Modern C++ 實務)*：

| 寫法 | 最低標準 | 異質型別 | 呼叫端可讀性 | 呼叫端可宣告 `const`？ | 適用時機與取捨 |
| --- | --- | --- | --- | --- | --- |
| 輸出參數（`T&` / `T*`） | C++98 | 可 | 差（看不出會被改寫，須先宣告未初始化變數） | 否（必須可寫） | 僅限效能極端熱路徑中重複利用既有大型緩衝區（如 `std::getline`） |
| `std::pair<T1, T2>` | C++98 | 可（限 2 個） | 中（`.first`/`.second` 無語意；搭 C++17 結構化繫結較佳） | 可 | 臨時回傳 2 個無須長久命名的關聯值（原書主解） |
| 具名 `struct` | C++98 | 可（任意數量） | **極佳**（欄位自帶名稱，如 `.quotient`、`.remainder`） | 可 | **實務首選**：回傳值具領域意義或會在多處重複使用時 |
| `std::tuple<Ts...>` | C++11 | 可（任意數量） | 中～佳（搭 C++17 `auto [a, b, c]` 清楚俐落） | 可 | 泛型程式設計或快速回傳 3 個以上無需另訂型別的異質值 |
| `std::array<T, N>` | C++11 | 否（僅同質） | 較差（須記住索引 `res[0]`、`res[1]` 的意義） | 可 | 僅適合元素語意完全對等的固定長度數值向量（例如 3D 座標） |

> "Occasionally, a function needs to return two or more values. An obvious approach is to create variables in the calling code that the called function will modify. Passing a pointer or using a reference parameter for each variable will work; however, the complexity introduced may obfuscate their use and cause errors in understanding." — Ch11 §11.5 Mistake 85 / Problem

---

## 2. 錯誤長什麼樣（全景）

![輸出參數與結構化回傳值資料流比較](figs/m085-outparam-vs-return.png)

- **辨識特徵（code smell）**：
  - 呼叫函式前先宣告一個未初始化的區域變數（如 `int r;`），緊接著把它傳進看似純計算的函式 `int q = divide(x, y, r);`。
  - 函式簽章同時存在有意義的回傳型別，又夾帶一個或多個非 `const` 參考／指標參數（如 `int divide(int value, int divisor, int& remainder)`）。
  - 若是指標版（`int* remainder`），函式內部還被迫多寫空指標檢查，呼叫端還得加上取址符號 `&r`。
  - **編譯器與 sanitizer**：這種寫法在語法上完全合法，`-Wall -Wextra` **不會發出任何警告**（除非該輸出參數在某條早退分支忘了被寫入，才可能觸發 `-Wmaybe-uninitialized`）；它屬於設計與介面層級的壞味道。
- **出事層級**：**維護期（maintainability）／執行期（runtime）**（閱讀者誤判變數流向、漏寫某個輸出分支導致讀到未初始化垃圾值、難以搭配 `const` 或函式串接使用）。

### 2.1 相關語言規則地圖

```text
C++98  std::pair<T1, T2> / std::make_pair ---- 原書 Solution 主角：免自訂型別回傳兩個異質值
C++98  具名 struct 聚合回傳                ---- 語意最清楚的多值回傳法（欄位自帶名稱）
C++11  std::tuple / std::tie              ---- 支援回傳三個以上異質值（詳見 Mistake 16）
C++17  結構化繫結（structured binding）    ---- auto [q, r] = divide(x, y); 一次拆解並初始化
C++17  guaranteed copy elision（RVO）     ---- 回傳 struct / pair / tuple 直接建構於呼叫端，零複製
```

---

## 3. 判斷與修正流程

入口：在 code review 看到一個函式用非 `const` 參考（`T&`）或指標（`T*`）來帶出計算結果。

```text
函式透過 T& 或 T* 參數修改呼叫端變數 ->
    這個參數是真的「就地修改（in-out）既有大型容器」（例如 sort(vec) 或熱迴圈重複使用 buffer）嗎？
        是 -> 保留非 const 參考，並在函式命名上清楚表達就地修改意圖              ## 4.5
        不是（純粹為了回傳多個計算結果，屬於純 output parameter）->
            需要回傳幾個值？
                2 個值 ->
                    欄位有明確領域語意（如 quotient/remainder）？
                        是 -> 回傳具名 struct（最推薦），或 std::pair + 結構化繫結  ## 4.3 / 4.4
                        否 -> 回傳 std::pair<T1, T2>（C++98 即可用）               ## 4.3
                3 個以上的值 ->
                    屬於領域概念或重複使用？
                        是 -> 定義具名 struct 回傳（避免呼叫端記順序）              ## 4.3 / 4.4
                        否（一次性／泛型）-> 回傳 std::tuple + C++17 結構化繫結     ## 4.4 / 4.5
    呼叫端如何接值？
        C++17 以上 -> 優先使用 const auto [q, r] = divide(x, y);                   ## 4.4
        C++17 以前 -> 用具名 struct 欄位存取，或 std::pair（.first / .second）      ## 4.1 / 4.2 / 4.3
```

---

## 4. 詳細分析

### 4.1 Problem：用參考輸出參數同時回傳商與餘數（Listing 11.7）

> "The remainder parameter is a reference variable, an alias for a value in the calling code. The function modifies the calling code’s variable, and all is well; however, a reader may not notice this usage and be confused for a (valuable amount of) time." — Ch11 §11.5 Mistake 85 / Problem

原書 `Listing 11.7` 示範一個整數除法函式：因為 C++ 函式只能有一個回傳值，開發者把「商」用 `return` 回傳，卻把「餘數」塞成非 `const` 參考參數 `int& remainder`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 11.7，補上 #include <iostream> 以便編譯）
#include <iostream>

// ⚠ 把餘數藏在非 const 參考參數裡回傳，呼叫點看不出會改寫外部變數
int divide(int value, int divisor, int& remainder) {
    remainder = value % divisor;
    return value / divisor;
}

int main() {
    int x = 42;
    int y = 4;
    // ⚠ 強迫先宣告未初始化變數 r，純靠後續函式副作用填值
    int r;
    int q = divide(x, y, r);
    std::cout << x << " divided by " << y << " is " << q
              << " with remainder " << r << '\n';
    return 0;
}
```

這段程式碼雖然會正確印出 `42 divided by 4 is 10 with remainder 2`，但任何人讀到 `int q = divide(x, y, r);` 時，都不免疑惑：「`r` 還沒初始化怎麼就傳進去了？這行是不是 bug？」必須一路點進 `divide()` 定義，才能恍然大悟原來 `r` 是輸出參數。

### 4.2 Analysis：為什麼輸出參數傷可讀性，換成指標也沒比較好

> "Generally, programmers do not expect argument values to be modified by functions; instead, they hope that the results of computations are returned in a way that can be assigned to a variable." — Ch11 §11.5 Mistake 85 / Analysis

輸出參數造成的三個核心問題如下：

1. **違反閱讀直覺**：開發者預設函式引數是「輸入」，計算結果應透過 `=` 從回傳值承接。把未初始化變數 `r` 丟進引數列，打破了「變數先有值才能讀」的閱讀心智模型。
2. **強迫延後初始化（two-phase initialization）**：變數必須先以未初始化（或塞入假值 `0`）的方式宣告，再靠函式呼叫覆寫。這讓呼叫端無法把結果宣告為 `const`，一旦函式在某個早退路徑漏填 `remainder`，呼叫端就會讀到未初始化記憶體（UB）。
3. **改成指標只是換湯不換藥**：有人主張用 `int* remainder` 加上呼叫端 `&r` 可以「提醒閱讀者它會被修改」，但如原書指出，這只是把語法弄得更雜亂（多了 `&`、`*` 與空指標防衛），並沒有解決「結果被拆成兩條路徑回傳」的本質問題。

### 4.3 Solution：改用 `std::pair`、具名 `struct` 或 `std::tuple` 統一由回傳值輸出（Listing 11.8）

> "The Standard Template Library provides a container with two typed values implemented by a class template. This std::pair allows the function to return two values that fit the expected behavior much more closely. Further, there is no need to define a structure or class to contain these values, since the Standard Template Library already does so." — Ch11 §11.5 Mistake 85 / Solution

原書 `Listing 11.8` 示範以標準函式庫的 `std::pair<int, int>` 一次回傳兩個值，讓輸入與輸出徹底分離：

```cpp
// 正確寫法（節錄自原書 Listing 11.8，補上 #include <iostream> 與 <utility>）
#include <iostream>
#include <utility>

// 輸入只進、兩個結果打包成 std::pair 統一由回傳值輸出
std::pair<int, int> divide(int value, int divisor) {
    return std::make_pair(value / divisor, value % divisor);
}

int main() {
    int x = 42;
    int y = 4;
    std::pair<int, int> res = divide(x, y);
    std::cout << x << " divided by " << y << " is " << res.first
              << " with remainder " << res.second << '\n';
    return 0;
}
```

原書同時比較了另外兩種替代方案：
- **回傳陣列**：只能存放同質型別（homogeneous types），且 `res[0]` / `res[1]` 比 `pair` 更難辨識語意，靈活性較差。
- **回傳自訂 `struct`**：可讀性最高（例如 `res.quotient` 與 `res.remainder`），代價僅是多寫幾行結構定義；在現代 C++ 實務中，只要回傳的兩個欄位同型別（例如都是 `int`、很容易搞混 `.first` 和 `.second` 誰是商誰是餘數），**具名 `struct` 其實比 `std::pair` 更不易出錯**！

若使用 **C++17**，更可以把 `std::pair`、具名 `struct` 或 `std::tuple` 搭配**結構化繫結（structured binding）**使用：

```cpp
// C++17 結構化繫結：一行同時完成呼叫、拆解與初始化
auto [q, r] = divide(x, y);
```

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch11/code/m085-outparam.cpp`](code/m085-outparam.cpp) 與 [`notes/ch11/code/m085-return-values.cpp`](code/m085-return-values.cpp)）。

**1. 輸出參數版（參考與指標）：無警告，但呼叫端被迫先宣告 `int r;`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch11/code/m085-outparam.cpp -o /tmp/m085-out && /tmp/m085-out
[ref out-param] 42 divided by 4 is 10 with remainder 2
[ptr out-param] 42 divided by 4 is 10 with remainder 2
```

**2. 結構化回傳值版（`std::pair`、具名 `struct`、`std::tuple` + 結構化繫結 + RVO 複製次數實測）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch11/code/m085-return-values.cpp -o /tmp/m085-ret && /tmp/m085-ret
[std::pair] 42 divided by 4 is 10 with remainder 2
[pair + binding] q=10, r=2
[named struct] quotient=10, remainder=2
[std::tuple + binding] ok=true, q=10, r=2
[RVO check] 42/4 -> q=10, r=2 (copies=0, moves=0)
```

即使是在完全不開最佳化的 `-O0` 下，最後一行 `RVO check` 仍印出 **`copies=0, moves=0`**，直接破除「回傳 `struct` 會多出複製成本」的迷思。

### 4.5 筆者補充：C++ Core Guidelines F.20／F.21、唯一合法例外與原書小註記

*(筆者補充)* 以下三點是現代 C++ 專案落地時最實用的補充：

1. **C++ Core Guidelines F.20／F.21 的明確共識**：
   - **F.20**：「對輸出值，優先使用回傳值而非輸出參數（For "out" output values, prefer return values to output parameters）」。
   - **F.21**：「要回傳多個輸出值時，優先回傳具名 `struct` 或 `std::tuple`」。當回傳的型別都一樣（像兩個 `int`）時，具名 `struct DivResult { int quotient; int remainder; };` 甚至比 `std::pair<int, int>` 更安全，因為呼叫端絕不會把 `quotient` 和 `remainder` 寫反。順帶一提，C++ 標準庫 `<cstdlib>` 裡的 `std::div(42, 4)` 正是回傳具名結構 `std::div_t { int quot; int rem; }`！
2. **什麼時候才該破例用輸出參數？**
   只有當物件**在熱迴圈中被反覆重用既有動態記憶體**（例如 `std::getline(stream, line)` 重複利用 `line` 既有的 heap buffer，避免每讀一行都重新 `malloc`/`free`），或是該物件**不可移動（non-movable）**時，輸出參數才有其效能正當性。一般商業邏輯與小型數值計算完全不該用輸出參數。
3. **原書小註記**：
   - 原書 `Listing 11.7` 省略了 `#include <iostream>`，`Listing 11.8` 省略了 `#include <iostream>` 與 `#include <utility>`（本機範例已補齊）。
   - `Listing 11.7` 與 `Listing 11.8` 均未檢查 `divisor == 0`（除以零的處理請參見 Mistake 91）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 輸出參數（output parameter） | 以非 `const` 參考或指標傳入、用來把計算結果寫回呼叫端變數的函式參數 |
| `std::pair<T1, T2>` | `<utility>` 提供的雙元素異質容器類別樣板（C++98 起），成員為 `.first` 與 `.second` |
| `std::tuple<Ts...>` | `<tuple>` 提供的固定長度多元素異質容器類別樣板（C++11 起），適合三個以上回傳值 |
| 結構化繫結（structured binding） | C++17 語法 `auto [a, b] = func();`，可一次將 `pair`、`tuple`、`struct` 或陣列拆解為具名變數 |
| 回傳值最佳化（RVO / NRVO） | 編譯器直接將回傳物件建構在呼叫端位址上的最佳化；C++17 對純右值回傳保證零複製（guaranteed copy elision） |
| 純函式（pure function） | 只依賴傳入參數計算、不修改外部狀態且無副作用的函式 |

---

## 6. 重點整理

**原書 Recommendations**
- 盡量減少使用輸出參數（output variables），只要可行就徹底消除，改由回傳值輸出結果。
- 善用標準函式庫（STL）既有元件（如 `std::pair`、`std::tuple`），無須重複造輪子。

**筆者實務補充**
- 在現代 C++（C++17 起）中，回傳兩個以上同型別或具業務意義的值時，優先使用**具名 `struct`** 搭配 **`auto [q, r] = ...`**；得益於保證的複製省略（RVO），不用擔心回傳物件會多出複製開銷。

- **See also**：
  - [Mistake 16：Failing to use tuples](../ch03/m016-failing-to-use-tuples.md)（現代 C++ 以 `std::tuple` 回傳兩個以上的值）
  - [Mistake 17：Not using structured binding](../ch03/m017-not-using-structured-binding.md)（C++17 結構化繫結拆解多值回傳）
  - [Mistake 63：Not coding for return value optimization](../ch09/m063-not-coding-for-return-value-optimization.md)（寫出能觸發 RVO 零複製回傳的函式）
  - [Mistake 88：Passing excessive parameters](m088-passing-excessive-parameters.md)（控制函式參數數量與可讀性）
- **所以呢**：把輸出從參數列搬回回傳值，參數列就回歸純粹的「輸入」職責了；那輸入參數本身該傳值、傳參考、還是傳指標？下一篇 [Mistake 86](m086-incorrect-use-of-parameter-types.md) 就要從**大小、用途、安全性**三個維度把參數型別一次講透。
