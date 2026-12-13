# Mistake 98：錯誤地比較浮點數（Wrongly comparing floating-point values）

> 原書：Ch12 §12.8（Part 3 Classic (premodern) C++ ／ 第 12 章 General coding）｜分類：正確性（correctness），微幅影響可讀性（readability）與有效性（effectiveness）｜最低標準：C++98（`std::fabs`；C++11 `std::isfinite`；C++20 `std::bit_cast`）

在數學代數裡 `0.1 + 0.2` 必然等於 `0.3`，`100.0 / 3` 也必然是 `33.333...`；但電腦以有限的二進位位元（IEEE 754）來近似實數，許多看似乾淨的十進位小數根本無法精確儲存。直接拿 `==` 或 `!=` 比較浮點數，常會因為差了極微小的 1 個最低有效位元（1 ULP）就讓條件判斷無聲走錯分支，導致邏輯錯亂甚至無窮迴圈。

---

## 1. 基本概念

- **IEEE 754 雙精度浮點數（binary64，`double`）**：使用 64 個位元表示一個實數——1 位元符號位（sign）、11 位元指數（exponent，偏移量 bias 為 1023）、52 位元尾數（mantissa / significand，含 1 個隱含前導位元，共 53 位元二進位精度，約對應十進位 15–17 位有效數字）。
- **二進位循環小數**：就像十進位無法有限表示 $1/3 = 0.\overline{3}$，二進位無法有限表示分母含 5 因數的十進位小數，例如 $0.1_{10} = 0.0\overline{0011}_2$。存入 `double` 時必須在第 53 位有效位元捨入，因此 `0.1`、`0.2`、`0.3` 在記憶體裡全都只是**近似值**。
- **ULP（Unit in the Last Place）**：在某個浮點數的量級下，相鄰兩個可表示浮點數之間的最小間距。數字越大，1 ULP 的絕對差距也越大（在 `0.3` 附近約 $5.55 \times 10^{-17}$，在 `1e16` 附近則高達 `2.0`）。
- **四種浮點數比較策略比較** *(筆者補充)*：

| 比較策略 | 運算式／作法 | 適用場景 | 盲區與限制 |
| --- | --- | --- | --- |
| 直接相等（本篇錯誤） | `a == b` | 僅限已知精確值（如明確賦值 `0.0` 或哨兵值） | 任何經過四則運算的結果都可能差 1 ULP 而失敗 |
| 純絕對誤差（原書解法） | `std::fabs(a - b) < eps` | 數值量級已知且穩定（如座標、接近 0 的數） | 大數（`1e16`）1 ULP 已大於 `eps`；極小數（`1e-15`）誤差達 100% 卻誤判相等 |
| 純相對誤差 | `std::fabs(a - b) <= rel * max(|a|, |b|)` | 跨越多個數量級的一般物理／科學計算 | 其中一數為 `0.0` 時退化為檢查 `diff <= 0`，極易失敗 |
| 混合絕對＋相對誤差（推薦） | 先判 `a == b` 與 `isfinite`，再用 `abs_eps` 與 `rel_eps * max(|a|, |b|)` | 大多數通用浮點相等檢查（亦安全處理 `Inf`／`NaN`） | 仍須依領域合理選擇 `rel_eps` 與 `abs_eps` |

> "Comparing numbers seems straightforward, but floating-point values should be considered approximate, never precise." — Ch12 §12.8 Mistake 98

---

## 2. 錯誤長什麼樣（全景）

![IEEE 754 binary64 位元結構與浮點容忍區間比較圖](figs/m098-ieee754-bits.png)

- **辨識特徵（code smell）**：
  - 在 `if`、`while` 或單元測試斷言中直接對 `float` / `double` 運算結果使用 `==` 或 `!=`，例如 `if (a + b == 0.3)`、`while (x != 1.0) x += 0.1;`（後者極易變成無窮迴圈）。
  - 編譯器警告：預設與 `-Wall -Wextra` **都不會**警告浮點 `==`；必須額外開啟 `-Wfloat-equal` 才會提示 `comparing floating-point with '==' or '!=' is unsafe`。
  - 除錯時用預設 `std::cout` 印出 `0.1 + 0.2` 與 `0.3`，兩者都會被四捨五入印成 `0.3`，讓人一頭霧水；直到把 `std::setprecision(20)` 打開才驚覺背後根本不同。
- **出事層級**：**執行期（runtime）**（條件判斷靜默走錯分支、迴圈無法終止、單元測試在特定輸入或最佳化層級下偶發失敗）。

### 2.1 相關語言規則地圖

```text
C++98  IEEE 754 binary32/64 & std::fabs       ---- 浮點近似本質與 delta-epsilon 絕對誤差比較
C++98  std::numeric_limits<T>::epsilon()      ---- 1.0 與下一個可表示浮點數的間距（double 約 2.22e-16）
C++11  std::isfinite / std::isnan / nextafter ---- 安全處理 NaN/Inf 與精確檢視 ULP 間距
C++20  std::bit_cast<std::uint64_t>(double)   ---- 無 UB 讀取浮點數底層 64 位元 IEEE 754 表示
```

---

## 3. 判斷與修正流程

入口：在程式或測試中看到對 `float`、`double` 或 `long double` 使用 `==` / `!=`。

```text
看到浮點數比較 a == b（或 a != b）->
    兩個值都未經浮點運算、只做精確賦值檢查（如檢查是否等於字面 0.0）嗎？
        是 -> 直接 == 可接受（若開啟 -Wfloat-equal 需加註理由）
        否（經由加減乘除、三角函式或十進位常數轉換而來）->
            直接 == 會因末位捨入誤差（1 ULP）誤判為 false             ## 4.1 / 4.2
            改用「容忍誤差比較」：
                數值量級固定且遠離極大／極小值嗎？
                    是 -> 可用 delta-epsilon 絕對誤差（close_enough） ## 4.3
                    否（可能涵蓋大數、極小數、0、Inf 或 NaN）->
                        使用「混合絕對＋相對誤差」nearly_equal        ## 4.4 / 4.5
                如果是金額／帳務計算（不允許任何二進位捨入誤差）->
                    根本不該用浮點數，改用整數最小單位（如分）或十進位型別 ## 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：直覺成立的代數等式在浮點世界回傳 `false`（Listing 12.15）

> "Our mathematical intuition might tell us that a divisor divides a number, and the result multiplied by the divisor should yield the original number. Algebra stresses this truth, and most of us adopt it without hesitation. However, this intuition can lead us down the garden path when we come to programming with floating-point numbers." — Ch12 §12.8 Mistake 98 / Problem

原書 `Listing 12.15` 把 `100.0 / 3` 的結果直接拿去跟十進位小數 `33.3333333333` 做 `==` 比較：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 12.15，補上 #include <iostream>）
#include <iostream>

int main() {
    double amount = 100.0 / 3;
    // ⚠ 看似「已經夠多位 3 了」，但精確相等比對結果是 false
    std::cout << (amount == 33.3333333333 ? "true" : "false") << '\n';
    return 0;
}
```

同樣的陷阱在更日常的 `0.1 + 0.2 == 0.3` 上也會立刻現形——即使兩邊看起來都是「有限位十進位小數」，回傳結果依然是 `false`。

### 4.2 Analysis：為什麼二進位浮點數註定只能是近似值

> "Floating-point values are approximations of a minimal set of real numbers. However, going from algebra to programming sets us up for a nasty surprise. What must be remembered is that a floating-point number cannot express most real numbers." — Ch12 §12.8 Mistake 98 / Analysis

實數有無限多個，但 64 位元 `double` 最多只能表現 $2^{64}$ 種位元組合。無論十進位寫再多位的 `33.333333...`，`100.0 / 3` 在 IEEE 754 `double` 裡的實際儲存值是 `33.3333333333333357018...`（尾數在 18 位有效數字時結尾已經變成 `...57`，根本不是 `3`）。

更直觀的例子是 `0.1 + 0.2` 與 `0.3`（詳見 §4.4 實測的原始位元）：
- `0.1` 實際存成 `0.10000000000000000555...`（`0x3fb999999999999a`，微幅偏大）
- `0.2` 實際存成 `0.20000000000000001110...`（`0x3fc999999999999a`，微幅偏大）
- 相加後 `0.1 + 0.2` 成為 `0.30000000000000004441...`（`0x3fd3333333333334`）
- 而常值 `0.3` 本身捨入為 `0.29999999999999998890...`（`0x3fd3333333333333`，微幅偏小）

兩者在底層 64 位元裡**就只差最後 1 個 bit（1 ULP）**，但 `operator==` 逐位元要求完全一致，於是冷冰冰地回傳 `false`。

### 4.3 Solution：改用 Delta-Epsilon「夠接近」比較法（Listing 12.16）

> "Because floating-point numbers are approximations, they cannot be compared using operator==. What is necessary is a comparison that determines how close two approximate values are to each other. The difference between them, if small enough, should be considered equivalent." — Ch12 §12.8 Mistake 98 / Solution

原書 `Listing 12.16` 示範了經典的 delta-epsilon 比較函式：計算兩數之差的絕對值 `std::fabs(value - target)`（避免在意誰大誰小），只要小於給定的極小容忍值 `epsilon` 就視為相等：

```cpp
// 原書 Listing 12.16（補上 <cmath> 與 <iostream>，並改用 std::fabs）
#include <cmath>
#include <iostream>

// 預設 epsilon = 1e-14 適用於一般量級的 64 位元 double；若精度需求較低可傳入較大值
bool close_enough(double value, double target, double epsilon = 1e-14) {
    return std::fabs(value - target) < epsilon;
}

int main() {
    double amount = 100.0 / 3;
    // 目標常數只寫到小數第 10 位，因此此處容忍度放寬到 1e-10
    std::cout << (close_enough(amount, 33.3333333333, 1e-10) ? "true" : "false") << '\n';
    return 0;
}
```

### 4.4 實測（本機編譯執行）

以下以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch12/code/m098-float-eq-bad.cpp`](code/m098-float-eq-bad.cpp) 與 [`notes/ch12/code/m098-float-epsilon.cpp`](code/m098-float-epsilon.cpp)）。

**1. IEEE 754 精確位元與高精度十進位實測（`100.0 / 3` 與 `0.1 + 0.2 != 0.3`）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch12/code/m098-float-eq-bad.cpp -o /tmp/m098-bad && /tmp/m098-bad
[Listing 12.15] (100.0 / 3 == 33.3333333333) -> false
  100.0 / 3 (precision 18): 33.3333333333333357
  100.0 / 3 (precision 20): 33.333333333333335702

[IEEE 754] (0.1 + 0.2 == 0.3) -> false
0.1        | dec(20)=0.10000000000000000555   | hex=0x3fb999999999999a | s=0 exp=1019 frac=0x999999999999a
0.2        | dec(20)=0.2000000000000000111    | hex=0x3fc999999999999a | s=0 exp=1020 frac=0x999999999999a
0.1 + 0.2  | dec(20)=0.30000000000000004441   | hex=0x3fd3333333333334 | s=0 exp=1021 frac=0x3333333333334
0.3        | dec(20)=0.2999999999999999889    | hex=0x3fd3333333333333 | s=0 exp=1021 frac=0x3333333333333
100.0 / 3  | dec(20)=33.333333333333335702    | hex=0x4040aaaaaaaaaaab | s=0 exp=1028 frac=0x0aaaaaaaaaaab
ULP difference between (0.1 + 0.2) and 0.3: 1 ULP
```

**2. 純絕對誤差（原書）vs 混合絕對＋相對誤差（`nearly_equal`）實測**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch12/code/m098-float-epsilon.cpp -o /tmp/m098-good && /tmp/m098-good
[Listing 12.16] close_enough_abs(100.0/3, 33.3333333333, 1e-10) = true
[0.1 + 0.2]     close_enough_abs(0.1 + 0.2, 0.3, 1e-14)         = true

[Large 1e16, 1 ULP apart (diff=2)]
  close_enough_abs(eps=1e-14): false
  nearly_equal(rel=1e-12):     true
[Tiny 1e-15 vs 2e-15 (100% relative diff)]
  close_enough_abs(eps=1e-14): true
  nearly_equal(rel=1e-12, abs=1e-18): false
[Special values]
  close_enough_abs(+inf, +inf): false
  nearly_equal(+inf, +inf):     true
  nearly_equal(NaN, NaN):       false
```

### 4.5 筆者補充：純絕對誤差的三大盲區、金融計算與原書勘誤

*(筆者補充)*

1. **為什麼實務上不能只靠固定絕對誤差（`fabs(a - b) < 1e-14`）**：
   - **大數失靈**：在 `1e16` 附近，相鄰兩個 `double` 之間（1 ULP）已經相差 `2.0`，遠大於 `1e-14`，純絕對誤差退化回跟 `==` 一樣嚴苛。
   - **極小數誤判**：在 `1e-15` 與 `2e-15` 之間，兩者相對誤差高達 100%，但因為 `|a - b| = 1e-15 < 1e-14`，純絕對誤差會錯誤判定兩者「夠接近」。
   - **特殊值 `Inf` 與 `NaN`**：`(+inf) - (+inf)` 的結果是 `NaN`，任何與 `NaN` 的 `<` 比較都為 `false`，因此 `close_enough(+inf, +inf)` 會意外回傳 `false`。在開頭先寫 `if (a == b) return true;` 與 `if (!std::isfinite(a) || !std::isfinite(b)) return false;`，再搭配 `diff <= abs_eps || diff <= rel_eps * std::max(std::fabs(a), std::fabs(b))` 即可一次解決三種盲區。
2. **沒有「萬用 epsilon」且近似相等不具遞移性（transitivity）**：容忍度必須依計算精度與物理單位決定；此外，`nearly_equal(a, b)` 與 `nearly_equal(b, c)` 為真並不保證 `nearly_equal(a, c)` 為真，因此絕不可把近似相等直接拿來當作 `std::unordered_map` 的鍵比較或 `std::sort` 的嚴格弱序（strict weak ordering）。
3. **金額與帳務請勿用二進位浮點數**：這點作者在下一篇 Mistake 99 也會提到——處理貨幣應採用以最小單位（例如「分」）計數的整數型別（`int64_t`）或專用十進位固定小數點函式庫。
4. **原書小註記**：`Listing 12.15` 省略 `#include <iostream>`；`Listing 12.16` 省略 `#include <iostream>` 與 `#include <cmath>`，且直接呼叫未加命名空間限定的 `fabs(...)`（建議寫 `std::fabs(...)`）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| IEEE 754 binary64 | 主流平台 `double` 所採用的 64 位元浮點標準（1 符號＋11 指數＋52 尾數位元） |
| 最低有效位元間距（ULP, Unit in the Last Place） | 在特定數值尺度下，相鄰兩個可表示浮點數之間的最小差距 |
| 絕對誤差（absolute epsilon） | 以固定常數門檻判定兩數差值 `|a - b| < ε` 的比較方式 |
| 相對誤差（relative epsilon） | 依數值本身量級縮放門檻 `|a - b| <= rel * max(|a|, |b|)` 的比較方式 |
| 機器精度（machine epsilon） | `std::numeric_limits<T>::epsilon()`，表示 `1.0` 與下一個可表示浮點數的差值（`double` 約 `2.22e-16`） |

---

## 6. 重點整理

**原書 Recommendations**
- 牢記代數與程式設計雖然相關，但並不完全等價；浮點數本質上永遠是實數的近似值。
- 比較浮點數時不要使用 `operator==`，而應改為比較兩者差值是否小於一個合理選定的極小容忍值（delta-epsilon 方法）。

**筆者實務補充**
- 跨數量級的浮點比對務必結合「絕對誤差（護零）」與「相對誤差（隨量級縮放）」，並先處理 `NaN` 與 `±Inf`；需要抓出漏網之魚時，可在編譯器開啟 `-Wfloat-equal`。

- **See also**：
  - [Mistake 67：Misleading implicit conversion operators](../ch09/m067-misleading-implicit-conversion-operators.md)（物件隱式轉 `double` 參與比較時一樣踩中浮點相等陷阱；註：原書 M67 曾將本篇誤植為 Mistake 99）
  - [Mistake 91：Improperly handling division by zero](m091-improperly-handling-division-by-zero.md)（電腦有限位元數值表示的另一面：整數與浮點除以零差異）
  - [Mistake 99：Floating-point to integer assignment](m099-floating-point-to-integer-assignment.md)（浮點數不只「比較」暗藏陷阱，轉成整數時更要分清四種取整方向）
- **所以呢**：搞懂浮點數是近似值之後，下一個立刻撞到的實務問題就是——**當我們必須把浮點數「轉成整數」時，只會用強制轉型截斷和 `round()` 為什麼還遠遠不夠？** 進入 Mistake 99。
