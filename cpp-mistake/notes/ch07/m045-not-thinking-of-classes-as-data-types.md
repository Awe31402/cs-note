# Mistake 45：沒有把類別當成資料型別（Not thinking of classes as data types）

> 原書：Ch7 §7.4（Part 3 Classic (premodern) C++ ／ 第 7 章 Establishing the class invariant）｜分類：正確性、可讀性、有效性、效能（原書開頭沒有明寫，內文四項都談到）｜最低標準：C++98；`std::gcd` 要 C++17

`int` 和 `double` 好用，是因為它們直覺：`a + b`、`std::cout << a`，大家一看就懂。原書說，設計類別就是在設計一個新型別，也該這麼好用。反例是一個 `Rational`（有理數）類別：分子分母用 `double`、加法叫 `plus()`、輸出只能印到 `std::cout`、分母可以是 0，還能用 setter 隨時改壞。改寫後用 `int`、`operator+`、`operator<<`，建構子擋掉分母 0。不過實測發現，原書改寫版的 `reduce()` 遇到負數分子會把分母變成負的。

---

## 1. 基本概念

> "Class design is type design; everything that makes a correct and useful type must be considered." — Ch7 §7.4 Mistake 45

| 面向（對應 7.1） | 錯誤設計（Listing 7.3） | 好的設計（Listing 7.4） |
| --- | --- | --- |
| 解釋：資料代表什麼 | `double num, den`：有理數應該是整數比 | `int num, den` |
| 值域：哪些值合法 | 分母可以是 0；setter 可以改壞 | 建構子 `validate(d)`，0 就丟例外；沒有 setter |
| 操作：能做什麼 | `plus()`、`times()`：看不出會不會改到自己 | `operator+`、`operator*`：一定回傳新物件 |
| 通用性：怎麼輸出 | `print()` 寫死 `std::cout` | `operator<<(std::ostream&, …)`：任何串流都行 |
| 封裝 | `gcd`、`reduce` 是 public | 改成 private |

- **不可變（immutable）**：建好之後值不會變。原書認為數字本來就不會變，所以 `Rational` 不該有 setter；也不需要分別取分子、分母的 getter。
- **inline**：定義在類別裡面的函式自動是 inline。原書最後列了 inline 和 out-of-line（定義在類別外）的取捨（4.3）。

---

## 2. 錯誤長什麼樣（全景）

![Rational 改寫前後](figs/m045-class-as-datatype.png)

四列對應四個面向：表示法、不變式、運算介面、輸出和封裝。左邊每一格都是「能用，但很彆扭或會出錯」，右邊是改寫後像內建型別一樣用。

**怎麼認出來**：
- 數學或物理概念的類別，卻用 `add()`、`plus()`、`equals()` 這種名字，而不是運算子。
- `print()`、`display()` 寫死輸出到 `std::cout`。
- 有 getter、setter 對應每一個欄位，包括一改就會破壞不變式的欄位。
- 只在內部用的輔助函式（`gcd`、`reduce`、`normalize`）是 public。

### 2.1 相關語言規則地圖

```text
C++98  運算子多載、friend operator<<、類別內定義的函式是 inline
C++11  explicit 轉換、= delete、constexpr 建構子
C++17  std::gcd／std::lcm（<numeric>，結果非負）；inline 變數
C++20  operator<=> 和自動產生的比較運算子；std::format 可以自訂 formatter
```

---

## 3. 判斷與修正流程

入口：設計一個代表「值」的類別（數字、日期、金額、座標…）

```text
值類別 ->
    欄位型別符合概念嗎？（有理數 = 整數比，不是 double）            ## 4.2
    不變式：建構子擋掉非法值（分母 0）                               ## 4.3
    會變嗎？-> 數字不會變：拿掉 setter，必要時才給 getter            ## 4.2
    運算：意思明確才用運算子（+、*、==）；不要為了「很酷」           ## 4.3
        想讓 2 + r 也能用？-> 非成員（friend）運算子                ## 4.4
    輸出：operator<<(std::ostream&, const T&)，不要寫死 std::cout    ## 4.3
    輔助函式 private
    正規化（約分、符號）要測負數、0、極端值（重點關注）              ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：一個天真的 Rational（Listing 7.3）

> "At first glance, the code looks reasonable, but it contains several bugs disguised as good code." — Ch7 §7.4 Mistake 45 / Problem

```cpp
// 原書 Listing 7.3（⚠ 錯誤示範；註解是筆者加的）
class Rational {
private:
    // 有理數應該是整數比
    double num;
    double den;
public:
    Rational() : num(0), den(1) {}
    Rational(double n, double d) : num(n), den(d) { reduce(); }
    // 分母可以被設成 0
    void setNumerator(double n) { num = n; }
    void setDenominator(double d) { den = d; }
    double getNumerator() { return num; }
    double getDenominator() { return den; }
    // 輔助函式卻是 public
    static int gcd(int a, int b) { return a == 0 ? b : gcd(b % a, a); }
    void reduce() {
        // double 偷偷轉成 int
        int div = gcd(num, den);
        num = (den > 0 ? 1 : -1) * num / div;
        den = abs(den) / div;
    }
    // plus：看不出會不會改到 *this
    Rational plus(const Rational& o) const {
        int n = num * o.den + den * o.num;
        int d = den * o.den;
        return Rational(n, d);
    }
    Rational times(const Rational& o) const {
        int n = num * o.num;
        int d = den * o.den;
        return Rational(n, d);
    }
    // 寫死 std::cout
    void print() { std::cout << num << '/' << den; }
};
int main() {
    Rational r1(1, 3);
    Rational r2(2, 4);
    Rational r3 = r1.plus(r2);
    r3.print();
    std::cout << '\n';
    // 分母 0：沒有任何檢查
    Rational(1, 0);
    return 0;
}
```

### 4.2 Analysis：型別選錯、會變、看不懂、不通用

> "Number theory asserts that the numerator and denominator are integers, not doubles." — Ch7 §7.4 Mistake 45 / Analysis

> "Numbers never change; therefore, a rational number, once constructed, should never change its value (but this depends on the problem being solved)." — Ch7 §7.4 Mistake 45 / Analysis

- `gcd`、`reduce` 是給類別自己用的輔助函式，應該 `private`。
- `plus`、`times` 原本想表示加法和乘法，但名字沒說清楚；使用者要讀原始碼才知道會不會改到 `r1`。
- `print()` 以為只會印到 `std::cout`，「this is a naïve and awkward decision」。

### 4.3 Solution：整數、運算子、`operator<<`（Listing 7.4）

> "This approach allows the developer to use the standard insertion operator to add data to an output stream—just like all built-in data types." — Ch7 §7.4 Mistake 45 / Solution

```cpp
// 原書 Listing 7.4（註解是筆者加的）
class Rational {
private:
    int num;
    int den;
    static int gcd(int a, int b) { return a == 0 ? b : gcd(b % a, a); }
    void reduce();
    // 分母 0 就丟例外
    int validate(int v) {
        return v != 0 ? v : throw
            std::invalid_argument("zero denominator");
    }
public:
    Rational(int n, int d=1) : num(n), den(validate(d)) { reduce(); }
    Rational operator+(const Rational& o) const;
    Rational operator*(const Rational& o) const;
    friend std::ostream& operator<<(std::ostream&, const Rational&);
};
void Rational::reduce() {
    int div = gcd(num, den);
    num = (den > 0 ? 1 : -1) * num / div;
    den = abs(den) / div;
}
Rational Rational::operator+(const Rational& o) const {
    return Rational(num * o.den + den * o.num, den * o.den);
}
Rational Rational::operator*(const Rational& o) const {
    return Rational(num * o.num, den * o.den);
}
// 任何 ostream 都能用：cout、檔案、stringstream
std::ostream& operator<<(std::ostream& out, const Rational& r) {
    out << r.num << '/' << r.den;
    return out;
}
int main() {
    Rational r1(1, 3);
    Rational r2(2, 4);
    std::cout << r1 + r2 << '\n';
    //Rational(1, 0);
    return 0;
}
```

原書最後列了 inline 和 out-of-line 的六點取捨：

| 面向 | inline（定義在類別裡／標頭檔） | out-of-line（定義在 .cpp） |
| --- | --- | --- |
| 效能 | 省掉呼叫成本；用太多會讓程式碼變大、傷指令快取 | 有呼叫成本，但不會讓呼叫點變大 |
| 程式碼大小 | 每個呼叫點都複製一份 | 只有一份 |
| 除錯、維護 | 程式碼散在很多地方，stack trace 比較難看 | 實作集中，好除錯 |
| 編譯相依 | 改了要重編所有 include 它的檔案 | 只重編那個 .cpp |
| 封裝 | 實作細節露在標頭檔 | 實作藏在 .cpp |
| 可讀性 | 適合簡單的函式 | 適合複雜的函式，類別定義保持乾淨 |

> 📝 **筆者註記**：
> - **Listing 7.4 的 `reduce()` 遇到負數分子會出錯**。原書的 `gcd` 用 `%` 遞迴，負數輸入時可能回傳負數：`gcd(-2, 4)` 回傳 -2。於是 `Rational(-2, 4)` 會變成 `num = 1`、`den = 4 / -2 = -2`，印出 **`1/-2`**（4.4）。Listing 7.3 也有同一個 `reduce`。改用 C++17 的 `std::gcd`（保證非負），再另外處理分母的正負號就好。
> - Listing 7.4 的 `operator+` 是成員函式，所以 `r1 + 2` 可以（`2` 會透過 `Rational(int n, int d=1)` 轉成 `Rational`），但 **`2 + r1` 編譯失敗**：`no match for ‘operator+’ (operand types are ‘int’ and ‘Rational’)`。要兩邊都能轉，就改成非成員的 `friend` 函式（[Mistake 69](../ch09/m069-focusing-too-much-on-standalone-operators.md)、[Mistake 72](../ch09/m072-incorrectly-choosing-between-member-and-nonmember-functions.md)）。
> - 分子分母相乘可能溢位（`int` 很快就不夠），實務上要用 `long long` 或先約分再乘。

### 4.4 實測

*(筆者補充)* `notes/ch07/code/m045-naive-rational.cpp`（Listing 7.3，補 `#include` 和輸出標籤，另外示範用 setter 改壞）：

```text
$ g++ -std=c++20 -Wall -Wextra m045-naive-rational.cpp -o x && ./x       # g++ 11.4，零警告
r1.plus(r2) = 5/6
Rational(1, 0) = -1/0
r3 after setDenominator(0) = 5/0
```

`notes/ch07/code/m045-datatype-rational.cpp`（`book_v1` 是 Listing 7.4，只把 `validate` 改成 `static`、`abs` 改成 `std::abs`；`refined` 是筆者版：`std::gcd`、處理正負號、非成員 `friend` 運算子）：

```text
$ g++ -std=c++20 -Wall -Wextra m045-datatype-rational.cpp -o x && ./x    # 零警告
=== 1. 原書 Listing 7.4 ===
r1 + r2 = 5/6
r1 * r2 = 1/6
book_v1::Rational(-2, 4) = 1/-2 (分母意外變負)
捕獲分母為 0 例外: zero denominator

=== 2. 筆者強化版（std::gcd + 對稱運算子 + 任意 ostream）===
b=-1/2, 2 + a=7/3, a * b=-1/6
```

1. **Listing 7.3**：`Rational(1, 0)` 默默建出 `-1/0`；`setDenominator(0)` 把合法的 `5/6` 改成 `5/0`。不變式從建構子和 setter 兩邊都守不住。
2. **Listing 7.4 的負數 bug**：`Rational(-2, 4)` 印 `1/-2`。正確答案是 `-1/2`，筆者版印的就是 `b=-1/2`。
3. **對稱性**：在 `book_v1` 加一行 `2 + book_v1::Rational(1, 3)` 編譯失敗；`book_v1::Rational(1, 3) + 2` 可以，印 `7/3`。筆者版的 `2 + a` 可以。
4. 筆者版的輸出寫進 `std::ostringstream` 再印出來，證明 `operator<<` 不綁 `std::cout`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 有理數（rational number） | 兩個整數的比 p/q，q ≠ 0 |
| 運算子多載（operator overloading） | 讓 `+`、`<<` 等符號作用在自訂型別上 |
| 插入運算子（insertion operator） | `operator<<`，把資料「插入」輸出串流 |
| 不可變（immutable） | 建好之後狀態不再改變 |
| inline 函式 | 編譯器可以把函式本體直接展開在呼叫點；類別內定義的成員函式自動是 inline |
| `std::gcd` | C++17 `<numeric>`，最大公因數，結果非負 |

---

## 6. 重點整理

**原書 Recommendations**
- 實作類別就是設計新資料型別；懂這個概念的人用起來應該很直覺。
- 運算子要真的能表達這個型別上的運算才定義，不要因為「看起來很酷」。
- 資料串流和設計要通用，不要把使用者鎖在單一路徑；讓型別的操作盡量像內建型別。
- 想清楚 inline 和 out-of-line 的取捨，謹慎使用 inline。

**筆者實務補充**
- 原書改寫版的 `reduce()` 遇到負數會把分母變負：自己寫 `gcd` 很容易錯，用 `std::gcd`。
- 成員 `operator+` 只能讓右邊轉型；想要 `2 + r` 也能用，改成非成員 `friend`。
- 值類別的測試至少要有：負數、0、互質、可約分、溢位邊界。俗話：要像 `int` 一樣好用，也要像 `int` 一樣經得起負數。

- **See also**：[7.1](7.1-class-invariants-enforce-proper-class-design.md)（四個本質特徵）、[Mistake 52](../ch08/m052-providing-trivial-mutators.md)（不該有的 setter）、[Mistake 69](../ch09/m069-focusing-too-much-on-standalone-operators.md)、[Mistake 72](../ch09/m072-incorrectly-choosing-between-member-and-nonmember-functions.md)（成員或非成員運算子）。原書本節沒有列 See also。
- **所以呢**：下一篇 [Mistake 46](m046-not-establishing-a-basis-for-methods.md)：找出最小的「基底」操作，其他函式都用它來寫。
