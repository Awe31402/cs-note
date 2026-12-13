# Mistake 63：未針對回傳值最佳化編寫程式（Not coding for return value optimization）

> 原書：Ch9 §9.3（Part 3 Classic (premodern) C++ ／ 第 9 章 Class operations）｜分類：效能（performance），並微幅影響有效性（effectiveness）｜最低標準：C++98（可選 RVO／NRVO）；**C++17** 起對純右值回傳提供**強制複製省略（guaranteed copy elision）**

運算子（如 `operator+`）必須回傳新物件，若先在函式裡建立具名區域變數再回傳，舊版或未啟用 NRVO 的編譯器會平白多出好幾次暫時物件（temporary object）的複製建構；但若為了「省一次複製」而改回傳堆積指標或區域變數參考，不是造成呼叫端語法醜陋且記憶體洩漏，就是直接製造懸空參考（dangling reference）與未定義行為（UB）。其實只要順著編譯器的**回傳值最佳化（RVO）**直接回傳建構式結果，就能兼顧零複製成本、乾淨語法與記憶體安全。

---

## 1. 基本概念

- **回傳值最佳化（Return Value Optimization, RVO / URVO）**：當函式直接回傳一個未命名的暫時物件（如 `return Complex(r, i);`），編譯器可直接把這個物件建構在呼叫端接收變數（如 `c3`）的記憶體空間上，完全省略中間暫時物件與複製建構呼叫。
- **具名回傳值最佳化（Named Return Value Optimization, NRVO）**：當函式先建立具名區域變數 `Complex sum(...);` 再 `return sum;` 時，現代編譯器通常也能將 `sum` 直接建構於呼叫端空間；但 NRVO 受限較多（例如有多條分支回傳不同區域變數、或加上 `std::move(sum)` 時便會失效），且在 C++17／20／23 中仍屬**可選最佳化**而非標準強制。
- **C++17 強制複製省略（guaranteed copy elision）** *(筆者補充)*：自 **C++17** 起，`return Complex(...);` 與 `Complex c3 = c1 + c2;` 這類純右值（prvalue）初始化不再只是「允許編譯器省略的複製」，而是標準**強制規定直接就地建構**——語意上根本不會產生暫時物件，甚至在 `-O0 -fno-elide-constructors` 下都無法關閉，即使複製／移動建構子全被 `= delete` 也能順利編譯！
- **運算子回傳新物件的四種寫法比較**：

| 寫法 | 原始建構＋複製次數（無最佳化 → C++20 預設） | 語法自然度 | 記憶體安全／標準保證 |
| --- | --- | --- | --- |
| 具名區域變數 `Complex sum(...); return sum;`（`Listing 9.7`） | 5 次 → 3 次（依賴可選 NRVO） | 自然（`c1 + c2`） | 安全；但 C++17+ `-fno-elide-constructors` 仍多 1 次複製 |
| 回傳堆積指標 `return new Complex(...);`（`Listing 9.8`） | 4 次（但多出堆積配置 `new`） | 醜陋（`*(c1 + c2)`） | **危險**：無人負責 `delete`，立即記憶體洩漏 |
| 回傳區域變數參考 `Complex cpx(...); return cpx;`（`Listing 9.9`） | 4 次（但讀取已銷毀記憶體） | 看似自然 | **致命 UB**：懸空參考，編譯器報 `-Wreturn-local-addr`、執行期當機 |
| 直接回傳建構式 `return Complex(...);`（`Listing 9.10`） | 5 次（C++14 關省略）→ **3 次（C++17+ 強制保證）** | 最簡潔自然 | **最佳**：安全、零複製、C++17 起標準強制省略 |

> "Classes using operators are prone to creating temporaries more frequently than necessary. In some early C++ compilers, the cost of doing some arithmetic operations was steeper due to a proliferation of temporary objects during expression evaluation. This problem centers on the number of constructor calls required to evaluate such an expression." — Ch9 §9.3 Mistake 63

---

## 2. 錯誤長什麼樣（全景）

![Complex c3 = c1 + c2; 建構流程與記憶體生命週期比較](figs/m063-rvo-memory.png)

- **辨識特徵（code smell）**：
  - 寫出不必要的中繼區域變數：`Complex sum(lhs.real + rhs.real, lhs.imag + rhs.imag); return sum;`（雖然單純情境下現代編譯器會做 NRVO，但若在函式中加入多分支或誤寫 `return std::move(sum);` 就會讓 NRVO 破功）。
  - 試圖手動「聰明最佳化」運算子回傳：
    - 看到 `operator+` 回傳裸指標 `Complex*` 並在裡面 `new`：呼叫端被迫寫 `*(c1 + c2)`，且 LeakSanitizer 立刻抓出 `Direct leak`。
    - 看到 `operator+` 回傳區域變數參考 `const Complex&`：GCC 開 `-Wall` 立刻發出 `warning: reference to local variable 'cpx' returned [-Wreturn-local-addr]`，ASan／UBSan 執行時直接觸發 `runtime error: reference binding to null pointer` 並 `SEGV` 中止。
- **出事層級**：
  - 未善用 RVO：**執行期效能（performance）**（多餘複製建構與解構，尤其對含動態記憶體的物件成本極高）。
  - 誤改回傳指標或區域參考：**執行期正確性（記憶體洩漏／未定義行為 UB 當機）**。

### 2.1 相關語言規則地圖

```text
C++98  RVO / NRVO ([class.copy.elision])       ---- 允許編譯器省略回傳暫時物件與具名區域變數的複製（本篇核心）
C++11  move semantics / implicit move on return ---- NRVO 未觸發時，return 區域變數會自動改用 move（前提：勿回傳 const T）
C++17  guaranteed copy elision (prvalue)       ---- return Complex(...); 與 c3 = c1 + c2 強制零複製，-fno-elide 也關不掉
C++98  dangling reference to local object      ---- 回傳區域變數參考屬 UB（詳見 Mistake 84）
```

---

## 3. 判斷與修正流程

入口：正在撰寫回傳新物件的函式或運算子（例如 `operator+`、工廠函式 `makeFoo()`）。

```text
函式需要建立並回傳一個新的物件給呼叫端 ->
    該用什麼回傳型別？
        回傳區域變數的參考（T& / const T&）-> ✘ 絕對禁止！懸空參考＝UB     ## 4.2 / 4.4
        回傳 new 出來的裸指標（T*）       -> ✘ 避免！語法醜陋且易記憶體洩漏  ## 4.2 / 4.4
        傳值回傳（return by value，T）     -> ✔ 正確起點！接著看回傳敘述寫法：
            能否直接在 return 敘述裡呼叫建構子？
                能  -> 寫 return T(args...);（RVO＋C++17 強制零複製）       ## 4.3 / 4.4
                不能（須先建立區域變數再逐步填入資料）->
                    讓所有路徑盡量回傳「同一個」具名區域變數（利於 NRVO）    ## 4.1 / 4.4
                    且「不要」寫 return std::move(local);（反而破壞 NRVO！） ## 4.5
            回傳型別要加 const（如 const Complex）嗎？
                Modern C++ (C++11+) -> 不要加 const，避免阻礙 move 語意     ## 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：沒有 RVO 時，一次加法竟呼叫 5 次建構子（Listing 9.7）

> "This code has five constructor calls without return value optimization (RVO). The first two are the construction of the c1 and c2 objects. The third is the creation of the sum object in the operator+ method. When the sum object is returned, a temporary object is created and initialized with its values using the copy constructor, the fourth call. Finally, the c3 object is created from the temporary, making the fifth constructor call." — Ch9 §9.3 Mistake 63 / Problem

原書 `Listing 9.7` 示範了教科書最常見的「先建區域變數 `sum`，再 `return sum;`」寫法，並在一般建構子印出 `x`、複製建構子印出 `y` 來追蹤物件建立次數：

```cpp
// 具名區域變數回傳（節錄自原書 Listing 9.7，補上標頭檔並修正原書 c2 結尾多餘的字元 q）
#include <iostream>

class Complex {
private:
    double real;
    double imag;
public:
    Complex(double r, double i) : real(r), imag(i) { std::cout << "x\n"; }
    Complex(const Complex& o) : real(o.real), imag(o.imag) { std::cout << "y\n"; }
    friend const Complex operator+(const Complex&, const Complex&);
};

const Complex operator+(const Complex& lhs, const Complex& rhs) {
    // 第 3 次建構：在 operator+ 堆疊框內建立具名區域變數 sum
    Complex sum(lhs.real + rhs.real, lhs.imag + rhs.imag);
    // 無 RVO/NRVO 時：第 4 次建構（copy ctor 複製 sum 到回傳暫時物件）
    return sum;
}

int main() {
    Complex c1(-2, 3.3);  // 第 1 次建構 (x)
    Complex c2(3, -1);    // 第 2 次建構 (x)
    // 無複製省略時：第 5 次建構（copy ctor 從回傳暫時物件複製到 c3）
    Complex c3 = c1 + c2;
}
```

如果編譯器不做複製省略（例如早期編譯器，或在 C++14 下用 `-fno-elide-constructors` 模擬），短短三行程式竟然會印出 `x x x y y`——明明只是算一個加法，卻白白多做了兩次複製建構與兩次解構。

### 4.2 Analysis：試圖用回傳指標或區域參考繞開複製，為什麼更糟（Listing 9.8、Listing 9.9）

> "The cpx object created in the operator exists up to the end of the function, when it is destroyed. The object is created in a stack frame, and the stack frame is invalidated. The return of the reference to the now-destroyed object means it is a reference to an invalid object. Use of that object results in undefined behavior, which will differ, depending on various conditions." — Ch9 §9.3 Mistake 63 / Analysis

為了減少建構子呼叫，許多人嘗試過兩種「土法煉鋼」，但都比原本更糟：

1. **回傳堆積配置指標（`Listing 9.8`）**：
   ```cpp
   // ⚠ 錯誤示範（節錄自原書 Listing 9.8）
   const Complex* operator+(const Complex& lhs, const Complex& rhs) {
       // 在堆積上配置記憶體（比堆疊配置慢得多），而且沒有明確擁有者負責 delete！
       Complex* cpx = new Complex(lhs.real + rhs.real, lhs.imag + rhs.imag);
       return cpx;
   }
   // 呼叫端語法變得極不自然，且解除參考後位址遺失，立刻造成記憶體洩漏：
   // Complex c3 = *(c1 + c2);
   ```
   雖然少了一次複製建構，卻換來更昂貴的 `new` 堆積配置、醜陋的 `*(c1 + c2)` 語法，以及無解的記憶體洩漏（碰到連續加法 `*( *(c1 + c2) + c3 )` 更是災難）。

2. **回傳區域變數參考（`Listing 9.9`）**：
   ```cpp
   // ⚠ 錯誤示範（節錄自原書 Listing 9.9）
   const Complex& operator+(const Complex& lhs, const Complex& rhs) {
       Complex cpx(lhs.real + rhs.real, lhs.imag + rhs.imag);
       // ⚠ 致命錯誤：函式結束時 cpx 立刻被銷毀，回傳的是懸空參考（UB）！
       return cpx;
   }
   ```
   這是最危險的陷阱：有時堆疊記憶體剛好還沒被覆寫，程式在測試時「竟然看起來會動」，上線後某天卻突然讀到垃圾值或直接當機（詳見 Mistake 84）。

### 4.3 Solution：直接回傳建構式結果，讓 RVO 與 C++17 接手（Listing 9.10）

> "Rather than attempting to create an object and returning either a pointer (awkward!) or a reference (wrong!), code the constructor so that the compiler can use RVO to eliminate unnecessary temporary objects. Many textbooks demonstrate the create an object and return it pattern, instead of the more elegant and efficient return the creation of an object pattern." — Ch9 §9.3 Mistake 63 / Solution

正確做法既簡單又優雅：直接在 `return` 陳述式內呼叫建構子，不建立多餘的具名區域變數（`Listing 9.10`）：

```cpp
// 正確示範（節錄自原書 Listing 9.10，補上標頭檔）
const Complex operator+(const Complex& lhs, const Complex& rhs) {
    // 直接回傳建構式產生的純右值：讓 RVO（C++17 起為強制複製省略）直接在 c3 空間就地建構
    return Complex(lhs.real + rhs.real, lhs.imag + rhs.imag);
}
```

如此一來，編譯器會把 `main()` 中 `c3` 的記憶體位址當成隱藏參數傳進 `operator+`，直接在 `c3` 的位置上建構出結果物件——完全消除兩次複製建構子呼叫與所有暫時物件，只剩下無可避免的 3 次一般建構（`c1`、`c2`、以及直接落於 `c3` 的結果）。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實測（完整程式碼見 [`m063-rvo-compare.cpp`](code/m063-rvo-compare.cpp) 與 [`m063-bad-ptr-ref.cpp`](code/m063-bad-ptr-ref.cpp)）。這組對照實驗最能清楚看出 **C++14 vs C++20** 以及 **NRVO（具名）vs C++17 強制複製省略（純右值）** 的差別！

**1. C++14 ＋ `-O0 -fno-elide-constructors`：關閉所有複製省略，兩者都完整重現原書的 5 次建構（`x x x y y`）**

```text
$ g++ -std=c++14 -Wall -Wextra -O0 -g -fno-elide-constructors notes/ch09/code/m063-rvo-compare.cpp -o /tmp/m063-14 && /tmp/m063-14
=== 1. Listing 9.7 風格：具名區域變數 return sum (NRVO) ===
x (ctor: -2, 3.3)
x (ctor: 3, -1)
x (ctor: 1, 2.3)
y (copy ctor: 1, 2.3)
y (copy ctor: 1, 2.3)
c3 = (1, 2.3)

=== 2. Listing 9.10 風格：直接回傳建構子 return Complex(...) (RVO / C++17 強制省略) ===
x (ctor: -2, 3.3)
x (ctor: 3, -1)
x (ctor: 1, 2.3)
y (copy ctor: 1, 2.3)
y (copy ctor: 1, 2.3)
c3 = (1, 2.3)
```

**2. C++20 ＋ `-O0 -fno-elide-constructors`：關鍵分水嶺！`return Complex(...)` 受 C++17 強制複製省略保護（僅 3 次、0 複製），而具名 `return sum` 仍被關掉 NRVO（多 1 次 `y`）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fno-elide-constructors notes/ch09/code/m063-rvo-compare.cpp -o /tmp/m063-20-noelide && /tmp/m063-20-noelide
=== 1. Listing 9.7 風格：具名區域變數 return sum (NRVO) ===
x (ctor: -2, 3.3)
x (ctor: 3, -1)
x (ctor: 1, 2.3)
y (copy ctor: 1, 2.3)
c3 = (1, 2.3)

=== 2. Listing 9.10 風格：直接回傳建構子 return Complex(...) (RVO / C++17 強制省略) ===
x (ctor: -2, 3.3)
x (ctor: 3, -1)
x (ctor: 1, 2.3)
c3 = (1, 2.3)
```

**3. C++20 預設 `-O0`（未關省略）：即使在 `-O0`，GCC 仍會同時套用 NRVO 與強制複製省略（兩者皆僅 3 次建構 `x x x`）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m063-rvo-compare.cpp -o /tmp/m063-20 && /tmp/m063-20
=== 1. Listing 9.7 風格：具名區域變數 return sum (NRVO) ===
x (ctor: -2, 3.3)
x (ctor: 3, -1)
x (ctor: 1, 2.3)
c3 = (1, 2.3)

=== 2. Listing 9.10 風格：直接回傳建構子 return Complex(...) (RVO / C++17 強制省略) ===
x (ctor: -2, 3.3)
x (ctor: 3, -1)
x (ctor: 1, 2.3)
c3 = (1, 2.3)
```

**4. 錯誤繞路實測（`Listing 9.8` 指標洩漏與 `Listing 9.9` 懸空參考 UB，開啟 ASan／UBSan）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch09/code/m063-bad-ptr-ref.cpp -o /tmp/m063-ptr && /tmp/m063-ptr
notes/ch09/code/m063-bad-ptr-ref.cpp: In function ‘const Complex& addByRef(const Complex&, const Complex&)’:
notes/ch09/code/m063-bad-ptr-ref.cpp:36:12: warning: reference to local variable ‘cpx’ returned [-Wreturn-local-addr]
   36 |     return cpx;
      |            ^~~
...
=================================================================
==37919==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 16 byte(s) in 1 object(s) allocated from:
    #0 0x7f8bd82b61e7 in operator new(unsigned long)
    #1 0x55bfd05b2409 in addByPtr(Complex const&, Complex const&) notes/ch09/code/m063-bad-ptr-ref.cpp:29
    #2 0x55bfd05b2a86 in main notes/ch09/code/m063-bad-ptr-ref.cpp:50
SUMMARY: AddressSanitizer: 16 byte(s) leaked in 1 allocation(s).
```

再測試 `Listing 9.9`（加上 `-DTEST_DANGLING_REF`），UBSan／ASan 直接抓出懸空參考當機：

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined -DTEST_DANGLING_REF notes/ch09/code/m063-bad-ptr-ref.cpp -o /tmp/m063-ref && ASAN_OPTIONS=detect_stack_use_after_return=1 /tmp/m063-ref
...
=== Listing 9.9：回傳區域變數參考（UB） ===
x (ctor)
notes/ch09/code/m063-bad-ptr-ref.cpp:36:12: runtime error: reference binding to null pointer of type 'const struct Complex'
~ (dtor)
notes/ch09/code/m063-bad-ptr-ref.cpp:13:40: runtime error: member access within null pointer of type 'const struct Complex'
AddressSanitizer:DEADLYSIGNAL
=================================================================
==37927==ERROR: AddressSanitizer: SEGV on unknown address 0x000000000000
```

### 4.5 筆者補充：Modern C++ 的兩大 RVO 陷阱與原書勘誤

*(筆者補充)* 現代 C++（C++11–C++20）寫傳值回傳時，有三個實務上極常踩到的觀念值得特別補上：

1. **不要在現代 C++ 回傳 `const Complex`（傳值回傳不應加 `const`）**：原書 `Listing 9.7` 與 `Listing 9.10` 沿用 Classic C++（Scott Meyers《Effective C++》時代）的習慣，把 `operator+` 回傳型別寫成 `const Complex`，目的是防止有人寫出怪異的 `(a + b) = c;`。但在 **C++11 起**，對傳值回傳加上 `const` 會**阻礙移動語意（move semantics）**——例如執行 `c3 = c1 + c2;`（指派給已存在的物件而非初始化新物件）時，原本能呼叫廉價的 `operator=(Complex&&)`，卻因為 `const` 退化回昂貴的複製指定 `operator=(const Complex&)`！現代寫法應直接回傳非 `const` 的 `Complex`（若真想阻止對右值賦值，可替 `operator=` 加上左值限定符 `Complex& operator=(const Complex&) &;`）。
2. **切勿對回傳的區域變數畫蛇添足寫 `return std::move(sum);`**：許多剛學完 move semantics 的工程師會以為寫 `return std::move(sum);` 比較快，其實**完全相反**——加上 `std::move` 會把回傳運算式從「區域變數名稱」變成「函式呼叫結果」，直接**摧毀編譯器的 NRVO**（從 0 次建構／移動降級成 1 次 move）；若不寫 `std::move`，編譯器會優先嘗試 NRVO（零成本），萬一無法 NRVO，C++11 標準也早已規定編譯器會自動對回傳的區域變數套用隱含移動（implicit move）。
3. **原書小註記／勘誤**：
   - `Listing 9.7`、`9.8`、`9.9`、`9.10` 均省略 `#include <iostream>`。
   - `Listing 9.7` 第 17 行 `Complex c2(3, -1);    q` 結尾多印了一個孤立字母 **`q`**（直接照抄會導致編譯錯誤，本機範例已修正）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 回傳值最佳化（Return Value Optimization, RVO / URVO） | 編譯器將函式直接回傳的未命名暫時物件，就地建構於呼叫端目標記憶體，省略複製與暫時物件 |
| 具名回傳值最佳化（Named Return Value Optimization, NRVO） | 編譯器對函式內回傳的具名區域變數進行就地建構省略（C++17+ 仍屬可選最佳化） |
| 強制複製省略（guaranteed copy elision） | C++17 起標準強制規定純右值（prvalue）直接物化於目標物件，不觸發複製／移動建構子 |
| 純右值（prvalue, pure rvalue） | 如 `Complex(r, i)` 這類不具身分名稱的值運算式，在 C++17 起代表目標物件的初始化方式 |
| 暫時物件（temporary object） | 運算式求值過程中為存放中間結果而短暫建立的無名物件 |
| 懸空參考（dangling reference） | 綁定到生命週期已結束（如函式堆疊框已釋放）物件的參考，存取即為未定義行為（UB） |
| `-fno-elide-constructors` | GCC／Clang 測試旗標，用來停用可選的複製省略（僅供實驗觀察；C++17+ 無法停用強制省略） |

---

## 6. 重點整理

**原書 Recommendations**
- 現今絕大多數編譯器都已實作 RVO，必要時可查閱所使用編譯器的文件確認其支援細節。
- 盡量直接回傳建構式呼叫結果（`return Complex(...)`），而非先在函式體內建立區域變數再回傳，讓程式碼成為最容易套用 RVO（且在 C++17+ 享標準強制保證）的目標。
- 雖然可以從運算子回傳指標，但呼叫端語法雜亂且必須有人承擔 `delete` 責任，得不償失。
- **絕對不可**從運算子或函式回傳區域變數的參考——當呼叫端存取它時，該區域物件早已被銷毀。

**筆者實務補充**
- 在 Modern C++（C++11+）中，傳值回傳應寫非 `const` 型別（`Complex` 而非 `const Complex`），且切忌寫 `return std::move(local);` 以免破壞 NRVO；需要驗證實測效能時，記得區分 C++14 與 C++17+ 強制複製省略的語意差異。

- **See also**：
  - [Mistake 84：Returning pointers or references to local objects](../ch11/m084-returning-pointers-or-references-to-local-objects.md)（更深入探討回傳區域物件指標或參考為何導致未定義行為）
  - [Mistake 1：Failing to use move semantics](../ch02/m001-failing-to-use-move-semantics.md)（當複製省略不適用時，移動語意如何接手降低成本）
  - [Mistake 64：Not returning a reference from copy assignment operators](m064-not-returning-a-reference-from-copy-assignment.md)（對照何時「應該」回傳參考，以及傳值回傳 `operator=` 為何產生多餘暫時物件）
- **所以呢**：剛學完「回傳**新物件**的 `operator+` 必須傳值、不可回傳區域參考」，下一篇 Mistake 64 立刻來看對照組——**修改既有所屬物件的複製指定運算子 `operator=`，為什麼反過來「一定要回傳參考」？**
