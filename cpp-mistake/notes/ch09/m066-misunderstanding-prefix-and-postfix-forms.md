# Mistake 66：誤解前置與後置遞增運算子的語意與回傳型別（Misunderstanding prefix and postfix forms）

> 原書：Ch9 §9.6（Part 3 Classic (premodern) C++ ／ 第 9 章 Class operations）｜分類：效能（performance）、正確性（correctness）｜最低標準：C++98

把前置遞增（`++cpx`）與後置遞增（`cpx++`）寫成一模一樣的實作、或隨意亂寫回傳型別，會一次踩中正確性與效能兩顆地雷：後置版本不但會回傳錯誤的「遞增後數值」，若未加 `const` 保護還會讓 `cpx++++` 這種荒謬寫法靜默通過編譯卻只加一次；同時在迴圈裡習慣寫後置 `it++` 而不是前置 `++it`，也會替每次迭代白白多付一次物件複製與解構的代價。

---

## 1. 基本概念

- **語法區分（dummy `int` parameter）**：C++ 語言規定前置遞增簽章為無參數的 `operator++()`，後置遞增則必須多放一個不使用的啞參數（dummy parameter）`int`——寫作 `operator++(int)`（不給參數命名以避免未使用參數警告）。遞減運算子 `operator--()`／`operator--(int)` 規則完全相同。
- **時間語意差異**：
  - **前置（prefix, `++x`）**：**先更新，再取值（update-then-evaluate）**——呼叫端拿到的是更新後的物件本身（參考）。
  - **後置（postfix, `x++`）**：**先取值，再更新（evaluate-then-update）**——必須先拷貝備份舊值，再更新物件本身，最後回傳舊值副本。
- **單一事實來源（basis of methods）**：不要在 `operator++()`、`operator++(int)` 與 `operator+=()` 三處重複撰寫「怎麼遞增成員」的邏輯；應讓後置呼叫前置、前置呼叫 `operator+=`（見 Mistake 46），把修改邏輯集中在同一處。
- **前置 `++x` 與後置 `x++` 完整規格對照**：

| 比較項目 | 前置遞增（`++x`） | 後置遞增（`x++`） | 錯誤寫法（Listing 9.16） | 備註 |
| --- | --- | --- | --- | --- |
| 函式簽章 | `T& operator++()` | `const T operator++(int)` | `T operator++()` / `T operator++(int)` | 啞參數 `int` 僅作重載區分，勿命名 |
| 運算語意 | 先更新再取值（回傳新值） | 先備份舊值再更新（回傳舊值） | 兩者皆回傳新值副本 | 後置絕不可回傳區域變數 `temp` 的參考 |
| 雙重遞增行為 | `++++x` 合法且對 `x` 遞增兩次 | `x++++` **編譯期報錯攔截** | 兩者皆編過但只讓 `x` 加 1 | 與內建 `int` 行為完全一致 |
| 暫時物件開銷 | **0 次複製、0 次解構** | 每次 1 次複製＋1 次解構 | 兩者皆產生無謂暫時物件 | 迴圈中永遠優先使用前置 `++x` |

> "The increment operator comes in two forms: prefix and postfix. These forms might appear to be implemented identically and have equivalent performance. This intuition is misleading, however. Their implementation is not only different, but their resultant type is different." — Ch9 §9.6 Mistake 66

---

## 2. 錯誤長什麼樣（全景）

![前置 ++cpx 與後置 cpx++：回傳型別、暫時物件與雙重遞增行為比較](figs/m066-prefix-vs-postfix.png)

- **辨識特徵（code smell）**：
  - 用自訂成員函式（如 `increment()`）取代慣用的 `operator++`，或把前置 `operator++()` 與後置 `operator++(int)` 寫成完全相同的內容。
  - 前置 `operator++()` 回傳值 `Complex`（漏了 `&`），或後置 `operator++(int)` 沒有先備份舊值就直接 `return *this;`、回傳非常數 `Complex`（允許 `cpx++++` 通過編譯）。
  - 為了省複製把後置 `operator++(int)` 誤寫成回傳區域變數 `temp` 的參考（`Complex&`）——直接踩進**懸空參考（dangling reference）UB**（見 Mistake 84）。
  - 在 `for` 迴圈更新段或獨立敘述裡習慣寫 `it++`／`counter++`（完全用不到舊值卻白白製造暫時物件）。
  - 編譯器警告：Listing 9.16 的錯誤寫法在語法上完全合法，**`g++ -Wall -Wextra` 不會發出任何警告**。
- **出事層級**：**執行期正確性（語意錯誤與靜默漏加）與執行期效能（多餘暫時物件複製／解構）**。

### 2.1 相關語言規則地圖

```text
C++98  operator++() / operator++(int)         ---- 以啞參數 int 區分前置與後置（本篇主角）
C++98  const T operator++(int)                ---- 經典慣用法：藉 const 回傳值在編譯期擋下 x++++
C++11  ref-qualifier: T operator++(int) &     ---- 現代替代方案：限制僅能對左值呼叫後置 ++，避免 const 阻礙移動
C++11  range-based for / 迭代器 ++it          ---- 泛型容器迭代器應一律偏好前置 ++it 以免無謂拷貝
```

---

## 3. 判斷與修正流程

入口：在 code review 看到類別實作遞增／遞減運算子（`++` / `--`），或看到迴圈裡對非內建型別（類別／迭代器）呼叫後置 `x++`。

```text
檢查類型：是「撰寫類別運算子」還是「呼叫端使用」？
    呼叫端使用 ->
        真的需要「遞增前的舊值」嗎？
            需要（如 arr[i++] 或 old = cpx++）-> 使用後置 x++               ## 4.3
            不需要（迴圈更新段、獨立敘述）-> 一律改用前置 ++x（零暫時物件）   ## 4.3 / 4.4
    撰寫類別運算子 ->
        1. 有沒有提供 operator+= / operator-= 作為單一實作基礎？
            沒有 -> 先實作 T& operator+=(int)，讓遞增委派給它                ## 4.2 / 4.3
        2. 前置 operator++() 是否回傳 T& 並直接 return *this += 1;？
            不是（回傳值 T 或重複寫遞增邏輯）-> 改回傳 T& 並委派給 +=        ## 4.1 / 4.3
        3. 後置 operator++(int) 是否先備份 temp(*this)、再呼叫 ++(*this)、回傳副本？
            不是 -> 改先存舊值 temp、委派給 ++(*this)，並傳值回傳（勿回傳參考）## 4.2 / 4.3
            如何擋下 cpx++++？
                C++98 經典做法 -> 回傳 const T（原書 Listing 9.17）          ## 4.3 / 4.4
                C++11+ 可移動型別 -> 改用左值限定 T operator++(int) &        ## 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：把前置與後置寫成一模一樣的傳值實作（Listing 9.16）

> "The definition in listing 9.16 implements both the prefix and the postfix versions of the operator identically, assuming their implementation is the same. The language defines the prefix version with an empty parameter list and the postfix version with the int parameter. The parameter distinguishes the form and is unused; it should not have a name." — Ch9 §9.6 Mistake 66 / Problem

原書 `Listing 9.16` 替複數類別 `Complex` 同時寫了 `increment()`、`operator++()` 與 `operator++(int)`，卻把前置與後置的函式本體與回傳型別寫成完全相同：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 9.16，補上 #include <iostream>）
#include <iostream>

class Complex {
private:
    double real;
    double imag;
public:
    Complex(double real = 0.0, double imag = 0.0) : real(real), imag(imag) {}
    void increment() { real += 1; }
    Complex operator++();
    Complex operator++(int);
    friend std::ostream& operator<<(std::ostream&, const Complex&);
};

// ⚠ 錯誤 1：前置版回傳值（副本）而非參考
Complex Complex::operator++() {
    real += 1;
    return *this;
}
// ⚠ 錯誤 2：後置版回傳遞增後的新值，且非 const 讓 cpx++++ 編譯通過
Complex Complex::operator++(int) {
    real += 1;
    return *this;
}

int main() {
    Complex cpx(2.2, -1);
    cpx++;
    cpx++++;                         // ⚠ 語法竟能通過，卻只讓 cpx 加 1！
    ++cpx;
    ++++cpx;                         // ⚠ 也因傳值回傳，只讓 cpx 加 1！
    std::cout << cpx << '\n';        // 印出 (6.2, -1)，而非預期結果
    return 0;
}
```

表面上四行遞增敘述全都通過編譯，但 `cpx` 的最終結果與使用者的預期完全對不上，一旦混在複雜邏輯中除錯會極為痛苦。

### 4.2 Analysis：四個同時爆發的設計錯誤

> "The prefix form should return a value or object (which we will discuss later) after the value is modified; the code does this. The postfix form should return a value or object (again, later) before the value is modified; the code does not do this, nor can this be done directly." — Ch9 §9.6 Mistake 66 / Analysis

原書一針見血點出 `Listing 9.16` 的四個問題：
1. **介面不符 C++ 慣例**：既提供了 `increment()` 這種非慣用方法，又沒妥善設計標準的 `operator++`，無法讓數值或迭代器型別擁有一致的使用介面。
2. **前置與後置語意混淆**：前置應回傳修改**後**的物件本身（參考），後置必須回傳修改**前**的舊值（副本）。`Listing 9.16` 兩者皆直接 `real += 1; return *this;`，讓 `cpx++` 徹底喪失後置語意。
3. **非 `const` 傳值回傳放行了靜默 bug**：因為 `operator++(int)` 回傳的是非常數 `Complex` 暫時物件，`cpx++++` 竟然合法——第一次 `++` 把 `cpx` 加 1 後回傳一份暫時副本，第二次 `++` 卻作用在**那份暫時副本**上然後立刻丟棄，`cpx` 本身根本沒再被加 1！同樣地，因為前置版也錯寫成傳值 `Complex`，連 `++++cpx` 的第二次遞增也白白改在暫時物件上。
4. **重複實作修改邏輯**：`increment()`、`operator++()`、`operator++(int)` 各自手寫 `real += 1`。日後若遞增規則改變，極易漏改其中一處導致行為分裂；所有修改知識應集中在單一的 `operator+=` 內。

### 4.3 Solution：前置回傳 `T&`、後置備份舊值回傳 `const T` 並共用 `operator+=`（Listing 9.17）

> "The postfix version cannot return a reference to itself but must return a copy of the object’s previous value. Therefore, it must return a value, not a reference. To prevent the double increment problem, making the returned value const prohibits its modification—as the following listing shows, this reads much better, too." — Ch9 §9.6 Mistake 66 / Solution

修正後的關鍵設計如下（綜合原書 `Listing 9.17` 與文末 Recommendations）：

```cpp
// 正確寫法（依原書 Listing 9.17 修正 Return 拼字，並依 Recommendations 讓後置呼叫前置）
class Complex {
private:
    double real;
    double imag;
public:
    Complex(double real = 0.0, double imag = 0.0) : real(real), imag(imag) {}
    Complex& operator++();
    const Complex operator++(int);
    Complex& operator+=(int);
    friend std::ostream& operator<<(std::ostream&, const Complex&);
};

// 前置：以 operator+= 實作，直接修改 *this 並回傳參考（零複製）
Complex& Complex::operator++() {
    return *this += 1;
}

// 後置：先拷貝舊值，再委派給前置 ++(*this)，最後傳值回傳 const 舊值副本
const Complex Complex::operator++(int) {
    Complex temp(*this);
    ++(*this);
    return temp;
}

// 單一事實來源：所有「加上整數」的修改邏輯集中於此
Complex& Complex::operator+=(int n) {
    real += n;
    return *this;
}
```

這樣的設計同時解決所有問題：
- **語意完全對齊內建 `int`**：`++cpx` 先改再回傳自身參考（`++++cpx` 兩次都作用於 `cpx`）；`cpx++` 先保存舊值再遞增，回傳 `const Complex` 讓 `cpx++++` 在**編譯期直接報錯**。
- **絕不回傳區域變數 `temp` 的參考**：因為 `temp` 在函式離開時立刻銷毀，後置版**必須**傳值回傳（否則會製造懸空參考，見 Mistake 84）。
- **效能差距無可避免**：後置版天生命定每次呼叫都要「拷貝一份舊值 → 呼叫複製建構子 → 離開作用域呼叫解構子」，即使呼叫端根本沒用到那個回傳值。因此原書強調：**在迴圈主體或更新區段（以及一切不需要舊值的地方），永遠優先寫前置 `++x`**。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch09/code/m066-inc-wrong.cpp`](code/m066-inc-wrong.cpp) 與 [`notes/ch09/code/m066-inc-fixed.cpp`](code/m066-inc-fixed.cpp)）。

**1. 錯誤版（Listing 9.16）：`cpx++` 錯回新值，且 `cpx++++` 與 `++++cpx` 竟都只加 1**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m066-inc-wrong.cpp -o /tmp/m066-bad && /tmp/m066-bad
初始 cpx = (2.2, -1)
cpx++ 回傳 = (3.2, -1)，cpx = (3.2, -1)
cpx++++ 後 cpx = (4.2, -1)（原以為會加 2）
++cpx 後 cpx = (5.2, -1)
++++cpx 後 cpx = (6.2, -1)（原以為會加 2，實際只加 1）
```

**2. 正確版（Listing 9.17 修正）：語意正確，且實測 5 次迴圈中前置 0 複製 vs 後置 5 複製 5 解構**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m066-inc-fixed.cpp -o /tmp/m066-good && /tmp/m066-good
=== 1. 語意驗證（對應原書 Listing 9.17）===
cpx++ 回傳舊值 = (2.2, -1)，目前 cpx = (3.2, -1)
++cpx 與 ++++cpx 後 cpx = (6.2, -1)

=== 2. 效能比較：迴圈 5 次的前置 vs 後置暫時物件開銷 ===
前置 ++counter（5 次）：copyCtor=0, dtor=0
後置 counter++（5 次）：copyCtor=5, dtor=5
```

**3. 取消註解 `cpx++++` 的編譯結果：編譯器成功在編譯期攔截**

```text
error: passing ‘const Complex’ as ‘this’ argument discards qualifiers [-fpermissive]
note:   in call to ‘const Complex Complex::operator++(int)’
```

### 4.5 筆者補充：C++11 左值限定（ref-qualifier）替代 `const` 回傳與原書勘誤

*(筆者補充)* 以下三點是銜接現代 C++ 實務與閱讀原書時必須注意的細節：

1. **C++11+ 的 `const` 回傳值權衡與 `&` 左值限定（ref-qualifier）**：原書回傳 `const Complex` 是 *More Effective C++*（Item 6）流傳的經典 C++98 做法，能有效擋下 `cpx++++`。不過在 C++11 引入移動語意（move semantics）後，若某個大型可移動類別回傳 `const T`（例如 `auto old = bigObj++;`），`const` 會讓編譯器無法呼叫移動建構子、被迫退回昂貴的深複製（`clang-tidy` 甚至有 `readability-const-return-type` 規則會對此發出提醒）。現代 C++11+ 的更優雅寫法是**不加 `const` 回傳型別，改在運算子尾端加上左值限定符 `&`**：
   ```cpp
   Complex operator++(int) &;  // 僅允許對左值呼叫，對暫時右值 cpx++++ 一樣在編譯期報錯，且不阻礙 move！
   ```
   對僅含兩個 `double` 的 `Complex` 而言兩者無效能差異；對管理資源的大型類別，使用 `&` ref-qualifier 能兩全其美。
2. **為什麼內建型別 `int` 的 `i++` 不受影響，但泛型程式碼還是該寫 `++it`？**：對內建 `int`，編譯器最佳化後 `i++` 與 `++i` 產生的機器碼完全相同；但只要進入樣板（template）或容器迭代器（例如 `std::list::iterator`、`std::map::iterator` 或自訂重型迭代器），後置 `it++` 就可能產生真實的暫時物件拷貝與解構。養成一律寫 `++i`／`++it` 的肌肉記憶，既無副作用又讓泛型程式碼天然高效。
3. **原書小註記／勘誤**：
   - `Listing 9.16` 與 `Listing 9.17` 皆省略了 `#include <iostream>`。
   - **`Listing 9.17` 有無法編譯的拼字錯誤**：`Complex& Complex::operator++()` 內將關鍵字 `return` 誤打成大寫 `Return *this += 1;`（C++ 區分大小寫，直接編譯會報錯）。
   - **Listing 9.17 與 Recommendations 略有出入**：文末 Recommendations 明確建議「用前置實作後置、用 `operator+=` 實作前置」，但 `Listing 9.17` 的 `operator++(int)` 實際寫的是 `*this += 1;` 而非 `++(*this);`。此外，`Listing 9.16` 的 callout ❶ 與 ❷ 寫道 `"returns the object itself"`，實際程式碼回傳型別是 `Complex`（傳值副本）而非 `Complex&`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 前置遞增／遞減（prefix increment/decrement） | 寫在運算元前的 `++x`／`--x`，採「先更新再取值」語意，回傳更新後的自身參考 `T&` |
| 後置遞增／遞減（postfix increment/decrement） | 寫在運算元後的 `x++`／`x--`，採「先取值再更新」語意，必先備份舊值並傳值回傳 |
| 啞參數（dummy parameter） | 後置 `operator++(int)` 中僅用來讓編譯器區分重載、實際不使用的匿名 `int` 參數 |
| 單一事實來源（basis of methods） | 將核心修改邏輯集中於最通用的運算子（如 `operator+=`），其餘衍生運算子委派呼叫，避免邏輯重複與漂移 |
| 左值限定符（lvalue ref-qualifier, `&`） | C++11 語法，標在成員函式尾端限制該函式只能由左值物件呼叫，可於編譯期禁止對暫時右值操作（如 `x++++`） |

---

## 6. 重點整理

**原書 Recommendations**
- 用前置遞增（與遞減）來實作後置遞增（與遞減），再用 `operator+=`（與 `operator-=`）來實作前置遞增（與遞減），把修改數值的邏輯集中在單一位置。
- 凡是可以的情況——特別是在迴圈主體與迴圈更新區段中——一律使用前置形式（`++x`），藉此將物件的複製次數降到最低。

**筆者實務補充**
- 簽章口訣：**前置回傳 `T&`（零複製），後置傳值回傳舊值副本（絕不回傳區域變數參考）**；在 C++98 可回傳 `const T` 擋下 `x++++`，在 C++11+ 對可移動的大型類別則可改用 `T operator++(int) &` 兼顧防呆與移動語意。

- **See also**：
  - [Mistake 46：Not establishing a basis for methods](../ch07/m046-not-establishing-a-basis-for-methods.md)（以最小核心方法集為基礎建構其餘運算子，避免知識重複）
  - [Mistake 84：Returning pointers or references to local objects](../ch11/m084-returning-pointers-or-references-to-local-objects.md)（為何後置遞增絕對不能回傳區域變數 `temp` 的參考）
  - [Mistake 64：Not returning a reference from copy assignment operators](m064-not-returning-a-reference-from-copy-assignment.md)（指派與複合指派運算子為何回傳 `T&`）
- **所以呢**：把前置與後置遞增的回傳型別、語意與效能都校準回內建型別的直覺後，下一篇 Mistake 67 要把焦點轉向另一種容易讓編譯器「默默幫倒忙」的類別運算子——**隱含型別轉換運算子（implicit conversion operator）會如何引發意想不到的誤轉換與二義性？**
