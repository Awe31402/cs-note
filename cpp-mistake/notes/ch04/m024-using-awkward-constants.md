# Mistake 24：常數寫得很彆扭（Using awkward constants）

> 原書：Ch4 §4.7（Part 1 Modern C++ ／ 第 4 章 Better modern C++: Additional topics）｜分類：可讀性、有效性（某種程度也影響正確性）｜最低標準：C++14（位數分隔符號）；`std::numbers` 要 C++20

`const int SEC_PER_YEAR = 315360000;`：這是一年的秒數嗎？數一數，多了一個 0，大了 10 倍。`const double pi = 3.1415927;`：手打的近似值，比 `double` 能表示的精度差很多。`90 * pi / 180`：只能換算 90 度。現代 C++ 給了三個工具：**位數分隔符號** `31'536'000`、`<numbers>` 裡的 **`std::numbers::pi`**、可以自訂單位的**使用者定義字面值**（`90.0_deg_in_rad`）。

---

## 1. 基本概念

> "The apostrophe separates a constant value into groups that approximate how they are read in books or articles." — Ch4 §4.7 Mistake 24 / Solution

| 工具 | 例子 | 標準 |
| --- | --- | --- |
| 位數分隔符號（digit separator） | `31'536'000`、`0b1111'0000` | C++14 |
| `constexpr` 常數 | `constexpr int N = 10;` | C++11 |
| `std::numbers` 數學常數 | `std::numbers::pi`、`e`、`sqrt2`、`ln2` | C++20 |
| 使用者定義字面值（UDL） | `constexpr double operator""_deg(long double d)` | C++11 |
| 標準庫的字面值 | `1h`、`30min`（`std::chrono_literals`）、`"abc"s` | C++14 |

- **UDL 的參數型別有限制**：浮點字面值（`90.0`）配 `long double`，整數字面值（`90`）配 `unsigned long long`，各要寫一個版本（4.4）。
- 自訂的 UDL 名字**一定要以底線開頭**（`_deg`）；沒有底線的留給標準庫（`s`、`h`、`min`）。

---

## 2. 錯誤長什麼樣（全景）

![常數的五個問題](figs/m024-constants.png)

前三列是原書 Listing 4.16 的問題：位數數錯、手寫近似值、只能換算一種角度。後兩列是筆者補充的：單位只靠變數名字說明（用 `std::chrono` 讓型別帶單位），以及 `const` 和 `constexpr` 怎麼選。

**怎麼認出來**：
- 一長串數字沒有分隔：`315360000`、`0xFFFFFFFF00000000`。
- 程式碼裡手打 `3.14159`、`2.71828`、`1.41421`。
- 變數名字帶單位（`timeout_ms`、`delay_sec`），型別卻只是 `int`。
- 同一個換算公式（`x * pi / 180`）在好幾個地方重複出現。

### 2.1 相關語言規則地圖

```text
C／C++98  #define、const；M_PI 是 POSIX 的，不是標準 C++
C++11     constexpr、使用者定義字面值 operator""
C++14     位數分隔符號 '、二進位字面值 0b、std::chrono_literals、std::string_literals
C++20     <numbers>（std::numbers::pi…）、consteval、std::chrono::days
C++23     operator"" _x（引號和底線之間有空白）的寫法被列為 deprecated（CWG2521）
```

---

## 3. 判斷與修正流程

入口：要定義一個常數

```text
定義常數 ->
    #define？-> 改成 constexpr（有型別、有範圍）
    一長串數字？-> 加 ' 分隔，或寫成算式讓編譯器算（365 * 24 * 60 * 60）  ## 4.4
    數學常數？-> std::numbers::pi 等，不要手打                            ## 4.4
    帶單位？
        時間 -> std::chrono（1h + 30min），型別就是單位                    ## 4.4
        自己的單位 -> 一般函式 deg_to_rad(x)，或 UDL
            寫 UDL？（重點關注）                                          ## 4.4
                整數和浮點各寫一個版本（unsigned long long／long double）
                名字以底線開頭，operator""_deg 中間不要空白
```

---

## 4. 詳細分析

### 4.1 Problem：三個常見的彆扭寫法（Listing 4.16）

> "Traditionally, a #define or a const definition can be used to specify the name and value of a constant or a function, which we use to convert a value from one unit type to another." — Ch4 §4.7 Mistake 24 / Problem

```cpp
// 原書 Listing 4.16（節錄，註解是筆者加的）
// 多了一個 0：大了 10 倍
const int SEC_PER_YEAR = 315360000;
// 手打的近似值
const double pi = 3.1415927;
struct Circle {
    double radius;
    Circle(double r) : radius(r) {}
    // throw()：Mistake 2
    double perimeter() throw() { return 2 * pi * radius; }
    double area() throw() { return pi * radius * radius; }
};
int main() {
    // ...
    // 只能換算 90 度
    double rads = 90 * pi / 180;
    // ...
}
```

### 4.2 Analysis：難數、不準、不能重用

> "The developer had difficulty distinguishing the number of zeros, and an extra one was erroneously added." — Ch4 §4.7 Mistake 24 / Analysis

### 4.3 Solution：分隔符號、`std::numbers`、UDL（Listing 4.17）

> "Rather than the developer creating some approximation, the numbers header defines this value and several others." — Ch4 §4.7 Mistake 24 / Solution

```cpp
// 原書 Listing 4.17（節錄，註解是筆者加的）
// UDL：90.0_deg_in_rad 會呼叫這個函式
constexpr double operator"" _deg_in_rad(long double d) {
    return d * std::numbers::pi / 180;
}
// 位數分隔符號：一眼看出是 3 千 1 百多萬
constexpr int SEC_PER_YEAR = 31'536'000;
struct Circle {
    double radius;
    Circle(double r) : radius(r) {}
    double perimeter() noexcept { return 2 *
        std::numbers::pi * radius; }
    double area() noexcept { return std::numbers::pi * radius * radius; }
};
int main() {
    // ...
    std::cout << "90 degrees is " << 90.0_deg_in_rad << " radians\n";
    // ...
}
```

> 📝 **筆者註記**：
> - `operator"" _deg_in_rad`（引號和 `_` 之間有空白）是舊寫法，C++23 起列為 deprecated（CWG2521），建議寫成 `operator""_deg_in_rad`。本機 g++ 11／clang 14 還不會警告。
> - 原書的 UDL 只有 `long double` 版，所以只能寫 `90.0_deg_in_rad`；寫 `90_deg_in_rad` 會編譯錯誤（4.4）。
> - 一般函式 `deg_to_rad(90)` 一樣清楚、也能 `constexpr`。UDL 適合「數字本身帶單位」的場合（`5_km`、`30_deg`），不是一定要用。

### 4.4 實測

*(筆者補充)* `notes/ch04/code/m024-constants.cpp`：

```text
$ g++ -std=c++20 -Wall -Wextra m024-constants.cpp -o x && ./x      # g++ 11.4，零警告
原書 SEC_PER_YEAR=315360000，正確是 31536000（365*24*60*60=31536000）
pi_book          = 3.1415926999999999
std::numbers::pi = 3.1415926535897931
差 = 4.641020678874952e-08
半徑 6371 km 的圓周差 = 0.591359 公尺
90.0_deg_in_rad = 1.5708  deg_to_rad(45) = 0.785398
1h + 30min + 15s = 5415 秒
一年（365 天）= 31536000 秒
0b1111'0000 = 240
```

1. **讓編譯器算**：`constexpr int SEC_PER_YEAR_CALC = 365 * 24 * 60 * 60;` 加上 `static_assert(SEC_PER_YEAR == SEC_PER_YEAR_CALC);`，打錯一個 0 就編譯失敗。這比分隔符號更不容易出錯。
2. **pi 的誤差**：原書的 `3.1415927` 差了約 4.6×10⁻⁸。看起來很小，但拿來算地球周長，就差了 0.59 公尺。
3. **UDL 只接浮點**：

```text
$ g++ -std=c++20 -DINT_LITERAL m024-constants.cpp      # 90_deg_in_rad
error: unable to find numeric literal operator ‘operator""_deg_in_rad’
```

加上 `constexpr double operator""_deg_in_rad(unsigned long long d)` 這個多載後就能編譯（`-DINT_OVERLOAD`）。

4. **底線**：自訂 UDL 沒有底線開頭（`operator""deg`）時，g++ 會警告 `literal operator suffixes not preceded by ‘_’ are reserved for future standardization`。
5. **`std::chrono`**：`1h + 30min + 15s` 型別本身就帶單位，換算由函式庫負責。原書 Recommendations 也推薦參考它。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 位數分隔符號（digit separator） | 數字中間的 `'`，只是方便閱讀，不影響值，C++14 |
| `constexpr` | 保證在編譯期就能算出來的常數或函式 |
| `std::numbers` | C++20 `<numbers>`，提供 `pi`、`e` 等數學常數 |
| 使用者定義字面值（UDL） | `operator""_suffix`，讓 `90.0_deg` 這種寫法呼叫自訂函式 |
| `std::chrono_literals` | 標準庫的時間字面值：`1h`、`30min`、`15s`、`100ms` |
| `static_assert` | 編譯期的斷言，條件不成立就編譯失敗 |

---

## 6. 重點整理

**原書 Recommendations**
- 長串數字用位數分隔符號分組。
- 用 `operator""` 做單位換算；任何型別都能定義字面值。`std::chrono` 的 minutes、hours 是強型別的好例子。
- 用 `<numbers>` 裡的常數，拿到系統上最好的近似值。

**筆者實務補充**
- 能讓編譯器算就讓它算：`365 * 24 * 60 * 60` 加 `static_assert`，比自己數 0 可靠。
- 原書的 UDL 只接 `90.0`，要接 `90` 得再寫 `unsigned long long` 版；寫法用 `operator""_x`（不空白）。
- 一般 `constexpr` 函式 `deg_to_rad(x)` 也很好；時間一律用 `std::chrono`。俗話：數字會騙人，單位不會。

- **See also**：[Mistake 2](../ch02/m002-using-empty-exception-specifications.md)（`throw()` → `noexcept`）、[Mistake 19](m019-using-global-namespace-enums.md)（用 `enum class` 命名一組常數）。原書本節沒有列 See also。
- **所以呢**：下一篇 [Mistake 25](m025-writing-pattern-matching-code.md) 是第 4 章最後一篇：手寫字串比對 vs 正規表示式。
