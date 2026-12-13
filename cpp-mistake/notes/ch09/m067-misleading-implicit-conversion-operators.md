# Mistake 67：令人誤解的隱式轉換運算子（Misleading implicit conversion operators）

> 原書：Ch9 §9.7（Part 3 Classic (premodern) C++ ／ 第 9 章 Class operations）｜分類：可讀性（readability）為主、正確性（correctness）次之｜最低標準：C++98（補充 C++11 `explicit operator T()`）

替類別定義未加限制的轉換運算子（conversion operator，如 `operator double()`）後，只要某處漏寫對應運算子或型別不符，編譯器不會報錯，而是悄悄把物件轉成目標型別繼續編譯。程式碼表面看起來像在做有理數輸出或整數比對，背後卻默默退化成浮點數近似值，不只誤導閱讀者，更會掩蓋漏實作介面與浮點精度誤差的缺陷。

---

## 1. 基本概念

- **使用者自訂轉換（user-defined conversion）**：C++ 允許透過兩種機制在自訂類別與其他型別之間執行轉換——**轉換運算子（conversion operator / conversion function）**負責「從本類別轉出成其他型別」（例如 `Rational` → `double`，本篇主角），而**轉換建構子（conversion constructor）**負責「從其他型別轉入成本類別」（例如 `double` → `Complex`，見 Mistake 68）。
- **轉換運算子語法**：在類別內以 `operator TargetType() const` 宣告，沒有回傳型別標記（回傳型別已由 `TargetType` 決定）且不可帶參數。若未加上 `explicit`（C++11 起提供），編譯器在多載解析（overload resolution）找不到精確匹配時，會自動將它納入隱式轉換候選路徑。
- **四種將自訂類別轉成目標型別的設計比較** *(筆者補充：整理 C++98 與 C++11 實務選擇)*：

| 設計方式 | 語法範例 | 會被編譯器隱式觸發嗎？ | 適合情境 |
| --- | --- | --- | --- |
| 隱式轉換運算子（本篇主角） | `operator double() const` | **會**（`r == 3`、`cout << r` 都會偷偷觸發） | 極少數幾乎與目標型別完全等價的包裝型別 |
| 具名顯式轉換函式（原書解法） | `double toDouble() const` | 不會（必須顯式呼叫 `r.toDouble()`） | C++98 起通用；轉型有精度損失或語意變化（如 `Rational` → `double`） |
| C++11 顯式轉換運算子 | `explicit operator double() const` | 不會（僅允許 `static_cast<double>(r)`） | 希望配合 `static_cast` 或泛型程式碼，又想杜絕靜默轉換 |
| C++11 語境布林轉換 | `explicit operator bool() const` | 僅於 `if (obj)`／`while (obj)` 等布林語境自動觸發 | 智慧指標（`unique_ptr`）、串流（`ifstream`）檢查有效狀態 |

> "C++ provides a complicated set of rules for converting one data type to another when a function call does not receive parameters of the expected type(s). Two forms of implicit conversion are used, depending on whether a conversion function and a conversion constructor are defined. This mistake focuses on the conversion function." — Ch9 §9.7 Mistake 67

---

## 2. 錯誤長什麼樣（全景）

![隱式轉換運算子與具名顯式轉換路徑比較](figs/m067-implicit-conv-paths.png)

- **辨識特徵（code smell）**：
  - 類別宣告了無 `explicit` 的 `operator double()`、`operator int()`、`operator const char*()` 或 `operator bool()`（在 C++98 中尤其危險，連 `obj + 1` 或 `obj1 == obj2` 都可能把 `bool` 提升成 `int` 繼續算）。
  - 呼叫端寫出 `if (r1 == 3)`、`double x = r1;` 或 `std::cout << r1`，但該類別根本沒有定義對應的 `operator==` 或 `operator<<`，程式卻「神奇地」能通過編譯。
  - **編譯器警告**：即便開啟 `-Wall -Wextra`，合乎語法的隱式轉換運算子通常**不會產生任何編譯器警告**，使這個陷阱極難靠工具自動揪出。
- **出事層級**：**維護期（可讀性誤導）與執行期（邏輯錯誤）**——編譯期安靜放行，執行時對剛好整除的測資（如 `3/1 == 3`）表現正常，直到出現無法精確表示的小數（如 `1/3`）或遺漏 `operator<<` 才暴露錯誤結果。

### 2.1 相關語言規則地圖

```text
C++98  operator T()                           ---- 隱式轉換運算子，無 explicit 可修飾（本篇核心）
C++98  overload resolution & usual arithmetic ---- 找不到 operator== 時，同時把 Rational 與 int 轉成 double
C++11  explicit operator T()                  ---- 允許顯式 static_cast<T>，同時徹底封鎖靜默隱式轉換
C++11  contextual conversion to bool          ---- explicit operator bool() 可安全用於 if (obj) 而不參與算術
```

---

## 3. 判斷與修正流程

入口：在設計類別或 code review 時，看到類別需要將自身轉換成另一種型別（例如 `Rational` 轉 `double`、`MyString` 轉 `const char*`）。

```text
類別是否需要提供轉成目標型別 T 的能力？
    不需要 -> 不要寫任何轉換函式或轉換運算子
    需要 -> 這次轉換是否會損失精度、改變語意，或可能讓呼叫端誤判型別？
        是（絕大多數情況，例如 Rational -> double）->
            是否只需要明確呼叫、追求最高可讀性？
                是 -> 改寫為具名成員函式（如 double toDouble() const）      ## 4.1 / 4.2 / 4.3
                否（需支援 static_cast<T> 或 if (obj) 語境，C++11+）->
                    使用 explicit operator T() const（詳見實測與補充）      ## 4.4 / 4.5
        否（幾乎完全等價的輕量代理／包裝型別，且對讀者顯而易見）->
            才謹慎考慮隱式 operator T() const，並務必補齊 const 與測試       ## 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：有理數類別定義了隱式 `operator double()`（Listing 9.18）

> "A conversion operator is defined using the operator keyword, followed by the type the data is being converted to, followed by parentheses. For example, a Rational class in listing 9.18 might return a double value representing the approximation of the rational number. A double() operator is a Rational class member that converts the Rational value to its approximate double." — Ch9 §9.7 Mistake 67 / Problem

原書 `Listing 9.18` 實作了一個有理數類別 `Rational`，為了方便取得浮點近似值而定義了 `operator double()`，同時提供了 `friend operator<<`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 9.18，補上 #include <iostream> 以便編譯）
#include <iostream>

class Rational {
private:
    int num;
    int den;
public:
    Rational(int num, int den = 1) : num(num), den(den) {}
    // ⚠ 隱式轉換運算子：編譯器可在任何接受 double 的場合靜默呼叫它
    operator double() { return (double)num/den; }
    friend std::ostream& operator<<(std::ostream&, const Rational&);
};

std::ostream& operator<<(std::ostream& out, const Rational& r) {
    out << r.num << '/' << r.den;
    return out;
}

int main() {
    Rational r1(3);
    // 顯式轉型本身還算清楚，但若漏寫 operator<<，第一個 r1 也會偷偷走 operator double()
    std::cout << r1 << ' ' << (double)r1 << '\n';
    // ⚠ 看似比較 Rational 與整數 3，實則兩邊都被轉成 double 比較
    if (r1 == 3)
        std::cout << "equal\n";
    else
        std::cout << "not equal\n";
    return 0;
}
```

這段程式碼在原書環境下會印出 `3/1 3` 與 `equal`，表面看似一切正常，但其實已經埋下兩顆隱形地雷。

### 4.2 Analysis：為什麼隱式轉換運算子會誤導讀者與埋下 bug

> "Since there is no operator== defined in this Rational class, the object is not being compared to an integer value. Again, the compiler discovers that it cannot do what the code explicitly says, so it tries several possibilities for an implicit conversion. It finds that the Rational object can be converted to a double value and that the integer value can also be converted to a double value; hence, it can make a meaningful comparison." — Ch9 §9.7 Mistake 67 / Problem

原書指出 `Listing 9.18` 的隱式 `operator double()` 至少造成兩個嚴重問題：

1. **掩蓋缺失的輸出運算子（`operator<<`）**：`Listing 9.18` 之所以能印出 `3/1`，全靠已經定義了 `friend operator<<`。萬一開發者漏寫（或因命名空間／簽章錯誤沒匹配到）`operator<<`，編譯器不會報錯，而是發現 `std::ostream` 支援 `double`，於是靜默呼叫 `operator double()`，把 `r1` 與 `(double)r1` 都印成浮點數，完全看不出少了一個介面。
2. **誤導性的比較語意與浮點精度陷阱**：`if (r1 == 3)` 讓讀者直覺以為正在做精確的整數／有理數比較；實際上 `Rational` 根本沒定義 `operator==`，編譯器為了讓式子成立，只好把 `r1` 轉成 `double`、把 `3` 也轉成 `double`，再執行內建的 `double == double`。`3/1` 因為沒有小數部分而碰巧相等；一旦換成 `Rational r(1, 3)` 拿去跟 `0.333` 比對，`1.0 / 3` 的二進位浮點近似值與 `0.333` 並不相等，比較就會失敗。浮點數本身是近似值，不該直接用 `==` 比對，而應使用 delta-epsilon 容差法（參見 [Mistake 98](../ch12/m098-wrongly-comparing-floating-point-values.md)）。

### 4.3 Solution：改用具名顯式轉換函式 `toDouble()`（Listing 9.19）

> "If a conversion function is needed, it is better to use a function than an operator. The function will not be considered when the compiler implicitly tries to convert values from one type to another. In cases where it cannot do a conversion, the compiler will choke on an error, thus alerting the developer that insufficient functions exist." — Ch9 §9.7 Mistake 67 / Solution

原書的解法相當乾淨：**移除 `operator double()`，改提供具名成員函式 `toDouble()`**。具名函式絕不會參與編譯器的隱式轉換搜尋：

```cpp
// 正確寫法（節錄自原書 Listing 9.19，補上 #include <iostream> 並補齊 const 與 static_cast）
#include <iostream>

class Rational {
private:
    int num;
    int den;
public:
    Rational(int num, int den = 1) : num(num), den(den) {}
    // 改用具名函式，讓轉成浮點近似值的動作在呼叫端一清二楚
    double toDouble() const { return static_cast<double>(num) / den; }
    friend std::ostream& operator<<(std::ostream&, const Rational&);
};

std::ostream& operator<<(std::ostream& out, const Rational& r) {
    out << r.num << '/' << r.den;
    return out;
}

int main() {
    Rational r1(3);
    std::cout << r1 << ' ' << r1.toDouble() << '\n';
    // 呼叫端必須明確寫出 toDouble()，任何閱讀者都能立刻察覺這是浮點數比較
    if (r1.toDouble() == 3)
        std::cout << "equal\n";
    else
        std::cout << "not equal\n";
    return 0;
}
```

拿掉隱式轉換運算子後，原本「漏寫 `operator<<`」或「未定義 `operator==` 卻直接寫 `r1 == 3`」的狀況都會立刻在**編譯期報錯**，迫使開發者補上正確的有理數比較運算子，或在確實需要浮點近似值時顯式呼叫 `toDouble()`（並搭配誤差容忍比較）。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch09/code/m067-implicit-conv-op.cpp`](code/m067-implicit-conv-op.cpp) 與 [`notes/ch09/code/m067-explicit-conv-fn.cpp`](code/m067-explicit-conv-fn.cpp)）。

**1. 錯誤版（`operator double()`）：0 編譯警告，但 `1/3 == 0.333` 失敗且漏寫 `operator<<` 時靜默印出 `1.5`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m067-implicit-conv-op.cpp -o /tmp/m067-bad && /tmp/m067-bad
=== 1. 原書 Listing 9.18（有 operator<<，但 r1 == 3 暗中走 double 比較）===
3/1 3
equal
=== 2. 帶小數的有理數：1/3 轉 double 後比較失敗 ===
1/3 -> double = 0.333333
r2 == 0.333: not equal (浮點近似誤差)
=== 3. 若漏寫 operator<<：輸出靜默退化成 double ===
1.5 1.5
```

**2. 修正版（`toDouble() const` ＋ C++11 `explicit operator double() const`）：編譯期以 `static_assert` 驗證封鎖隱式轉換**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m067-explicit-conv-fn.cpp -o /tmp/m067-good && /tmp/m067-good
=== 1. 原書 Listing 9.19：具名函式 toDouble() ===
3/1 3
equal
=== 2. 浮點數比較應使用 delta-epsilon（參見 Mistake 98）===
1/3 is within 0.001 of 0.333
=== 3. C++11 explicit operator double() ===
3/2 1.5
```

### 4.5 筆者補充：C++11 `explicit` 轉換運算子與原書勘誤

*(筆者補充)* 以下三點是原書（位於 Part 3 Classic C++）未展開或有小瑕疵之處：

1. **C++11 起提供 `explicit operator T() const`**：在 C++98 時代，`explicit` 只能用在建構子，因此原書推薦用具名函式 `toDouble()` 取代轉換運算子。到了 C++11，標準允許在轉換運算子前加上 `explicit`（如 `explicit operator double() const`），如此一來 `double d = r;`、`r == 3`、`std::cout << r` 全都會在編譯期被擋下，但仍支援 `static_cast<double>(r)`。標準庫最著名的案例是 `std::unique_ptr` 與 `std::basic_ios` 的 `explicit operator bool() const`——它允許 `if (ptr)`（布林語境轉換），卻禁止 `ptr + 1` 或 `int x = ptr;`。即便如此，對會改變表現形式的數值轉換（如 `Rational` → `double`、`std::string` → `c_str()`），具名函式 `toDouble()` 在可讀性上仍往往優於轉換運算子。
2. **本例其他順手可改進的細節**：原書 `Listing 9.18` 的 `operator double()` 與 `Listing 9.19` 的 `toDouble()` 都漏了 `const` 修飾（參見 [Mistake 70](m070-failing-to-mark-nonmutating-methods-constant.md)），導致 `const Rational` 無法呼叫；轉型寫法 `(double)num/den` 也用了 C 風格強制轉型（參見 [Mistake 31](../ch05/m031-using-c-style-casts.md)），建議改為 `static_cast<double>(num) / den`。此外，`Rational(int num, int den = 1)` 本身也是一個單參數隱式轉換建構子，且未檢查 `den == 0` 類別不變式。
3. **原書勘誤註記**：
   - `Listing 9.18` 與 `Listing 9.19` 省略了 `#include <iostream>`（本機範例已補齊）。
   - `Problem` 段落尚未引入 `toDouble()`（該函式在 `Solution` 的 `Listing 9.19` 才出現），便已寫出範例片段 `if (r.toDouble() == 0.333)`。
   - **重要交叉引用勘誤**：文末 *See also* 寫道 `"See Mistake 99 for a discussion of why this is a poor choice."`，但對應「浮點數比較應使用 delta-epsilon 法」的是 **[Mistake 98：Wrongly comparing floating-point values](../ch12/m098-wrongly-comparing-floating-point-values.md)**；[Mistake 99](../ch12/m099-floating-point-to-integer-assignment.md) 講的是「浮點數指派給整數」。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 轉換運算子（conversion operator / conversion function） | 宣告為 `operator T()` 的成員函式，負責將類別物件轉換成目標型別 `T` |
| 隱式轉換（implicit conversion） | 編譯器在未由程式設計師明確要求下，自動插入的型別轉換步驟 |
| 顯式轉換（explicit conversion） | 由程式設計師明確呼叫（如具名函式 `toDouble()` 或 `static_cast<T>`）的型別轉換 |
| 多載解析（overload resolution） | 編譯器從眾多同名函式或運算子候選中，結合參數型別與轉換規則挑出最佳匹配版本的過程 |
| 語境布林轉換（contextual conversion to `bool`） | C++11 規則：`explicit operator bool()` 在 `if`、`while`、`&&`、`||`、`!` 等條件語境中可自動啟用，但不參與一般隱式轉型 |
| delta-epsilon 比較法（delta-epsilon comparison） | 以 `std::abs(a - b) < eps` 檢查兩浮點數是否足夠接近，避免直接用 `==` 受二進位近似誤差影響 |

---

## 6. 重點整理

**原書 Recommendations**
- 盡量減少使用隱式型別轉換運算子，除非它的轉換行為對所有讀者都顯而易見——而這在實務上極為罕見。
- 改寫成明確的具名轉換函式（如 `toDouble()`），既能大幅提升程式碼可讀性，也能避免編譯器靜默轉換與讀者的錯誤假設。

**筆者實務補充**
- 在 C++11 以上若確實需要轉換運算子（特別是 `operator bool()`），一律加上 `explicit` 與 `const`，絕不留未修飾的隱式轉換入口；並記得浮點數比較不要用 `==`。

- **See also**：
  - [Mistake 68：Overusing implicit conversion constructors](m068-overusing-implicit-conversion-constructors.md)（另一種隱式轉換機制：轉換建構子帶來的效能陷阱）
  - [Mistake 70：Failing to mark nonmutating methods constant](m070-failing-to-mark-nonmutating-methods-constant.md)（非修改函式如 `toDouble()` 應標記 `const`）
  - [Mistake 98：Wrongly comparing floating-point values](../ch12/m098-wrongly-comparing-floating-point-values.md)（浮點數比較的 delta-epsilon 做法；註：原書 *See also* 此處誤植為 [Mistake 99](../ch12/m099-floating-point-to-integer-assignment.md)）
- **所以呢**：本篇看的是「從類別轉出去」的隱式轉換運算子如何傷害可讀性與正確性；下一篇 Mistake 68 要看的是反方向——**「從別的型別轉進來」的隱式轉換建構子，會在混型運算裡悄悄製造多少額外暫時物件？**
