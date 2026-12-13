# Mistake 69：過度依賴獨立運算子（Focusing too much on standalone operators）

> 原書：Ch9 §9.9（Part 3 Classic (premodern) C++ ／ 第 9 章 Class operations）｜分類：效能（performance）｜最低標準：C++98（補充 C++11 移動語意與右值多載）

寫出 `c4 = c1 + c2 + c3` 這類鏈式獨立運算子（standalone operator）雖然最符合數學直覺，但每一次 `+` 都必須回傳一個全新物件，鏈越長就會產生越多中間暫時物件（temporary object）以及對應的建構與解構開銷。在效能關鍵路徑上，以複合指派運算子（compound assignment operator，如 `operator+=`）原地更新物件，並將獨立運算子的核心邏輯收斂到複合指派版本中，才能兼顧維護性與執行效率。

---

## 1. 基本概念

- **獨立算術運算子（standalone arithmetic operator）**：例如 `operator+`、`operator-`、`operator*`。它們不修改任何運算元，而是計算後回傳一個**新物件**（by value）。連續串接 $n$ 個 `+`（如 `a + b + c + d`）時，必然產生 $n - 1$ 個中間暫時物件來承接部分和。
- **複合指派運算子（compound assignment operator）**：例如 `operator+=`、`operator-=`、`operator*=`。它們**原地修改（update in place）**左運算元 `*this` 並回傳 `T&`，過程完全不需要建立新物件或暫時物件。
- **以複合指派實作獨立運算子（canonical operator idiom）**：當類別同時提供 `+=` 與 `+` 時，應把核心運算邏輯集中在 `operator+=`，再讓獨立的 `operator+` 呼叫 `operator+=`——符合單一事實來源（避免重複實作，呼應 [Mistake 46](../ch07/m046-not-establishing-a-basis-for-methods.md)）。但要注意**回傳寫法必須友善於具名回傳值最佳化（NRVO）**，否則反而會多出額外複製（詳見 §4.4 實測與原書勘誤）。
- **四種計算 `c4 = c1 + c2 + c3` 的實作比較** *(筆者補充：整合原書三組 Listing 與實測結果)*：

| 實作方式 | 呼叫端寫法 | 核心邏輯位置 | 實測總建構數（含 `c1`～`c3`） | 暫時物件數 | 特性與注意事項 |
| --- | --- | --- | --- | --- | --- |
| 原書 `Listing 9.22`（純獨立 `+`） | `Complex c4 = c1 + c2 + c3;` | `operator+` | 5 次（0 copy） | 1 個 | 直覺，但每多一個 `+` 就多 1 個暫時物件 |
| 原書 `Listing 9.23`（`return Complex(lhs) += rhs;`） | `Complex c4 = c1 + c2 + c3;` | `operator+=` | **7 次（4 copy）⚠** | **3 個 ⚠** | **反效果！**回傳 `Complex&` 阻斷 NRVO（見 §4.4 勘誤） |
| NRVO 友善版 `operator+`（呼叫 `+=`） | `Complex c4 = c1 + c2 + c3;` | `operator+=` | 5 次（2 copy） | 1 個 | 兼顧單一邏輯來源與最佳獨立 `+` 成本 |
| 原書 `Listing 9.24`（原地 `+=`） | `Complex c4(c1); c4 += c2; c4 += c3;` | `operator+=` | **4 次（1 copy）✓** | **0 個 ✓** | 真正零暫時物件，熱路徑效能最佳 |

> "Arithmetic operations are often implemented in terms of their algebraic forms. This default approach is reasonable in many cases, and there is no need to concern ourselves with its effect on performance. However, in other cases, we can benefit from preventing the creation and destruction of temporary objects." — Ch9 §9.9 Mistake 69

---

## 2. 錯誤長什麼樣（全景）

![計算 c4 = c1 + c2 + c3 的四種實作與暫時物件實測比較](figs/m069-expr-temporaries.png)

- **辨識特徵（code smell）**：
  - 類別只實作了獨立二元運算子（`operator+`、`operator-`），沒有提供對應的複合指派運算子（`operator+=`、`operator-=`）。
  - 在迴圈或高效能運算中反覆出現長串算術或字串串接（如 `sum = a + b + c + d;`、`s = s + chunk;`），每次迭代都在建立與銷毀中間暫時物件。
  - 即使以 `operator+=` 實作 `operator+`，卻誤寫成 `return T(lhs) += rhs;`（看似精簡一行，實則因回傳左值參考 `T&` 而讓編譯器無法套用 NRVO）。
  - **編譯器警告**：純屬設計與效能議題，`-Wall -Wextra` 不會報錯或警告。
- **出事層級**：**執行期（效能損耗）**——對於持有動態記憶體的重型類別（矩陣、大整數、大型字串、容器），每一個中間暫時物件都會觸發昂貴的記憶體配置、深層複製與釋放。

### 2.1 相關語言規則地圖

```text
C++98  operator+= / canonical operator+       ---- 核心邏輯放 +=，獨立 + 呼叫 +=，熱路徑改用原地 +=（本篇核心）
C++98  NRVO (Named Return Value Optimization) ---- 須回傳具名區域變數（return result;），回傳 T& 會使 NRVO 失效
C++11  rvalue-ref overload operator+(T&&, ...)---- 允許鏈式 a + b + c 直接原地重用左側暫時物件的資源
C++17  guaranteed copy elision                ---- Complex c4 = expr; 是 prvalue 直接初始化，絕不會呼叫 operator=
```

---

## 3. 判斷與修正流程

入口：為值型別類別設計算術／串接運算子，或在效能熱點看到鏈式運算式 `res = a + b + c;`。

```text
類別是否需要支援算術或串接類二元運算（如 +、-、*）？
    不需要 -> 無須實作
    需要 -> 1) 類別實作層：
        優先實作複合指派運算子（如 Complex& operator+=(const Complex&)）       ## 4.3
        同時需要提供獨立 operator+ 嗎？
            需要 -> 以 operator+= 實作，並採 NRVO 友善寫法：
                    Complex result(lhs); result += rhs; return result;           ## 4.4 / 4.5
                    （⚠ 避免寫成 return Complex(lhs) += rhs;，會阻斷 NRVO！）
            （C++11+ 重型資源類別：可再補 operator+(T&&, const T&) 重用暫時物件） ## 4.5
    -> 2) 呼叫端層：
        這段連續運算位於效能瓶頸（迴圈／大型物件）嗎？
            是 -> 改用原地複合指派：Complex c4(c1); c4 += c2; c4 += c3;（0 暫時） ## 4.3 / 4.4
            否 -> 可維持易讀的 c4 = c1 + c2 + c3;                                ## 4.1 / 4.2
```

---

## 4. 詳細分析

### 4.1 Problem：鏈式獨立運算子在求值途中產生暫時物件（Listing 9.22）

> "There are five constructor calls in the code: three for the first three objects, c1, c2, and c3, which cannot be minimized and two that are temporary objects created in the summation expression. Eliminating these temporary objects would be a boost to performance. Many modern compilers will attempt to eliminate them, but understanding the problem is still worthwhile." — Ch9 §9.9 Mistake 69 / Problem

原書 `Listing 9.22` 以最直覺的代數風格撰寫三個 `Complex` 物件連加：

```cpp
// ⚠ 效能未最佳化示範（原書 Listing 9.22）
class Complex {
private:
    double real;
    double imag;
public:
    Complex(double real = 0, double imag = 0) : real(real), imag(imag) {}
    double getReal() const { return real; }
    double getImag() const { return imag; }
};

// 僅提供獨立的 operator+，每次呼叫都必須回傳新物件
const Complex operator+(const Complex& lhs, const Complex& rhs) {
    return Complex(lhs.getReal() + rhs.getReal(), lhs.getImag() + rhs.getImag());
}

int main() {
    Complex c1(2, 2);           // 必要建構 #1
    Complex c2(0, -1);          // 必要建構 #2
    Complex c3(-2.2, 4.2);      // 必要建構 #3
    // ⚠ 先產生 c1 + c2 的暫時物件（建構 #4），再與 c3 相加建構 c4（建構 #5）
    Complex c4 = c1 + c2 + c3;
}
```

### 4.2 Analysis：每個暫時物件都是一次「建構＋解構」的雙重成本

> "When considering performance, any time a temporary is created, there might be an opportunity to eliminate its creation. Remember that every constructor for a nontrivial data type has an associated destructor call at some point, doubling the cost of using temporaries. Most compilers can optimize away the destructor calls for simple objects." — Ch9 §9.9 Mistake 69 / Analysis

分析 `Complex c4 = c1 + c2 + c3;` 的求值順序（左結合）：
1. 建立 `c1`、`c2`、`c3` 各需 1 次建構子，這是必要開銷。
2. 計算 `c1 + c2` 時，呼叫第一個 `operator+`，必須建立一個無名暫時物件 `tmp1` 來保存 `(2, 1)`。
3. 接著計算 `tmp1 + c3`，呼叫第二個 `operator+`，在 C++17 保證複製省略（或先前標準的 RVO）下直接把結果 `(-0.2, 5.2)` 建構於 `c4` 中；隨後完整運算式結束，立刻解構 `tmp1`。

每增加一個 `+`（例如累加 100 個物件），就會多出 1 個中間暫時物件的建構與解構；對非平凡型別（nontrivial type，如持有動態陣列的矩陣或字串）而言，這些短命暫時物件往往就是效能瓶頸所在。

### 4.3 Solution：改以 `operator+=` 集中核心邏輯並支援原地更新（Listing 9.23 & 9.24）

> "The number of temporaries can be reduced by using the compound assignment operator directly or in conjunction with the standalone operator+. If both the standalone and the compound versions are provided, the standalone version should be implemented in terms of the compound assignment form. Further, the potential for code duplication is removed to encapsulate the essential function in the compound assignment version alone." — Ch9 §9.9 Mistake 69 / Solution

原書分兩步改進：

1. **在類別內新增 `operator+=` 承載核心計算，並讓獨立 `operator+` 轉呼叫它**（避免兩邊各寫一份加法邏輯）。但請注意下面這段寫法——原書 `Listing 9.23` 寫成 `return Complex(lhs) += rhs;` 其實有一個會讓 NRVO 失效的陷阱（詳見 §4.4 實測），**實務上應改寫為具名區域變數版本**：

```cpp
// 正確的 NRVO 友善寫法（修正原書 Listing 9.23 的回傳陷阱）
class Complex {
private:
    double real;
    double imag;
public:
    Complex(double real = 0, double imag = 0) : real(real), imag(imag) {}
    Complex& operator+=(const Complex& o) {
        real += o.real;
        imag += o.imag;
        return *this;
    }
    double getReal() const { return real; }
    double getImag() const { return imag; }
};

// 核心邏輯全收在 operator+=；先建立具名變數 result 再 return，讓編譯器得以套用 NRVO
Complex operator+(const Complex& lhs, const Complex& rhs) {
    Complex result(lhs);
    result += rhs;
    return result;
}
```

2. **在效能敏感的呼叫端，直接改用複合指派原地累加（原書 `Listing 9.24`）**，真正達成 **0 個中間暫時物件**：

```cpp
// 效能最佳解（原書 Listing 9.24：原地更新，0 個暫時物件）
int main() {
    Complex c1(2, 2);
    Complex c2(0, -1);
    Complex c3(-2.2, 4.2);
    Complex c4(c1);   // 僅呼叫 1 次複製建構子建立結果物件 c4
    c4 += c2;         // 原地累加，0 建構、0 解構
    c4 += c3;         // 原地累加，0 建構、0 解構
}
```

### 4.4 實測（本機編譯執行）

以下以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0`（於 `-O0` 與 `-O2` 結果完全相同）實際編譯執行，並替 `Complex` 插樁統計所有建構、複製、移動、指派、`+=` 與解構次數（完整程式碼見 [`notes/ch09/code/m069-standalone-vs-compound.cpp`](code/m069-standalone-vs-compound.cpp)）：

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m069-standalone-vs-compound.cpp -o /tmp/m069 && /tmp/m069
=== 1. 原書 Listing 9.22（純獨立 operator+）===
  param_ctor=5, copy_ctor=0, move_ctor=0, copy_assign=0, operator+=0, dtor=5 (總建構次數=5)
=== 2. 原書 Listing 9.23（return Complex(lhs) += rhs;）===
  param_ctor=3, copy_ctor=4, move_ctor=0, copy_assign=0, operator+=2, dtor=7 (總建構次數=7)
=== 3. NRVO 友善版（Complex result(lhs); result += rhs; return result;）===
  param_ctor=3, copy_ctor=2, move_ctor=0, copy_assign=0, operator+=2, dtor=5 (總建構次數=5)
=== 4. 原書 Listing 9.24（原地 operator+=：c4(c1); c4 += c2; c4 += c3;）===
  param_ctor=3, copy_ctor=1, move_ctor=0, copy_assign=0, operator+=2, dtor=4 (總建構次數=4)
=== 5. 筆者補充：C++11 左值/右值多載（c1 + c2 + c3）===
  param_ctor=3, copy_ctor=1, move_ctor=1, copy_assign=0, operator+=2, dtor=5 (總建構次數=5)
```

實測數據揭露了三個極其關鍵的事實：
1. **`Listing 9.24` 確實最快**：總建構數僅 **4 次**（`c1`、`c2`、`c3` 各 1 次＋`c4(c1)` 1 次複製），中間暫時物件為 **0 個**。
2. **`Listing 9.22` 與 NRVO 友善版同為 5 次建構**，且 `copy_assign = 0`（`Complex c4 = ...` 絕不會呼叫 `operator=`）。
3. **原書 `Listing 9.23` 反而最慢（高達 7 次建構、3 個暫時物件！）**：原因正是 `Complex(lhs) += rhs` 的型別是左值參考 `Complex&`，無法套用 RVO/NRVO，導致每次 `return` 都被迫額外複製一次！

### 4.5 筆者補充：原書重大勘誤與 C++11 右值重用技巧

*(筆者補充)*

1. **原書重大勘誤（已由本機 `g++ -O0` 與 `-O2` 雙重實測確認）**：
   - **勘誤 A（`Listing 9.23` 宣稱 0 暫時物件與僅 3 次建構）**：原書於 `Solution` 寫道：*"The implementation in listing 9.23 makes three constructor calls needed to construct the c1, c2, and c3 objects. The evaluation of the summing operators does not cause the creation of any temporary objects..."*——這段敘述有雙重錯誤：第一，`c4` 本身就需要建構，不可能全程式只有 3 次建構；第二，`return Complex(lhs) += rhs;` 中 `Complex(lhs)` 先建立暫時物件，`+= rhs` 回傳左值參考 `Complex&`，`return` 一個左值參考至回傳值型別 `const Complex` 時 **C++ 標準不允許執行 NRVO**，因此每次 `operator+` 都會呼叫 **2 次**複製建構子（建立暫時物件＋回傳複製），整個 `c1 + c2 + c3` 實測高達 **7 次建構（含 3 個暫時物件）**，比未改的 `Listing 9.22`（5 次）還差！正確作法是把 `operator+` 改寫為 `Complex result(lhs); result += rhs; return result;`（讓 NRVO 生效，降回 5 次），而真正能把總建構降到 4 次（0 暫時物件）的是 **`Listing 9.24` 的原地 `+=` 寫法**。
   - **勘誤 B（`Analysis` 誤稱呼叫 `operator=`）**：`Analysis` 寫道 *"Then, the defaulted operator= is called to initialize the c4 object with the values held in the second temporary."*——`Complex c4 = c1 + c2 + c3;` 是變數宣告時的初始化（copy-initialization），**絕不會呼叫 `operator=`**（實測 `copy_assign = 0`）；在 C++17 起更是強制直接在 `c4` 位址上建構回傳值。
2. **C++11 補上右值參考多載，兼顧 `c1 + c2 + c3` 可讀性與資源重用**：對於像 `std::string` 或大矩陣這類持有堆積記憶體的重型類別，如果仍想讓使用者愉快地寫 `a + b + c + d`，除了 `Complex operator+(const Complex& lhs, const Complex& rhs)` 外，可在 C++11 起額外提供右值多載：
   ```cpp
   Complex operator+(Complex&& lhs, const Complex& rhs) {
       lhs += rhs;
       return std::move(lhs);
   }
   ```
   如此一來，`(a + b) + c + d` 只有最左側的 `a + b` 需要深層複製一次，後續所有 `+ c`、`+ d` 都會直接原地修改左側的暫時物件並以低成本的 `move` 往後傳遞（這也是 C++11 標準庫 `std::string::operator+` 採用的標準最佳化，參見 [Mistake 1](../ch02/m001-failing-to-use-move-semantics.md)）。注意這前提是 `operator+` **不能**回傳 `const Complex`，否則 `const` 會阻止匹配 `Complex&&`！

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 獨立運算子（standalone operator） | 不修改運算元、回傳全新物件的二元運算子（如 `operator+`、`operator-`） |
| 複合指派運算子（compound assignment operator） | 原地修改左運算元並回傳 `*this` 參考的運算子（如 `operator+=`、`operator-=`） |
| 暫時物件（temporary object） | 運算式求值期間為存放中間結果而生成的無名物件，於完整運算式結尾銷毀 |
| 具名回傳值最佳化（NRVO） | 編譯器將函式內回傳的具名區域變數直接建構在呼叫端目標位址，省略回傳複製的最佳化 |
| 複製初始化（copy-initialization） | 以 `T x = expr;` 形式宣告並初始化新物件，語意上是呼叫建構子（或就地建構），絕非呼叫 `operator=` |
| 右值參考多載（rvalue reference overload） | 接受 `T&&` 參數的函式／運算子版本，可安全原地重用或竊取暫時物件的內部資源 |

---

## 6. 重點整理

**原書 Recommendations**
- 為了減少暫時物件的建立，應考慮實作算術運算子的複合指派版本（如 `operator+=`），並讓獨立運算子（如 `operator+`）轉呼叫複合指派版本以集中核心邏輯、消除重複程式碼。
- 在需要連續執行多次運算的場合，可直接使用序列化的複合指派（`c4 += c2; c4 += c3;`），達到完全不產生中間暫時物件的原地更新。

**筆者實務補充**
- 以 `operator+=` 實作 `operator+` 時，**切勿寫成 `return T(lhs) += rhs;`**（回傳左值參考會阻斷 NRVO 反而多複製一次），務必改寫成具名區域變數 `T res(lhs); res += rhs; return res;`（且不要把回傳型別標為 `const T`）；若是持有堆積資源的重型類別，再於 C++11+ 補上 `operator+(T&&, const T&)` 重用暫時物件。

- **See also**：
  - [Mistake 1：Failing to use move semantics](../ch02/m001-failing-to-use-move-semantics.md)（移動語意如何降低重型暫時物件的搬移成本）
  - [Mistake 46：Not establishing a basis for methods](../ch07/m046-not-establishing-a-basis-for-methods.md)（建立最小核心方法集合，其餘運算子建構在其上）
  - [Mistake 63：Not coding for return value optimization](m063-not-coding-for-return-value-optimization.md)（如何寫出讓 RVO／NRVO 正常生效的回傳陳述式）
  - [Mistake 68：Overusing implicit conversion constructors](m068-overusing-implicit-conversion-constructors.md)（混型運算子如何避免隱式轉換暫時物件）
- **所以呢**：過去幾篇都在聚焦於建構子與運算子的設計及效能；下一篇 Mistake 70 要轉向類別介面正確性的基本功——**為什麼每個不修改物件狀態的成員函式，都必須老老實實標上 `const`？**
