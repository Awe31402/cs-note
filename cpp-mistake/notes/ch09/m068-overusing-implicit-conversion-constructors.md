# Mistake 68：過度依賴隱式轉換建構子（Overusing implicit conversion constructors）

> 原書：Ch9 §9.8（Part 3 Classic (premodern) C++ ／ 第 9 章 Class operations）｜分類：效能（performance）（可讀性與有效性略受影響）｜最低標準：C++98（補充 C++11 `explicit` 與 C++17 保證複製省略）

單參數（或附預設引數）的建構子若未標記 `explicit`，編譯器就能在混型運算（如 `c1 + 3.14159`）時把 `double` 靜默轉換成暫時的類別物件再傳給運算子。這種寫法看似省程式碼，卻會在每次混型運算暗中多出額外的建構子與解構子呼叫；只要放入熱迴圈或改換成持有資源的重型物件，隱藏的暫時物件開銷就會迅速拖垮效能。

---

## 1. 基本概念

- **轉換建構子（conversion constructor）**：沒有加上 `explicit` 修飾、且能以單一引數呼叫的建構子（包含「多個參數但第 2 個以後都有預設值」，例如 `Complex(double real, double imag = 0)`）。編譯器可自動用它把來源型別（`double`）隱式轉成該類別（`Complex`）。
- **混型運算（mixed-mode computation）**：在同一個運算式或函式呼叫中混用兩種不同型別（例如 `Complex + double` 或 `double + Complex`）。若只提供同型別的 `operator+(const Complex&, const Complex&)`，編譯器會先用轉換建構子把 `double` 包成一個暫時物件（temporary object），運算完畢後立刻解構該暫時物件。
- **使用者自訂運算子規則**：C++ 規定所有多載運算子至少必須有一個參數是使用者自訂型別（類別或列舉）；因此可以多載 `(Complex, Complex)`、`(Complex, double)`、`(double, Complex)`，但**不能也不需**多載 `(double, double)`（保留內建浮點加法語意）。
- **四種處理「來源型別與類別互動」的策略比較** *(筆者補充：整理原書做法與現代 C++ `explicit` 權衡)*：

| 策略 | 類別設計方式 | 混型運算 `c1 + 3.14` 行為 | 暫時物件數 | 適用情境 |
| --- | --- | --- | --- | --- |
| 僅靠隱式轉換建構子（本篇主角） | 非 `explicit` ctor ＋ 單一 `operator+(C, C)` | 靜默建構 `Complex(3.14, 0)` 再相加 | 多 1 個 | 程式碼最少，僅適合完全不在意效能的冷路徑 |
| 隱式轉換 ＋ 混型多載（原書解法） | 非 `explicit` ctor ＋ 3 組 `operator+` | 直接匹配 `operator+(C, double)` | **0 個** | 數學數值型別（如 `Complex`、`std::complex`），兼顧方便與效能 |
| `explicit` 建構子 ＋ 混型多載 | `explicit` ctor ＋ 3 組 `operator+` | `c1 + 3.14` 可行，但 `Complex c4 = 5.8;` 編譯報錯 | **0 個** | 允許特定混型運算，但拒絕任意隱式轉型 |
| 純 `explicit` 建構子 | `explicit` ctor，不提供混型多載 | `c1 + 3.14` 直接編譯報錯 | 不適用 | 非數值／資源型別（如 `std::vector(size)`、`FileHandle(fd)`） |

> "This situation often arises when a function call or arithmetic operation is applied to two differing types. If the compiler can find a way to convert a value from one type to another that would make the call succeed, it will do so silently and (usually) helpfully. However, there likely will be a performance penalty for this conversion." — Ch9 §9.8 Mistake 68

---

## 2. 錯誤長什麼樣（全景）

![混型運算觸發隱式轉換建構子與補齊多載對照圖](figs/m068-mixed-mode-temporaries.png)

- **辨識特徵（code smell）**：
  - 類別宣告了可單引數呼叫的非 `explicit` 建構子（例如 `Complex(double real, double imag = 0)`），同時二元運算子或高頻函式卻只寫了「雙邊皆為本類別」的單一版本。
  - 在緊密迴圈（tight loop）裡反覆出現 `obj + 1.0`、`func("literal")`（將 `const char*` 反覆隱式轉成暫時 `std::string`）這類混型呼叫。
  - **編譯器警告**：隱式轉換建構子完全符合 C++ 語法，開啟 `-Wall -Wextra` **不會有任何警告**；往往得靠 profiler 或建構／解構計數插樁才會發現暫時物件暴增。
- **出事層級**：**執行期（效能損耗）**——程式邏輯完全正確，但在熱路徑或重型物件（持有堆積記憶體、緩衝區、字串）上會付出可觀的多餘建構／配置／解構成本。

### 2.1 相關語言規則地圖

```text
C++98  converting constructor                 ---- 未加 explicit 的單參（或附預設參數）建構子可隱式轉型（本篇核心）
C++98  [over.oper]/6                          ---- 多載運算子至少須含一個使用者自訂型別參數，不可重定義 double + double
C++11  explicit multi-argument constructor    ---- explicit 擴展至多參數建構子（防止 {a, b} 隱式轉換）
C++17  guaranteed copy elision                ---- return Complex(...) 直接於呼叫端目標位址就地建構，不額外複製
```

---

## 3. 判斷與修正流程

入口：在設計類別的轉換建構子或二元運算子／高頻函式，或於效能剖析看到大量短命暫時物件時。

```text
檢查類別建構子能否以單一引數呼叫（含後續參數帶預設值）？
    不能 -> 不會觸發單引數隱式轉換
    能 -> 這個類別在語意上應該允許「從其他型別靜默隱式轉型」嗎？
        不應該（例如容器大小、ID、資源控制代碼）->
            直接在建構子加上 explicit，於編譯期杜絕意外隱式轉換              ## 4.5
        應該（例如複數 Complex、有理數、字串等數值／值語意類別）->
            呼叫端是否會頻繁進行混型運算或傳參（如 c1 + 3.14、2.71 + c1）？
                幾乎不會、且非效能瓶頸 -> 維持單一運算子以減少重複程式碼       ## 4.1 / 4.2
                會，或在效能敏感路徑 ->
                    為常見混型組合補齊多載（如 (C, double) 與 (double, C)）    ## 4.3 / 4.4
                    （勿多載純內建型別組合，並只補實際會用到的組合避免膨脹）
```

---

## 4. 詳細分析

### 4.1 Problem：靠隱式轉換支撐混型加法，4 行程式觸發 6 次建構（Listing 9.20）

> "The code in listing 9.20 shows a modest Complex class, considering that someone might wish to add double values to the real portion. What is not obvious is that there is no means for this simple addition. The defined operator+ takes two Complex parameters; clearly, a double is not a Complex—silent, likely helpful constructor type conversion to the rescue!" — Ch9 §9.8 Mistake 68 / Problem

原書 `Listing 9.20` 實作了一個複數類別 `Complex`，建構子 `Complex(double real, double imag=0)` 可當作轉換建構子使用，但 `operator+` 只提供「兩個 `Complex` 相加」這一個版本：

```cpp
// ⚠ 錯誤示範（原書 Listing 9.20，效能未最佳化版）
class Complex {
private:
    double real;
    double imag;
public:
    // 第二參數帶預設值 -> 成為「從 double 到 Complex」的隱式轉換建構子
    Complex(double real, double imag = 0) : real(real), imag(imag) {}
    double getReal() const { return real; }
    double getImag() const { return imag; }
};

// 僅提供 Complex + Complex 版本
const Complex operator+(const Complex& lhs, const Complex& rhs) {
    return Complex(lhs.getReal() + rhs.getReal(), lhs.getImag() + rhs.getImag());
}

int main() {
    Complex c1(2.2);                     // 1 次建構
    // ⚠ 3.14159 先隱式建構暫時 Complex，相加後再建構 c2 -> 共 2 次建構！
    Complex c2 = c1 + 3.14159;
    // ⚠ 2.71828 先隱式建構暫時 Complex，相加後再建構 c3 -> 共 2 次建構！
    Complex c3 = 2.71828 + c1;
    // 內建 double + double 得 5.85987，再 1 次轉換建構 c4 -> 1 次建構
    Complex c4 = 2.71828 + 3.14159;
}
```

短短 4 行宣告，表面看起來只需要建構 4 個物件 `c1`～`c4`，實際卻悄悄呼叫了 **6 次建構子**（以及對應的 **6 次解構子**）。

### 4.2 Analysis：多出來的 2 次建構從何而來？

> "Objects c2 and c3 must first convert the double to a Complex object, and then perform the addition, since the operator+ takes only Complex objects. The conversion takes one constructor call; the result of the addition necessitates the second constructor call. The assignment of the returned object to the declared object does not require an additional constructor call because RVO copies the value in place." — Ch9 §9.8 Mistake 68 / Analysis

逐行拆解 4 個物件的建構次數：
- `c1(2.2)`：1 次建構（必要，無法省略）。
- `c2 = c1 + 3.14159`：因為沒有 `operator+(const Complex&, double)`，編譯器先呼叫 `Complex(3.14159, 0)` 建構一個暫時物件綁定到 `rhs`，接著 `operator+` 內部再建構回傳值（拜 RVO／C++17 保證複製省略之賜，直接建構在 `c2` 的位址上），完整運算式結束時銷毀暫時物件——合計 **2 次建構**。
- `c3 = 2.71828 + c1`：同理，先替左運算元 `2.71828` 隱式建構暫時 `Complex`，再建構 `c3`——合計 **2 次建構**。
- `c4 = 2.71828 + 3.14159`：兩邊都是 `double`，直接走內建浮點加法算出 `5.85987`，最後呼叫 1 次 `Complex(5.85987, 0)` 建構 `c4`——合計 **1 次建構**。

對只含兩個 `double` 的簡單 `Complex` 而言，最佳化編譯器或許能內聯消掉大部分開銷；但一旦換成持有動態記憶體或複雜不變式的類別（例如大整數 `BigInt`、矩陣 `Matrix`、字串 `String`），每次多出來的隱式轉換暫時物件都會實打實觸發配置與釋放。

### 4.3 Solution：為常見混型組合補齊運算子多載（Listing 9.21）

> "At the cost of writing a few more lines of code (a ding on effectiveness), the solution is to overload the operator+ with different parameter lists accepting any combination of Complex and double. The case where both parameters are of type double is not included, nor can it be. C++ ensures an overloaded operator has at least one user-defined parameter type." — Ch9 §9.8 Mistake 68 / Solution

原書 `Listing 9.21` 的做法是把三組「至少含一個 `Complex`」的合法參數組合全部補齊：`(Complex, Complex)`、`(Complex, double)`、`(double, Complex)`：

```cpp
// 正確寫法（原書 Listing 9.21：補齊混型 operator+ 多載，消除暫時物件）
class Complex {
private:
    double real;
    double imag;
public:
    Complex(double real, double imag = 0) : real(real), imag(imag) {}
    double getReal() const { return real; }
    double getImag() const { return imag; }
};

const Complex operator+(const Complex& lhs, const Complex& rhs) {
    return Complex(lhs.getReal() + rhs.getReal(), lhs.getImag() + rhs.getImag());
}
// 補上 (Complex, double)：直接加實部，不再替 rhs 建構暫時 Complex
const Complex operator+(const Complex& lhs, double rhs) {
    return Complex(lhs.getReal() + rhs, lhs.getImag());
}
// 補上 (double, Complex)：直接加實部，不再替 lhs 建構暫時 Complex
const Complex operator+(double lhs, const Complex& rhs) {
    return Complex(lhs + rhs.getReal(), rhs.getImag());
}
```

補上這兩個多載後，`c1 + 3.14159` 與 `2.71828 + c1` 都會精確匹配對應的混型版本，不再觸發轉換建構子，建構與解構次數直接降到理論最低值 **4 次**。同時要注意原書的節制原則：**只為預期會用到的組合補上多載，不要盲目為所有型別組合爆炸式撰寫多載**。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（已於建構子／解構子加上計數器與追蹤輸出；完整程式碼見 [`notes/ch09/code/m068-implicit-conv-ctor.cpp`](code/m068-implicit-conv-ctor.cpp) 與 [`notes/ch09/code/m068-overloaded-ops.cpp`](code/m068-overloaded-ops.cpp)）。

**1. 錯誤版（Listing 9.20）：實測確為 6 次建構、6 次解構（含 2 個短命暫時物件）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m068-implicit-conv-ctor.cpp -o /tmp/m068-bad && /tmp/m068-bad
1) Complex c1(2.2);
  [ctor #1] Complex(2.2, 0)
2) Complex c2 = c1 + 3.14159;  // ⚠ 3.14159 隱式轉換建構暫時物件
  [ctor #2] Complex(3.14159, 0)
  [ctor #3] Complex(5.34159, 0)
  [dtor #1] ~Complex(3.14159, 0)
3) Complex c3 = 2.71828 + c1;  // ⚠ 2.71828 隱式轉換建構暫時物件
  [ctor #4] Complex(2.71828, 0)
  [ctor #5] Complex(4.91828, 0)
  [dtor #2] ~Complex(2.71828, 0)
4) Complex c4 = 2.71828 + 3.14159;
  [ctor #6] Complex(5.85987, 0)
結果：c1=2.2, c2=5.34159, c3=4.91828, c4=5.85987
--- 離開作用域，解構具名物件 ---
  [dtor #3] ~Complex(5.85987, 0)
  [dtor #4] ~Complex(4.91828, 0)
  [dtor #5] ~Complex(5.34159, 0)
  [dtor #6] ~Complex(2.2, 0)
總計：ctor = 6, dtor = 6
```

**2. 修正版（Listing 9.21）：實測降為 4 次建構、4 次解構（0 個暫時物件）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m068-overloaded-ops.cpp -o /tmp/m068-good && /tmp/m068-good
1) Complex c1(2.2);
  [ctor #1] Complex(2.2, 0)
2) Complex c2 = c1 + 3.14159;  // 直接呼叫 operator+(const Complex&, double)
  [ctor #2] Complex(5.34159, 0)
3) Complex c3 = 2.71828 + c1;  // 直接呼叫 operator+(double, const Complex&)
  [ctor #3] Complex(4.91828, 0)
4) Complex c4 = 2.71828 + 3.14159;
  [ctor #4] Complex(5.85987, 0)
結果：c1=2.2, c2=5.34159, c3=4.91828, c4=5.85987
--- 離開作用域，解構具名物件 ---
  [dtor #1] ~Complex(5.85987, 0)
  [dtor #2] ~Complex(4.91828, 0)
  [dtor #3] ~Complex(5.34159, 0)
  [dtor #4] ~Complex(2.2, 0)
總計：ctor = 4, dtor = 4
```

### 4.5 筆者補充：何時該用 `explicit`、為何現代 C++ 不回傳 `const Complex` 與原書小註記

*(筆者補充)* 實務上碰到隱式轉換建構子時，還有三個關鍵觀念要一併掌握：

1. **原則上單參數建構子「預設加 `explicit`」**：C++ Core Guidelines C.46 明確建議，除非該轉換在語意上非常自然（如實數升級為複數 `std::complex<double>`、C 字串轉 `std::string_view`），否則單參數建構子（含附預設參數者）一律標記 `explicit`，從根源避免意外的隱式轉換與隱藏暫時物件。本篇 `Complex` 屬於「確實希望支援 `Complex c = 3.5;`」的數學數值型別，因此才保留非 `explicit` 並搭配混型多載（標準庫 `<complex>` 的 `operator+` 正是如此設計）。
2. **Modern C++ 不要讓 `operator+` 回傳 `const Complex`**：原書沿用 C++98 時代的慣例，把回傳型別寫成 `const Complex`（目的是防止 `(a + b) = c;` 這種奇怪賦值）。但在 C++11 導入移動語意（move semantics，參見 [Mistake 1](../ch02/m001-failing-to-use-move-semantics.md)）之後，回傳 `const T` 會讓右值失去「可被移動」的能力（`const T&&` 無法綁定到 `T&&`），對持有動態資源的類別反而會把 move 退化成深層複製！現代 C++ 一律改回傳非 `const` 的 `Complex` 即可。
3. **原書用語小註記**：`Analysis` 中寫道 `"The assignment of the returned object to the declared object does not require an additional constructor call because RVO copies the value in place."`——嚴格來說，`Complex c2 = c1 + 3.14159;` 是**複製初始化（copy-initialization）**而非指派（assignment），且 RVO／C++17 保證複製省略（guaranteed copy elision，參見 [Mistake 63](m063-not-coding-for-return-value-optimization.md)）是直接在 `c2` 的記憶體空間裡就地**建構**，連一次複製都沒發生。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 轉換建構子（conversion constructor） | 未標記 `explicit` 且可以單一引數呼叫的建構子，可被編譯器用於隱式型別轉換 |
| 混型運算（mixed-mode computation） | 運算子或函式同時操作兩種不同型別（如 `Complex` 與 `double`）的表達式 |
| 暫時物件（temporary object） | 運算式求值過程中由編譯器隱式建立、通常在該完整運算式結尾立刻銷毀的無名物件 |
| `explicit` 建構子（explicit constructor） | 標記 `explicit` 關鍵字的建構子，禁止參與隱式轉換，僅能以顯式初始化呼叫 |
| 回傳值最佳化（return value optimization, RVO） | 編譯器將函式回傳物件直接建構於呼叫端目標空間、省略多餘複製的機制（C++17 起對 prvalue 為強制保證） |
| 多載（overloading） | 在同一作用域提供多個同名函式或運算子，但參數型別或數量不同，供編譯器依引數精確匹配 |

---

## 6. 重點整理

**原書 Recommendations**
- 若在意效能，應針對預期會出現的混型函式或運算子呼叫模式補齊對應多載，消除多餘的隱式轉換暫時物件；即使當下效能不是瓶頸，補齊常見組合也是嚴謹完整的設計習慣。
- 牢記 C++ 規則：多載運算子至少必須包含一個使用者自訂型別的參數，以維護語意一致性並避免篡改內建型別的運算規則。

**筆者實務補充**
- 實務上先問「這個類別真的該允許隱式轉換嗎？」——不該就立刻在建構子加上 `explicit`；確實需要混型運算的數學／值型別才補齊多載，並且在 Modern C++ 中回傳值不要加上多餘的 `const`，以免阻斷 move 最佳化。

- **See also**：
  - [Mistake 63：Not coding for return value optimization](m063-not-coding-for-return-value-optimization.md)（RVO／NRVO 如何省略回傳值的複製建構）
  - [Mistake 67：Misleading implicit conversion operators](m067-misleading-implicit-conversion-operators.md)（另一方向的隱式轉換：轉換運算子造成的誤導問題）
  - [Mistake 69：Focusing too much on standalone operators](m069-focusing-too-much-on-standalone-operators.md)（鏈式算術運算產生的暫時物件與複合指派運算子最佳化）
  - [Mistake 72：Incorrectly choosing between member and nonmember functions](m072-incorrectly-choosing-between-member-and-nonmember-functions.md)（為何支援 `double + Complex` 必須將 `operator+` 設計為非成員函式）
- **所以呢**：補齊混型運算子多載能消除「異型別轉換」產生的暫時物件；然而就算全部都是**相同型別**相加（例如 `c1 + c2 + c3`），獨立的二元運算子依然會產生中間暫時物件——下一篇 Mistake 69 要看的就是**如何透過複合指派運算子（`operator+=`）進一步減少暫時物件與重複邏輯**。
