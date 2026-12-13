# Mistake 64：複製指派運算子未回傳參考（Not returning a reference from copy assignment operators）

> 原書：Ch9 §9.4（Part 3 Classic (premodern) C++ ／ 第 9 章 Class operations）｜分類：效能（performance）｜最低標準：C++98

把複製指派運算子（copy assignment operator）寫成傳值回傳（return by value）而非回傳自身參考（`T&`），看起來仍能編譯、也能寫出連鎖指派，但每一次指派都會平白製造並銷毀不必要的暫時物件（temporary object），白白付出建構子與解構子成本。更糟的是，這種寫法還違反了 C++ 內建型別（built-in type）的左值（lvalue）指派語意，讓使用者的合理寫法暗中改到短命副本而非目標物件本身。

---

## 1. 基本概念

- **複製指派運算子（copy assignment operator）**：將既有物件的狀態覆寫為另一個同型別物件的內容，標準簽章為 `T& operator=(const T& rhs)`，最後回傳 `*this`。
- **結合性（associativity）與連鎖指派（chained assignment）**：C++ 的指派運算子（`=` 及 `+=`、`-=` 等複合指派）皆為**右結合（right-to-left）**。寫下 `c1 = c2 = c3;` 時，編譯器解析為 `c1.operator=(c2.operator=(c3))`，右側運算式的回傳結果會直接作為左側 `operator=` 的參數。
- **複合指派運算子（compound assignment operator）**：如 `+=`、`-=`、`*=`、`/=` 等原地修改物件的運算子，在語意上與 `=` 一致，同樣應回傳非常數參考 `T&`（`*this`）。
- **四種常見 `operator=` 回傳型別設計比較** *(筆者補充：彙整原書原則與標準慣例)*：

| 回傳型別 | `c1 = c2 = c3` | 額外暫時物件 | `(c1 = c2) = c3` 與內建型別一致性 | 評價 |
| --- | --- | --- | --- | --- |
| `T&`（標準慣例） | 正常，直接傳遞 `c2` 參考 | **0 個** | 合法且修改 `c1`，與 `int` 完全一致 | **推薦（唯一慣例）** |
| `T`（傳值，本篇錯誤） | 能編譯，但傳遞暫時副本 | 每層至少 1 個（無 NRVO 時 2 個） | 語法可過卻修改到被丟棄的暫時物件 | **錯誤（浪費效能且破壞語意）** |
| `const T&` | 正常（因參數常為 `const T&`） | 0 個 | 編譯失敗，無法對指派結果再修改或綁定非 `const` 參考 | 不推薦（偏離內建型別慣例） |
| `void` | **編譯失敗**（無法連鎖） | 0 個 | 編譯失敗 | 不推薦（破壞基本連鎖用法） |

> "Excessive temporary objects can be created when developing a class. Knowing why they are created allows developers to prevent unnecessary ones. Wrongly coding a copy assignment operator is an area where excessive temporary objects can be created." — Ch9 §9.4 Mistake 64

---

## 2. 錯誤長什麼樣（全景）

![連鎖指派 c1 = c2 = c3 的物件流向：回傳值 vs 回傳參考](figs/m064-chained-assign.png)

- **辨識特徵（code smell）**：
  - `operator=` 或 `operator+=` 等複合指派運算子的回傳型別寫成 `Complex`（少了 `&`）或 `void`。
  - 函式主體裡刻意先建構一個區域變數（如 `Complex cpx(o.real, o.imag);`），再用它更新成員最後 `return cpx;`（誤把回傳值最佳化 RVO 的寫法套用在不需要新建物件的指派運算子上）。
  - 編譯器警告：此寫法在 C++ 語法上完全合法，**`g++ -Wall -Wextra` 不會發出任何警告**，必須靠 code review 或靜態分析工具（如 `clang-tidy` 的 `misc-unconventional-assign-operator`）揪出。
- **出事層級**：**執行期效能（runtime performance）與語意維護期（maintenance）**（無聲浪費大量建構／複製／解構開銷，並在 `(a = b) = c` 或綁定參考時出現違反直覺的行為）。

### 2.1 相關語言規則地圖

```text
C++98  T& operator=(const T&)                 ---- 複製指派與複合指派應回傳 *this 參考（本篇主角）
C++98  NRVO（具名回傳值最佳化）                 ---- 即使觸發 NRVO 省掉一次複製，函式內的區域物件建構仍無法消除
C++11  T& operator=(T&&) noexcept             ---- 移動指派運算子同樣必須回傳 T&（*this）
C++11  = default / Rule of Zero               ---- 僅含基本型別成員時，編譯器預設產生的 operator= 已是最佳 T& 實作
```

---

## 3. 判斷與修正流程

入口：在 code review 看到類別自訂了 `operator=`，或 `operator+=` / `operator-=` / `operator*=` 等複合指派運算子。

```text
檢查指派運算子（= 或複合指派 +=, -= 等）的簽章與實作 ->
    這個類別真的需要自訂 operator= 嗎？（僅含值型別／RAII 成員？）
        不需要 -> 遵守 Rule of Zero，交給編譯器預設產生（自動回傳 T&）       ## 4.5
        需要自訂 ->
            回傳型別是 T&（非常數左值參考）嗎？
                不是（寫成 T、const T& 或 void）-> 立刻改為 T&              ## 4.1 / 4.2 / 4.3
            函式內是否建立了多餘的區域物件才回傳？
                是 -> 移除區域暫時物件，直接由參數更新成員並 return *this;   ## 4.3 / 4.4
            複合指派運算子（+= 等）是否也遵循同樣慣例？
                否 -> 一併改為回傳 T& 並 return *this;                     ## 4.3 / 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：在 `operator=` 內建構區域物件並傳值回傳（Listing 9.11）

> "This code is designed to allow chained assignments that honor the copy assignment operator’s precedence and associativity. It compiles and runs, but it has a few problems with temporaries." — Ch9 §9.4 Mistake 64 / Problem

原書 `Listing 9.11` 以工程計算用的複數類別 `Complex` 為例，為了支援 `c1 = c2 = c3;` 而回傳 `Complex` 物件，但在實作中不只把回傳型別寫成傳值，還額外在函式裡新建了一個 `Complex cpx`：

```cpp
// ⚠ 錯誤示範（原書 Listing 9.11）
class Complex {
private:
    double real;
    double imag;
public:
    Complex(double r = 0.0, double i = 0.0) : real(r), imag(i) {}
    // ⚠ 錯誤：回傳型別為 Complex（傳值），且內部額外建立區域暫時物件 cpx
    Complex operator=(const Complex& o) {
        Complex cpx(o.real, o.imag); // 多餘的建構子呼叫
        real = cpx.real;
        imag = cpx.imag;
        return cpx;                  // 回傳暫時物件，而非 *this 參考
    }
};

int main() {
    Complex c1, c2, c3(1, 1);
    c1 = c2 = c3;                    // 右結合：c1.operator=(c2.operator=(c3))
    return 0;
}
```

這段程式能順利通過編譯、執行完後 `c1`、`c2`、`c3` 的數值也都是 `(1, 1)`，表面看似沒有問題，卻在背後藏了多餘的建構與解構動作。

### 4.2 Analysis：為什麼多出五次建構與語意偏差

> "The usage in listing 9.11 calls the Complex constructor five times. Further, the object initializing the assigned object is not the object on its right-hand side; instead, it is transferred from an unnecessary copy of the object." — Ch9 §9.4 Mistake 64 / Analysis

攤開 `main()` 裡的執行過程，問題一目了然：
1. `Complex c1, c2, c3(1, 1);` 呼叫 3 次建構子（這 3 次是必要的）。
2. 執行 `c2 = c3`（即 `c2.operator=(c3)`）時，函式內部多建構了第 4 個物件 `cpx`，從它拷貝數值到 `c2`，再把 `cpx` 傳值回傳。
3. 執行 `c1 = (temp)` 時，`c1` 接到的並不是剛更新好的 `c2` 本身，而是剛才那個暫時物件；接著函式內又建構第 5 個物件 `cpx`，最後回傳出來立刻被丟棄銷毀。
4. 原書特別指出，這種寫法往往源自「過度熱衷套用 RVO（見 Mistake 63）」的誤會——NRVO 頂多能幫 `return cpx;` 省掉一次額外的複製建構（若關閉省略機制 `-fno-elide-constructors`，總建構次數還會暴增到 **7 次**），卻完全無法消除原本就不該存在的區域物件 `cpx`。當類別裡管理的不只是兩個 `double`，而是大型陣列、字串或動態記憶體時，這筆浪費會相當驚人。

### 4.3 Solution：直接更新成員並回傳 `*this` 的參考（Listing 9.12 & 9.13）

> "The critical factor is that the copy assignment operator returns a reference to, not a copy of, the object. This approach reduces the constructor call used to create the temporary return object." — Ch9 §9.4 Mistake 64 / Solution

修正方式非常直接：把回傳型別改為 `Complex&`，移除多餘的區域物件，直接用參數 `cpx` 更新 `real` 與 `imag`，最後 `return *this;`：

```cpp
// 正確寫法（節錄自原書 Listing 9.12 與 Listing 9.13）
class Complex {
private:
    double real;
    double imag;
public:
    Complex(double r = 0.0, double i = 0.0) : real(r), imag(i) {}

    // 直接修改目前物件狀態，並回傳 *this 的參考（不建立任何暫時物件）
    Complex& operator=(const Complex& cpx) {
        real = cpx.real;
        imag = cpx.imag;
        return *this;
    }

    // 所有複合指派運算子（+=, -=, *=, /= 等）皆應遵循相同模式
    Complex& operator+=(const Complex& cpx) {
        real += cpx.real;
        imag += cpx.imag;
        return *this;
    }
};
```

改為回傳 `Complex&` 後，`c2 = c3` 會直接回傳 `c2` 本身的參考給 `c1.operator=()`，整條連鎖指派 `c1 = c2 = c3;` **零個額外建構子、零個額外解構子**。同理，`operator+=` 等所有複合指派運算子都應一體適用這項慣例，維持與內建型別一致的操作手感。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch09/code/m064-return-by-value.cpp`](code/m064-return-by-value.cpp) 與 [`notes/ch09/code/m064-return-by-ref.cpp`](code/m064-return-by-ref.cpp)）。

**1. 錯誤版（預設 `-O0`，開啟 NRVO）：`c1 = c2 = c3` 呼叫 5 次建構子，且 `(c1 = c2) = Complex(9, 9)` 失效**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m064-return-by-value.cpp -o /tmp/m064-bad && /tmp/m064-bad
=== 1. 建立 c1, c2, c3(1, 1) ===
  [ctor #1] (0, 0)
  [ctor #2] (0, 0)
  [ctor #3] (1, 1)
=== 2. 執行連鎖指派 c1 = c2 = c3 ===
  [ctor #4] (1, 1)
  [ctor #5] (1, 1)
c1=(1, 1), c2=(1, 1), c3=(1, 1)
累計 ctor=5, copyCtor=0, dtor=2

=== 3. 破壞內建型別語意：(c1 = c2) = Complex(9, 9) ===
  [ctor #6] (9, 9)
  [ctor #7] (1, 1)
  [ctor #8] (9, 9)
期望 c1=(9, 9)，實際 c1=(1, 1)
```

若加上 `-fno-elide-constructors` 關閉 NRVO，兩次 `return cpx;` 會再多觸發 2 次複製建構（累計 `ctor=5, copyCtor=2, dtor=4`）：

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fno-elide-constructors notes/ch09/code/m064-return-by-value.cpp -o /tmp/m064-bad-noelide && /tmp/m064-bad-noelide
=== 1. 建立 c1, c2, c3(1, 1) ===
  [ctor #1] (0, 0)
  [ctor #2] (0, 0)
  [ctor #3] (1, 1)
=== 2. 執行連鎖指派 c1 = c2 = c3 ===
  [ctor #4] (1, 1)
  [copy ctor #1] (1, 1)
  [ctor #5] (1, 1)
  [copy ctor #2] (1, 1)
c1=(1, 1), c2=(1, 1), c3=(1, 1)
累計 ctor=5, copyCtor=2, dtor=4
```

**2. 正確版（回傳 `Complex&`）：`c1 = c2 = c3` 零額外建構，複合指派與左值語意全部正常**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m064-return-by-ref.cpp -o /tmp/m064-good && /tmp/m064-good
=== 1. 建立 c1, c2, c3(1, 1) ===
  [ctor #1] (0, 0)
  [ctor #2] (0, 0)
  [ctor #3] (1, 1)
=== 2. 執行連鎖指派 c1 = c2 = c3 ===
c1=(1, 1), c2=(1, 1), c3=(1, 1)
累計 ctor=3, copyCtor=0, dtor=0

=== 3. 複合指派 c2 += c3; c1 += c2; 與連鎖 c1 += (c2 += c3) ===
c2 += c3; c1 += c2; 後：c1=(3, 3), c2=(2, 2), c3=(1, 1)
c1 += c2 += c3; 後：    c1=(6, 6), c2=(3, 3), c3=(1, 1)

=== 4. 符合內建型別左值語意：(c1 = c2) = Complex(9, 9) ===
  [ctor #4] (9, 9)
執行 (c1 = c2) = Complex(9, 9) 後：c1=(9, 9)
Complex& ref = (c1 = c3) 後：c1=(1, 1), &ref == &c1 ? true
```

### 4.5 筆者補充：左值語意、Rule of Zero 與原書小註記

*(筆者補充)* 以下三點是原書未深入展開、但實務與現代 C++ 值得留意的細節：

1. **為何不能回傳值或 `const T&`？從內建型別左值規則看**：在 C++ 裡對內建型別寫 `int a, b, c; (a = b) = c;` 或 `int& r = (a = b);` 都是合法的，因為內建 `operator=` 的結果是指向左側運算元的左值（lvalue）。當類別的 `operator=` 寫成傳值回傳 `Complex`，`(c1 = c2) = Complex(9, 9);` 竟然仍能編譯，卻把 `(9, 9)` 寫進短命暫時物件後直接丟掉（如 §4.4 實測所見，`c1` 紋風不動！）。唯有回傳非常數參考 `T&`（這也是 *Effective C++* Item 10「Have assignment operators return a reference to `*this`」與 C++ Core Guidelines F.47 的明確規範），才能同時兼顧效能與語意一致。
2. **其實 `Complex` 根本不用手寫 `operator=`（Rule of Zero）**：本篇 `Complex` 只包含兩個內建 `double` 成員，沒有動態資源。實務上這種值型別（value type）直接省略自訂複製指派（或寫 `Complex& operator=(const Complex&) = default;`），編譯器自動產生的版本本來就回傳 `Complex&`，且維持 trivially copyable 特性。另外，C++11 起若自訂移動指派運算子（`T& operator=(T&&) noexcept`），同樣必須回傳 `T&`。
3. **原書小註記／勘誤**：原書 `Listing 9.13` 裡建構子主體殘留了一段除錯輸出 `{std::cout<<"x\n";}` 且漏寫 `#include <iostream>`（直接照抄會編譯失敗）；本機範例 [`code/m064-return-by-ref.cpp`](code/m064-return-by-ref.cpp) 已補齊標頭檔並改為清晰的計數輸出。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 複製指派運算子（copy assignment operator） | 將既有物件的狀態覆寫為另一個同型別物件內容的特殊成員函式（`T& operator=(const T&)`） |
| 複合指派運算子（compound assignment operator） | 結合運算與指派並原地修改左側物件的運算子，如 `+=`、`-=`、`*=`、`/=` |
| 連鎖指派（chained assignment） | 將多個指派串成單一運算式（如 `a = b = c`），依右結合性由右向左依序求值 |
| 結合性（associativity） | 當同一優先序的運算子連續出現時，決定由左向右或由右向左分組的語言規則 |
| 暫時物件（temporary object） | 運算式求值過程中由編譯器建立、於完整運算式結束時自動銷毀的匿名短命物件 |
| 左值參考（lvalue reference） | 綁定既有具名物件的參考型別（`T&`），不建立副本且可直接修改原物件 |

---

## 6. 重點整理

**原書 Recommendations**
- 徹底理解各運算子的標準使用慣例，並讓自訂類別提供一致的介面與行為。
- 牢記內建運算子的優先序（precedence）與結合性（associativity），確保自訂實作遵守這些規則（例如 `=` 與複合指派皆為右結合）。
- 讓類別的運算子行為比照內建資料型別（回傳 `*this` 參考），不要用奇特、反直覺的設計讓使用者踩坑。

**筆者實務補充**
- 凡是原地修改自身的指派類運算子（`=`、移動 `=`、`+=`、`-=` 等），一律簽章回傳 `T&` 並以 `return *this;` 結尾；若類別未管理裸資源，優先讓編譯器自動產生（Rule of Zero）。

- **See also**：
  - [Mistake 54：Mistaking operator= and copy constructor semantics](../ch08/m054-mistaking-operator-and-copy-constructor-semantics.md)（分清初始化呼叫複製建構子與既有物件呼叫複製指派）
  - [Mistake 63：Not coding for return value optimization](m063-not-coding-for-return-value-optimization.md)（何時該配合 RVO，以及為何不應誤用到 `operator=` 上）
  - [Mistake 65：Forgetting to handle self-assignment](m065-forgetting-to-handle-self-assignment.md)（寫對了回傳型別之後，複製指派還必須處理自我指派）
  - [Mistake 69：Focusing too much on standalone operators](m069-focusing-too-much-on-standalone-operators.md)（以複合指派運算子為基礎建構二元運算子）
- **所以呢**：把複製指派運算子改回傳 `T&` 之後，效能與連鎖語意都對齊了內建型別；但只要類別內部管理了動態記憶體，下一個更致命的陷阱立刻等在前面——**如果使用者把物件指派給它自己（self-assignment），先 `delete` 再複製會發生什麼災難？**（見下一篇 Mistake 65）
