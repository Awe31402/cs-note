# Mistake 2：還在用空的例外規格 `throw()`（Using empty exception specifications）

> 原書：Ch2 §2.2（Part 1 Modern C++ ／ 第 2 章 Better modern C++: Classes and types）｜分類：有效性、效能、可讀性｜最低標準：C++11

舊程式用 `throw()` 告訴編譯器「這個函式不會丟例外」，好讓它省掉例外處理的成本。這套「例外規格」在 C++11 被宣告淘汰、C++17／C++20 被拿掉，只剩「不丟例外」這個點子以 `noexcept` 的形式活下來。還寫 `throw()` 的程式碼，等於用一個已經被移除的語法，在新標準下隨時可能編不過。

---

## 1. 基本概念

> "The noexcept operator was introduced to mean the same as an empty throw, allowing the compiler to perform optimizations to remove run-time exception checking." — Ch2 §2.2 Mistake 2 / Problem

`noexcept` 其實有兩種用法，原書這裡統稱 "operator"，要分清楚 *(筆者補充)*：

| 寫法 | 身分 | 意思 | 標準 |
| --- | --- | --- | --- |
| `void f() throw();` | 空的例外規格（舊） | 不丟例外 | C++98；C++11 淘汰；C++20 移除 |
| `void f() throw(int);` | 動態例外規格（舊） | 只會丟 `int` | C++98；C++11 淘汰；**C++17 移除** |
| `void f() noexcept;` | `noexcept` **規格**（specifier） | 不丟例外，等於 `noexcept(true)` | C++11 |
| `void f() noexcept(expr);` | 有條件的規格 | `expr` 為真才保證不丟 | C++11 |
| `noexcept(expr)`（當運算式用） | `noexcept` **運算子**（operator） | 編譯期回答「`expr` 會不會丟例外」，結果是 `bool` | C++11 |

> "if a noexcept marked function happens to lie and throw an exception, the infamous terminate function is called, which immediately terminates the program, and no stack unwinding (no destructor calls!) will be performed." — Ch2 §2.2 Mistake 2 / Analysis

---

## 2. 錯誤長什麼樣（全景）

![例外從函式裡丟出來時：一般函式 vs noexcept 函式](figs/m002-noexcept-paths.png)

`throw()` 和 `noexcept` 都是對編譯器的**承諾**。編譯器相信你，就能省掉例外處理的準備工作。但如果你說謊（標了卻丟），程式不會「好好處理例外」，而是走右邊那條路：直接 `std::terminate()`。

**怎麼認出來**：

| 特徵 | 例子 | 處理 |
| --- | --- | --- |
| 函式後面接 `throw()` | `double area() const throw()` | 換成 `noexcept` |
| 函式後面接 `throw(型別)` | `void f() throw(std::bad_alloc)` | C++17 起編不過，直接刪（見 Mistake 80） |
| 標 `noexcept` 的函式裡有 `throw` | `void f() noexcept { throw …; }` | GCC 會警告 `-Wterminate` |
| 標 `noexcept` 卻呼叫可能丟例外的函式 | `noexcept` 裡面 `new`、`vector::at` | 編譯器**不會**警告，要自己確認 |

### 2.1 相關語言規則地圖

```text
C++98  throw() / throw(T…)          ---- 例外規格，違反時呼叫 std::unexpected
C++11  noexcept / noexcept(expr)    ---- 取代空的 throw()；throw(T…) 被淘汰
C++11  noexcept 運算子              ---- std::vector 靠它決定擴容要 move 還是 copy（Mistake 1）
C++17  throw(T…) 移除；throw() 變成 noexcept(true) 的別名；noexcept 成為函式型別的一部分
C++20  throw() 也移除（P0619R4）
```

---

## 3. 判斷與修正流程

入口：在舊程式碼看到函式後面接著 `throw(…)`

```text
看到 throw(…) 例外規格 ->
    括號裡是空的嗎？
        是 throw() -> 換成 noexcept                                   ## 4.3
            函式真的不會丟嗎？（重點關注）                              ## 4.2
                會（呼叫了可能丟的東西）-> 不要標 noexcept，或在裡面 catch 掉
                不會 -> 保留 noexcept
        是 throw(T…) -> 直接刪掉（C++17 起是編譯錯誤）               ## 4.4、Mistake 80
    順手：單一參數建構子要不要 explicit？                               ## 4.3、Mistake 68
```

---

## 4. 詳細分析

### 4.1 Problem：用 `throw()` 換效能（Listing 2.3）

> "Many functions do not throw any exceptions; therefore, they should not be penalized with checks to handle any potential exceptions at run time. Exception specifications had one case where a throw() was specified, meaning the function would throw nothing." — Ch2 §2.2 Mistake 2 / Problem

⚠ 舊寫法（原書 Listing 2.3，原書沒寫 `#include <iostream>`）：

```cpp
// notes/ch02/code/m002-throw-spec.cpp（節錄）
const double pi = 3.1415927;
struct Circle {
    double radius;
    Circle(double r) : radius(r) {}
    // 空的例外規格：承諾不丟例外，希望編譯器省掉例外處理
    double perimeter() const throw() { return 2 * pi * radius; }
    double area() const throw() { return pi * radius * radius; }
};
```

想法沒錯：算周長、面積不可能丟例外，讓編譯器知道就好。問題是**語法**已經被淘汰。原書引用的 P0003R5 說明了整套例外規格為什麼失敗：非空的 `throw(T…)` 要在執行期檢查、違反時呼叫 `std::unexpected`，又慢又難用；只有「空的」那一種真的有價值。

### 4.2 Analysis：`noexcept` 是承諾，說謊會直接結束程式

> "The developer must tell the truth because the compiler will punish undefined (unexpected exceptions) behavior." — Ch2 §2.2 Mistake 2 / Analysis

用一個「說謊」的函式實測，對照一個老實丟例外的函式：

```cpp
// notes/ch02/code/m002-noexcept-lie.cpp（節錄）
struct Guard {
    const char* name;
    ~Guard() { std::printf("  ~Guard(%s) 解構子有跑\n", name); }
};

// 說好不丟……
void liar() noexcept {
    Guard g{"liar 裡面"};
    // ……結果丟了
    throw std::runtime_error("騙你的");
}

void honest() {
    Guard g{"honest 裡面"};
    throw std::runtime_error("老實丟");
}
```

```text
$ g++ -std=c++20 -Wall -Wextra m002-noexcept-lie.cpp -o l      # g++ 11.4
m002-noexcept-lie.cpp:12:5: warning: ‘throw’ will always call ‘terminate’ [-Wterminate]
$ ./l            # 呼叫 honest()
  ~Guard(honest 裡面) 解構子有跑
  catch 到：老實丟
  main 正常結束
  ~Guard(main) 解構子有跑
$ ./l x          # 呼叫 liar()
terminate called after throwing an instance of 'std::runtime_error'
  what():  騙你的
Aborted (core dumped)          ← exit code 134；兩個 ~Guard 都沒印
```

老實的版本：例外一路往外傳，經過的區域物件都被解構，最後被 `catch` 接住。說謊的版本：`try/catch` 根本接不到，程式直接 abort，**連 `main` 裡的 `Guard` 都沒解構**。如果那是一個要寫回磁碟的檔案、或一把鎖，就這樣丟了。

GCC 只在「`noexcept` 函式裡直接寫 `throw`」這種明顯的情況警告；如果是 `noexcept` 函式去呼叫一個會丟例外的函式，**沒有任何警告**，只能靠自己。

> 📝 **筆者註記**：標準規定「`noexcept` 違反時呼叫 `std::terminate`，**是否**先做堆疊展開由實作決定」（[except.terminate]）。原書寫「no stack unwinding will be performed」，在 GCC 上實測確實如此，但不是標準保證的行為。

### 4.3 Solution：把 `throw()` 換成 `noexcept`（Listing 2.4）

> "There is very little change necessary to properly communicate the intent of a function not to throw any exceptions; therefore, updating code should prove simple. Remember that this works only for empty exception specifications." — Ch2 §2.2 Mistake 2 / Solution

```cpp
// 原書 Listing 2.4（原書沒寫 #include <iostream>、<numbers>）
#include <numbers>   // std::numbers::pi（C++20）

struct Circle {
    double radius;
    // explicit：禁止 double 被偷偷轉成 Circle
    explicit Circle(double r) : radius(r) {}
    // 一個字的改動：throw() -> noexcept
    double perimeter() const noexcept { return 2 * std::numbers::pi * radius; }
    double area() const noexcept { return std::numbers::pi * radius * radius; }
};
```

原書順手做了兩個現代化：用 C++20 的 `std::numbers::pi` 取代自己定義的常數（見 Mistake 24），以及在單一參數建構子加上 `explicit`，避免 `Circle c = 3.0;` 這種隱式轉換（見 Mistake 68）。

> 📝 **筆者註記**：原書說 "Modern C++ has provided the explicit keyword"，其實 `explicit` 從 C++98 就有了；C++11 只是把它擴充到轉換運算子（`explicit operator bool()`）。

### 4.4 實測：`throw()` 在各標準下的待遇

> "Its intent is good but will cause warning messages in modern C++. It does not emit an error because the proposal to remove exception specifications argued that an empty throw() should be considered equivalent to a noexcept(true) specification." — Ch2 §2.2 Mistake 2 / Analysis

把 Listing 2.3 和一個 `throw(int)` 拿去各標準編譯：

| 編譯器／標準 | `throw()`（空） | `throw(int)`（動態） | `noexcept(c.area())` |
| --- | --- | --- | --- |
| g++ 11.4 `-std=c++11` | 沒有警告 | `warning: dynamic exception specifications are deprecated in C++11` | `1` |
| g++ 11.4 `-std=c++17` | 沒有警告 | **`error: ISO C++17 does not allow dynamic exception specifications`** | `1` |
| g++ 11.4 `-std=c++20` | **沒有警告**（GCC 仍接受） | error（同上） | `1` |
| clang++ 14 `-std=c++20 -Wall -Wextra` | 沒有警告 | error | `1` |
| clang++ 14 `-std=c++20 -Wdeprecated` | `warning: dynamic exception specifications are deprecated` | error | `1` |

幾個觀察：
- `noexcept(c.area())` 是 `1`：編譯器確實把 `throw()` 當成 `noexcept(true)`，跟原書說的一樣。
- 原書說 `throw()` 「會有警告」，實測只有 clang 加 `-Wdeprecated` 才有；`-Wall -Wextra` 兩家都安靜。**不要指望編譯器提醒你**，要自己搜尋 `throw()`。
- C++20 標準已經把 `throw()` 移除，GCC 11 還接受是編譯器的寬容，換個編譯器或版本就可能編不過。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 例外規格（exception specification） | 函式宣告後面的 `throw(…)`，列出可能丟的例外；已移除 |
| 動態例外規格（dynamic exception specification） | 非空的 `throw(T…)`，C++17 移除 |
| `noexcept` 規格（specifier） | 函式後面的 `noexcept`，承諾不丟例外 |
| `noexcept` 運算子（operator） | `noexcept(expr)`，編譯期問 `expr` 會不會丟例外 |
| `std::terminate` | 例外無法處理時呼叫，預設會 `abort()` 結束程式 |
| 堆疊展開（stack unwinding） | 例外往外傳時，逐層解構區域物件的過程 |
| 轉換建構子（conversion constructor） | 單一參數、沒有 `explicit` 的建構子，可被用來隱式轉型 |

---

## 6. 重點整理

**原書 Recommendations**
- 把 `throw()` 換成 `noexcept`，讓程式碼現代化。
- 標了不丟例外的函式，就要真的不丟。

**筆者實務補充**
- `noexcept` 說謊的代價不是「例外沒被處理」，而是**整個程式當場結束**，而且解構子可能都不跑。俗話：說「保證不會」的人一旦出包，沒有下一次機會。
- 編譯器幾乎不會幫你抓 `throw()`：`grep -rn 'throw()'` 比等警告可靠。
- 最值得標 `noexcept` 的是**移動建構子、移動賦值、`swap`、解構子**（解構子預設就是 `noexcept`），因為標準函式庫會查它們（見 [Mistake 1](m001-failing-to-use-move-semantics.md) 4.5）。

- **See also**：[Mistake 68](../ch09/m068-overusing-implicit-conversion-constructors.md)（轉換建構子與 `explicit`）、[Mistake 80](../ch10/m080-trusting-exception-specifications.md)（舊式例外規格的問題）。
- **所以呢**：`noexcept` 讓編譯器和標準函式庫敢做最佳化；下一篇 [Mistake 3](m003-not-using-override-on-derived-virtual-functions.md) 是另一個「把意圖寫給編譯器看」的關鍵字：`override`。
