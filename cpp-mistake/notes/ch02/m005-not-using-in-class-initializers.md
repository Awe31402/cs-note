# Mistake 5：沒有用類別內初始化（Not using in-class initializers）

> 原書：Ch2 §2.5（Part 1 Modern C++ ／ 第 2 章 Better modern C++: Classes and types）｜分類：可讀性（略增有效性）｜最低標準：C++11

成員的預設值如果寫在建構子的參數列裡，類別一有好幾個建構子，同一個成員的預設值就會散在好幾個地方。讀的人要一個一個建構子去對，改的人只要漏改一處，不同建構子就會給出不同的預設值。C++11 讓你把預設值直接寫在成員宣告旁邊，**只寫一次**。

---

## 1. 基本概念

> "Each instance variable declared in the class can have a default value assigned to it, either by using the assignment operator or the braced initialization form, called uniform initialization." — Ch2 §2.5 Mistake 5 / Solution

| 寫法 | 名稱 | 例子 | 標準 |
| --- | --- | --- | --- |
| 建構子參數給預設值 | 預設引數（default argument） | `Complex(double r=0, double i=0)` | C++98 |
| 成員初始化列 | member initializer list | `: real(r), imag(i)` | C++98 |
| 宣告時用 `=` | 類別內初始化（in-class initializer） | `double real = 0;` | C++11 |
| 宣告時用 `{}` | 類別內初始化（大括號，禁止窄化） | `double imag{0};` | C++11 |

> "If a constructor is supplied a value for the in-class initialized variable, the supplied value is used for initialization. If no value is provided, the in-class value is used." — Ch2 §2.5 Mistake 5 / Solution

---

## 2. 錯誤長什麼樣（全景）

![建構時，每個成員的初始值從哪裡來](figs/m005-init-priority.png)

每個成員的初始值有三個來源，**由左到右優先**：建構子的初始化列 → 類別內初始化 → 都沒有就是「預設初始化」（`int`、`double` 會是不確定的垃圾值）。類別內初始化就是中間那一格：它是所有建構子共用的「保底值」。

**怎麼認出來**：
- 好幾個建構子的初始化列裡，**同一個成員都寫了同一個常數**（`retries(3)` 出現三次）。
- 建構子參數一長串都有預設值：`Demo(int n=0, double d=1.0, double e=0.0, double f=10.5, bool b=false)`。原書指出這通常也代表類別管太多事、該拆了。
- 某個建構子**漏了**初始化某個成員（最危險：見圖右邊的垃圾值）。

### 2.1 相關語言規則地圖

```text
C++98  預設引數、成員初始化列          ---- Listing 2.9 的寫法
C++11  in-class initializer（= 或 {}）  ---- 本篇主角
C++11  大括號初始化禁止窄化             ---- Mistake 14（uniform initialization）
C++11  委派建構子（delegating ctor）    ---- 另一個讓建構子共用邏輯的方法
C++20  位元欄位（bit-field）也能用 in-class initializer
```

---

## 3. 判斷與修正流程

入口：類別有不只一個建構子，或建構子參數有預設值

```text
看到成員的「預設值」寫在建構子那邊 ->
    這個預設值是不是對所有建構子都一樣？
        是 -> 搬到成員宣告：double real = 0;                       ## 4.3
            建構子還需要那個參數嗎？
                不需要 -> 拿掉參數或拿掉整個建構子（Complex() = default）
        不是 -> 留在各自的初始化列，但仍可用 in-class 給一個保底值
    有沒有哪個建構子沒初始化某個成員？（重點關注）                  ## 4.2、4.4
        有 -> 用 in-class initializer 補上保底值
    用 = 還是 {}？-> 優先 {}，可以擋掉窄化轉換                       ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：預設值寫在建構子參數裡（Listing 2.9）

> "Some of these constructors would default rarely changing values, but the reader might need help determining a given instance variable’s value." — Ch2 §2.5 Mistake 5 / Problem

```cpp
// 原書 Listing 2.9（註解是筆者加的）
class Complex {
private:
    double real;
    double imag;
public:
    // 預設值寫在參數列：一個建構子同時當「預設建構子」「單參數」「雙參數」用
    Complex(double r=0, double i=0) : real(r), imag(i) {}
    double getReal() const { return real; }
    double getImag() const { return imag; }
};
// main：Complex c1; Complex c2(3); Complex c3(-2, -2);
```

原書自己也說這個小例子**沒有錯**，而且很好讀。問題出在規模變大：參數一多，`Demo(int n=0, double d=1.0, …)` 很難一眼看出每個成員的預設值；建構子一多，預設值就會重複出現在好幾個地方。

### 4.2 Analysis：寫越多，越可能不一致

> "If parameters with default values mismatch across two or more constructors, the reader will find it challenging to decide on the proper value for instance variables." — Ch2 §2.5 Mistake 5 / Analysis

*(筆者補充)* 把「不一致」實際做出來：三個建構子各自寫 `retries` 的預設值，其中一個寫成 5。

```cpp
// notes/ch02/code/m005-in-class-init.cpp（節錄）
class Timeout1 {
    int ms;
    int retries;
public:
    Timeout1() : ms(500), retries(3) {}
    // 這裡寫成 5，跟上面不一致（例如某次改需求只改了一個地方）
    explicit Timeout1(int m) : ms(m), retries(5) {}
    Timeout1(int m, int r) : ms(m), retries(r) {}
};
```

```text
Timeout1: 預設 retries=3，只給 ms 時 retries=5      ← 同一個「預設值」有兩種答案
```

編譯器不會警告，因為兩個建構子各自都是合法的。

### 4.3 Solution：把預設值寫在成員宣告上（Listing 2.10）

> "This form prevents ambiguity and automatic narrowing conversions and is more consistent. It is a best practice to use this for initializations." — Ch2 §2.5 Mistake 5 / Solution

```cpp
// 原書 Listing 2.10（註解是筆者加的）
class Complex {
private:
    // 用 = 寫的類別內初始化
    double real = 0;
    // 用 {} 寫的類別內初始化（uniform initialization）
    double imag{0};
public:
    // 沒寫初始化列：real、imag 都用上面的預設值（也可以寫成 = default）
    Complex() {}
    // 初始化列有給值：用給的值，上面的預設值被蓋過
    Complex(double r, double i) : real(r), imag(i) {}
    double getImag() const { return imag; }
};
// main：Complex c1;  // Complex c2(3);  ← 編不過   Complex c3(-2, -2);
```

同樣的手法套到 `Timeout`，預設值只寫一次，不一致就不可能發生：

```cpp
class Timeout2 {
    int ms = 500;
    int retries = 3;
public:
    Timeout2() = default;
    // 只給 ms：retries 自動用 3
    explicit Timeout2(int m) : ms(m) {}
    Timeout2(int m, int r) : ms(m), retries(r) {}
};
```

> 📝 **筆者註記（原書勘誤）**：Listing 2.10 的 ❹ 說 `Complex c2(3);` 編不過是因為 "it is ambiguous which member the value is intended to initialize"。實際原因比較單純：**沒有一個建構子只接一個參數**。
> ```text
> $ g++ -std=c++20 -DONE_ARG m005-in-class-init.cpp       # g++ 11.4
> error: no matching function for call to ‘Complex2::Complex2(int)’
> note: candidate: ‘Complex2::Complex2(double, double)’
> note:   candidate expects 2 arguments, 1 provided
> ```
> 另外，Listing 2.10 把 `getReal()` 拿掉了，跟 Listing 2.9 不對稱，筆者的範例兩個都保留。

### 4.4 實測

```text
$ g++ -std=c++20 -Wall -Wextra m005-in-class-init.cpp -o x && ./x      # g++ 11.4
Complex1: (0,0) (3,0) (-2,-2)
Complex2: (0,0) (-2,-2)
Timeout1: 預設 retries=3，只給 ms 時 retries=5
Timeout2: 預設 retries=3，只給 ms 時 retries=3
```

原書說大括號「禁止窄化」，實測 `=` 和 `{}` 的差別：

```cpp
struct N { int a = 3.7; int b{3.7}; };
```

```text
$ g++ -std=c++20 -Wall -Wextra -DNARROW m005-in-class-init.cpp      # g++ 11.4
error: narrowing conversion of ‘3.7000000000000002e+0’ from ‘double’ to ‘int’ [-Wnarrowing]
```

只有 `int b{3.7}` 那一個報錯；`int a = 3.7` 在 `-Wall -Wextra` 下**連警告都沒有**，`a` 會悄悄變成 3（要加 `-Wconversion` 才會警告）。這就是原書推薦大括號寫法的理由。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 類別內初始化（in-class initializer / default member initializer） | 在成員宣告處給的預設值，所有建構子共用 |
| 成員初始化列（member initializer list） | 建構子 `:` 後面的 `real(r), imag(i)`，優先於類別內初始化 |
| 預設引數（default argument） | 函式參數的預設值，例如 `double r = 0` |
| 預設初始化（default initialization） | 沒有任何初始值時的行為；內建型別是不確定的值 |
| 窄化轉換（narrowing conversion） | 會遺失資訊的隱式轉換，例如 `double` → `int`；`{}` 會拒絕 |
| 統一初始化（uniform initialization） | 用 `{}` 初始化各種型別的寫法（見 Mistake 14） |

---

## 6. 重點整理

**原書 Recommendations**
- 用類別內初始化，把成員的預設值集中在宣告旁邊。
- 只有在寫舊版 C++ 時，才把預設值放在建構子參數列。

**筆者實務補充**
- 類別內初始化是所有建構子的**保底值**：初始化列有寫就用初始化列的，沒寫就用它，永遠不會是垃圾值。
- 優先用 `{}`：`int a = 3.7` 會悄悄截斷，`int b{3.7}` 直接編譯錯誤。俗話：預設值只寫一次，就不會有兩個版本。

- **See also**：[Mistake 14](../ch03/m014-not-using-uniform-initialization.md)（統一初始化）、[Mistake 60](../ch08/m060-failing-to-initialize-all-instance-variables.md)（沒有初始化所有成員）、[Mistake 4](m004-writing-simple-or-hiding-unwanted-supplied-class.md)（`= default`）。原書本節沒有列 See also。
- **所以呢**：成員從一出生就有合理的值；下一篇 [Mistake 6](m006-overusing-index-based-loops.md) 換到迴圈，看怎麼走訪容器才不會差一。
