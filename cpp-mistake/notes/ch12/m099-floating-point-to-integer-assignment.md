# Mistake 99：浮點數指派給整數的轉換陷阱（Floating-point to integer assignment）

> 原書：Ch12 §12.9（Part 3 Classic (premodern) C++ ／ 第 12 章 General coding）｜分類：正確性（correctness）｜最低標準：C++98（`static_cast<int>`、`std::floor`、`std::ceil`；`std::trunc`、`std::round`、`std::lround` 與 `{}` 窄化檢查始於 **C++11**）

把 `double` 直接指定或強轉成 `int`，看起來只是「把小數點後面切掉」，但這個隱式截斷在正數與負數上表現出完全不同的語意：正數往下掉、負數反而往上飄（朝 0 移動）。如果沒針對問題本質選對 `trunc`、`floor`、`ceil` 或 `round`／`lround`，不是紙箱少算一個、帳務扣款少扣一塊，就是在負數邊界默默算出錯答案——甚至超出整數範圍直接觸發未定義行為。

---

## 1. 基本概念

- **隱式窄化轉換（implicit narrowing conversion）**：在 C++ 中，`int n = 3.9;` 是合法語法，預設 `-Wall -Wextra` 下甚至**完全不警告**，編譯器會默默捨棄小數部分（朝 0 截斷）。C++11 引入的大括號初始化（`int n{3.9};`）則會將浮點轉整數視為禁止的窄化轉換。
- **四種浮點取整函式的方向與型別比較**：

| 轉換方式 | 移動方向 | `+3.14` | `+1.5` | `-1.5` | `-3.14` | 回傳型別 | 典型應用場景 |
| --- | --- | :---: | :---: | :---: | :---: | --- | --- |
| `static_cast<int>(v)` / `std::trunc(v)` | **朝 0 截斷**（toward $0$） | `3` | `1` | `-1` | `-3` | `int` / `double` | 實歲年齡（3.14 歲算 3 歲） |
| `std::floor(v)` | **朝負無窮**（toward $-\infty$） | `3` | `1` | `-2` | `-4` | `double` | 滿盒包裝數、還清負債 `-$3.14` 需提領 `-$4` |
| `std::ceil(v)` | **朝正無窮**（toward $+\infty$） | `4` | `2` | `-1` | `-3` | `double` | 紙箱／油漆桶數量（3.14 箱需備 4 個箱子） |
| `std::round(v)` / `std::lround(v)` | **最近整數**（`.5` **遠離 0**） | `3` | `2` | `-2` | `-3` | `double` / `long` | 成績四捨五入（89.6 分進為 90 分） |

> "Beyond the typical truncation and rounding, two additional functions must be considered when transforming a floating-point value into an integer." — Ch12 §12.9 Mistake 99 / Solution

---

## 2. 錯誤長什麼樣（全景）

![四種浮點轉整數方向的數線比較圖](figs/m099-rounding-directions.png)

- **辨識特徵（code smell）**：
  - 直接寫 `int n = d;` 或只依賴 `static_cast<int>(d)` 與 `std::round(d)` 處理所有業務邏輯，卻為了補救邊界再手寫一堆 `if (d > int(d)) ++n;` 或 `if (d < 0) ...` 的補丁程式碼。
  - 把 `trunc`（朝 0）誤當成 `floor`（朝 $-\infty$）——正數測試全部通過，一進負數馬上算錯（`-3.14` 截斷變 `-3`，floor 才是 `-4`）。
  - 誤以為 `std::round(v)`、`std::floor(v)`、`std::ceil(v)` 回傳整數型別，實際上它們回傳的仍是 `double`（例如 `std::ceil(-0.5)` 會回傳 `-0.0`），指派給 `int` 時仍存在一次浮點轉整數窄化。
  - 編譯器警告：預設與 `-Wall -Wextra` **不警告** `int x = neg;`；必須加上 `-Wconversion`（或 `-Wfloat-conversion`）才會看到 `conversion from 'double' to 'int' may change value`。若改用大括號 `int x{neg};`，`clang++` 直接報編譯錯誤，`g++` 需加 `-Werror=narrowing` 升級為錯誤。
  - Sanitizer 訊息：若浮點值超過目標整數可表示範圍（例如 `static_cast<int>(1e20)`），屬未定義行為，`clang++ -fsanitize=undefined` 或 `g++ -fsanitize=undefined,float-cast-overflow` 會立刻回報 `runtime error: 1e+20 is outside the range of representable values of type 'int'`。
- **出事層級**：**執行期（runtime）**（邏輯 off-by-one、負數方向算錯、溢位 UB；搭配 `-Wconversion` 或 `{}` 可提前在編譯期攔截無意截斷）。

### 2.1 相關語言規則地圖

```text
C++98  [conv.fpint] / static_cast<int>        ---- 浮點轉整數永遠「朝 0 截斷」；超出目標範圍即 UB
C++98  std::floor / std::ceil (<cmath>)       ---- 朝 -∞ 與朝 +∞ 取整（注意回傳型別仍為浮點數）
C++11  std::trunc / std::round / std::lround  ---- 明確朝 0 截斷與四捨五入（lround/llround 直接回傳整數）
C++11  list-initialization narrowing { }      ---- 禁止浮點對整數的隱式窄化轉換（編譯期防護）
```

---

## 3. 判斷與修正流程

入口：需要把 `float` / `double` 轉成整數（或看到 `int n = d;` / `static_cast<int>(d)`）。

```text
要把浮點數 v 轉成整數 ->
    這是「無意間」把 double 塞進 int 嗎？
        是 -> 開啟 -Wconversion 或改用大括號初始化 {v} 讓編譯器擋下    ## 4.4 / 4.5
        否（明確需要轉為整數）-> 先問：v 可能是負數嗎？小數部分在業務上代表什麼？
            直接捨去小數、永遠向 0 靠攏（如年齡）->
                使用 std::trunc(v) 或明確 static_cast<int>(v)           ## 4.1 / 4.3
            只要有不足 1 的餘數就必須進位（如紙箱、油漆桶，永遠朝 +∞）->
                使用 std::ceil(v)                                       ## 4.2 / 4.3
            必須向下取整至不超過 v 的最大整數（如滿盒數、負債扣款，永遠朝 -∞）->
                使用 std::floor(v)                                      ## 4.2 / 4.3
            四捨五入到最近整數（.5 遠離 0，如成績）->
                若直接需要整數型別，優先用 std::lround / std::llround   ## 4.3 / 4.4 / 4.5
    轉換前確認：v 是否可能為 NaN、±Inf 或超出目標整數範圍？
        可能 -> 必須先做邊界檢查，否則轉成 int 屬 UB（float-cast-overflow）## 4.4 / 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：只知道截斷與四捨五入，涵蓋不了所有情境（Listing 12.17）

> "Many students are taught about the round function and, by implication, that conversion between floating-point and integer values should always be used. They may also be taught about truncation using a cast. These two approaches certainly will convert a floating-point value to an integer, but they do not represent all possibilities or necessarily the best ones." — Ch12 §12.9 Mistake 99 / Problem

原書 `Listing 12.17` 示範了許多開發者唯二會用到的兩種轉換：`static_cast<int>`（截斷）與 `round`（四捨五入）：

```cpp
// 節錄自原書 Listing 12.17（補上標頭檔並改用範圍迴圈避免 -Wsign-compare）
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

int main() {
    std::vector<double> values = {3.14, 2.71, 1.5, -1.5, -2.71, -3.14};
    std::cout << "value trunc round\n";
    for (double v : values) {
        std::cout << std::setw(5) << v
                  << std::setw(6) << static_cast<int>(v) // 朝 0 截斷
                  << std::setw(6) << std::round(v)       // 四捨五入（回傳 double）
                  << '\n';
    }
    return 0;
}
```

### 4.2 Analysis：只靠這兩種函式，遇到包裝箱與負債問題立刻破功

> "For example, if we were computing the number of packing boxes needed to move 3.14 items, these conversion functions would not return the correct value of 4. Flipping the sign of the problem, if −$3.14 were a balance (that is, this amount is owed), what action would need to be taken on an account to cover the debt?" — Ch12 §12.9 Mistake 99 / Analysis

看這兩個極常見的實務例子就能明白為什麼只有 `trunc` 與 `round` 遠遠不夠：
1. **搬運 3.14 箱份量的物品需要幾個紙箱？** `trunc(3.14)` 與 `round(3.14)` 都回傳 `3`，剩下 `0.14` 箱沒地方裝——正確答案必須是 `4`。
2. **帳戶欠款 `-$3.14` 需要提領多少整數金額才能清償？** `trunc(-3.14)` 與 `round(-3.14)` 都回傳 `-3`，還差 `$0.14` 沒還清——正確動作必須是 `-4`（多出的 `$0.86` 再找零）。

若硬是用 `trunc` 或 `round` 去硬湊，就得額外補寫一堆判斷小數部分與正負號的條件式，既難讀又容易在邊界寫錯。

### 4.3 Solution：依「數線移動方向」選對四個函式之一（Listing 12.18）

> "Truncation should be thought of as truncation toward zero. This addition means that when the fractional part of the value is chopped off, the resulting value moves in a particular direction. Whatever the initial value, when the fractional part is removed, the result is closer to zero than before." — Ch12 §12.9 Mistake 99 / Solution

原書強調在思考浮點轉整數時，**絕不能只看正數，一定要同時把負數放上數線觀察移動方向**：
- **截斷（`static_cast<int>`／`std::trunc`）**：永遠**朝 0 移動**。正數變小（`3.14 → 3`），負數反而變大（`-3.14 → -3`）。
- **地板函式（`std::floor`）**：永遠**朝 $-\infty$ 移動**。正數看似和截斷相同（`3.14 → 3`），負數則往更負的方向走（`-3.14 → -4`），正好解掉負債清償問題。
- **天花板函式（`std::ceil`）**：永遠**朝 $+\infty$ 移動**。只要有一丁點正向小數就進位（`3.14 → 4`），負數則往 0 靠（`-3.14 → -3`），正好解掉紙箱與油漆桶問題。
- **四捨五入（`std::round`／`std::lround`）**：移向最近整數；正好 `.5` 時一律**遠離 0**（`+1.5 → +2`、`-1.5 → -2`）。

```cpp
// 對照原書 Listing 12.18（改用 std:: 限定名稱與範圍迴圈）
for (double v : values) {
    std::cout << std::setw(6) << v
              << std::setw(6) << static_cast<int>(v) // 朝 0
              << std::setw(7) << std::floor(v)       // 朝 -∞
              << std::setw(7) << std::round(v)       // 最近整數（.5 遠離 0）
              << std::setw(7) << std::lround(v)      // 直接回傳 long 整數
              << std::setw(7) << std::ceil(v)        // 朝 +∞
              << '\n';
}
```

### 4.4 實測（本機編譯執行）

以下以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 與 `clang++ 14.0.0` 實際編譯執行（完整程式碼見 [`notes/ch12/code/m099-trunc-vs-all.cpp`](code/m099-trunc-vs-all.cpp) 與 [`notes/ch12/code/m099-narrowing-warn.cpp`](code/m099-narrowing-warn.cpp)）。

**1. 四種取整方式完整輸出（含 `std::lround` 與 `-0.0` 觀察）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch12/code/m099-trunc-vs-all.cpp -o /tmp/m099-all && /tmp/m099-all
 value  cast  trunc  floor  round lround   ceil
  3.14     3      3      3      3      3      4
  2.71     2      2      2      3      3      3
   1.5     1      1      1      2      2      2
  -1.5    -1     -1     -2     -2     -2     -1
 -2.71    -2     -2     -3     -3     -3     -2
 -3.14    -3     -3     -4     -3     -3     -3

[Real-world cases]
Packing boxes for 3.14 loads (ceil):   4
Account withdrawal for -$3.14 (floor): -4
std::ceil(-0.5) returns double:        -0
```

**2. 隱式截斷：`-Wall -Wextra` 靜默放行，加 `-Wconversion` 才抓出 `int = neg` 與 `int = std::round(neg)`**

```text
$ g++ -std=c++20 -Wall -Wextra -Wconversion -O0 -g notes/ch12/code/m099-narrowing-warn.cpp -o /tmp/m099-nw2 && /tmp/m099-nw2
notes/ch12/code/m099-narrowing-warn.cpp: In function ‘int main()’:
notes/ch12/code/m099-narrowing-warn.cpp:9:26: warning: conversion from ‘double’ to ‘int’ may change value [-Wfloat-conversion]
    9 |     int implicit_trunc = neg;
      |                          ^~~
notes/ch12/code/m099-narrowing-warn.cpp:13:32: warning: conversion from ‘double’ to ‘int’ may change value [-Wfloat-conversion]
   13 |     int from_round = std::round(neg);
      |                      ~~~~~~~~~~^~~~~
implicit double(-3.9) -> int: -3
std::round(-3.9) -> int:      -4
std::lround(-3.9) -> long:    -4
```

**3. 大括號窄化檢查 `{neg}`：`clang++` 直接報錯，`g++` 需搭配 `-Werror=narrowing`**

```text
$ clang++ -std=c++20 -Wall -Wextra -DTEST_NARROWING notes/ch12/code/m099-narrowing-warn.cpp -o /tmp/m099-c
notes/ch12/code/m099-narrowing-warn.cpp:21:16: error: type 'double' cannot be narrowed to 'int' in initializer list [-Wc++11-narrowing]
    int braced{neg};
               ^~~
1 error generated.

$ g++ -std=c++20 -Wall -Wextra -Werror=narrowing -DTEST_NARROWING notes/ch12/code/m099-narrowing-warn.cpp -o /tmp/m099-nw3
notes/ch12/code/m099-narrowing-warn.cpp:21:16: error: narrowing conversion of ‘neg’ from ‘double’ to ‘int’ [-Werror=narrowing]
   21 |     int braced{neg};
      |                ^~~
```

**4. 超出 `int` 範圍的浮點轉換屬 UB（`float-cast-overflow`）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=undefined,float-cast-overflow -DTEST_OVERFLOW_UB notes/ch12/code/m099-narrowing-warn.cpp -o /tmp/m099-ubg && /tmp/m099-ubg
implicit double(-3.9) -> int: -3
std::round(-3.9) -> int:      -4
std::lround(-3.9) -> long:    -4
notes/ch12/code/m099-narrowing-warn.cpp:28:32: runtime error: 1e+20 is outside the range of representable values of type 'int'
static_cast<int>(1e20): -2147483648
```

### 4.5 筆者補充：`std::round` vs `std::lround`、溢位 UB 與原書勘誤

*(筆者補充)*

1. **`std::round` 回傳 `double`，真正要整數優先看 `std::lround` / `std::llround`**：如 §4.4 第 2 項實測所示，`int from_round = std::round(neg);` 仍會觸發 `-Wfloat-conversion`，因為 `std::round` 回傳型別依然是 `double`（這也是為什麼 `std::ceil(-0.5)` 會印出 `-0`）；C++11 提供的 `std::lround`（回傳 `long`）與 `std::llround`（回傳 `long long`）可直接產出整數，且能避免多一次無意義的浮點轉整數警告。
2. **超出整數範圍屬未定義行為（`[conv.fpint]/1`）**：把 `1e20`、`NaN` 或 `Inf` 轉成 `int` 不是飽和（saturating）也不是單純取模，而是標準明定的 UB（x86-64 上常表現為 `INT_MIN = -2147483648`，ARM64 則可能飽和為 `INT_MAX`）。而且注意在 `g++ 11.4` 下，`-fsanitize=undefined` 預設**不含** `float-cast-overflow`，必須顯式加上 `-fsanitize=undefined,float-cast-overflow`（`clang++ 14` 則預設包含）。
3. **金融計算與銀行家捨入（round half to even）**：若希望大量統計數據的捨入偏差互相抵銷，C++11 的 `std::nearbyint` / `std::lrint` 預設採用 IEEE 754 的「四捨六入五成雙（round to nearest, ties to even）」，比 `std::round` 的「逢 5 遠離 0」更無偏。
4. **原書小註記／勘誤**：
   - `Listing 12.17` 與 `Listing 12.18` 皆省略 `<iostream>`、`<vector>`、`<iomanip>`、`<cmath>`，呼叫未限定的 `round(v)`，且 `for (int i = 0; i < values.size(); ++i)` 會觸發 `-Wsign-compare`。
   - `Solution` 正文描述 `round` 時寫道 `"at exactly one-half, the tie is broken by moving to the higher value"`，但 C++ 的 `std::round` 實際上是**遠離 0（away from zero）**而非一律往較高值（$+\infty$）移動——這點從原書 `Listing 12.18` 自己的輸出 `-1.5 → -2`（往較小值移動）即可直接驗證。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 朝 0 截斷（truncation toward zero） | 直接移除小數部分使數值靠近 0 的轉換（`static_cast<int>` 與 `std::trunc`） |
| 地板／天花板函式（`std::floor` / `std::ceil`） | 分別朝 $-\infty$ 與 $+\infty$ 取最接近整數的數學函式（回傳浮點型別） |
| 窄化轉換（narrowing conversion） | 可能遺失精度或數值資訊的型別轉換，在 C++11 `{}` 初始化中會被禁止 |
| 浮點轉整數溢位（`float-cast-overflow`） | 浮點數值超出目標整數型別可表示範圍時觸發的未定義行為 |
| 切香腸攻擊（salami slicing） | 原書提及的金融舞弊手法，利用系統將零碎小數截斷的差額長期累積謀取不法利益 |

---

## 6. 重點整理

**原書 Recommendations**
- 先徹底理解你要解決的真實問題，以及「小數部分存在」在該領域代表什麼涵義。
- 依照問題本質選對浮點轉整數的函式，而非只會用截斷或四捨五入再去硬補條件邏輯。
- 以「朝 $-\infty$（`floor`）、朝 $+\infty$（`ceil`）、朝 $0$（`trunc`）」的數線移動方向來記憶這些函式，並始終把正負數一起納入考量。

**筆者實務補充**
- 開啟 `-Wconversion` 攔截無心的隱式浮點截斷，用 `{}` 防止窄化初始化；需要整數結果時優先考慮 `std::lround`／`std::llround`，並在轉換不受信任的浮點輸入前先檢查範圍以避免 UB。

- **See also**：
  - [Mistake 14：Not using uniform initialization](../ch03/m014-not-using-uniform-initialization.md)（C++11 大括號初始化 `{}` 如何在編譯期擋下窄化轉換）
  - [Mistake 31：Using C-style casts](../ch05/m031-using-c-style-casts.md)（明確以 `static_cast` 取代 C 風格強轉表達截斷意圖）
  - [Mistake 98：Wrongly comparing floating-point values](m098-wrongly-comparing-floating-point-values.md)（浮點近似值的比較原則）
  - [Mistake 100：Ignoring compiler warnings](m100-ignoring-compiler-warnings.md)（為什麼預設編譯放過 `-Wconversion` 這類危險警訊，以及如何建立完整警告防線）
- **所以呢**：剛才我們親眼看到 `int x = -3.9;` 在預設 `-Wall -Wextra` 下竟一句話都不吭——最後一篇、也是全書壓軸的 **Mistake 100**，要談的正是這個貫穿所有錯誤的終極防線：**不要忽視編譯器警告！**
