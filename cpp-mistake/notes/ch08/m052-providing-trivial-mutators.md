# Mistake 52：提供無驗證的平凡修改器（Providing trivial mutators）

> 原書：Ch8 §8.3（Part 3 Classic (premodern) C++ ／ 第 8 章 Maintaining the class invariant）｜分類：正確性（correctness，核心）／有效性（effectiveness，次要）｜最低標準：C++98

替每個私有成員變數隨手寫一個直接賦值的 `setX()` 修改器（mutator），看似照著舊教材做了封裝，實際上卻給了呼叫端一把「不受任何限制直接破壞物件狀態」的後門鑰匙。一旦非法數值（例如負的半徑）長驅直入，建構子辛苦建立的類別不變式（class invariant）瞬間瓦解，物件進入矛盾狀態甚至引爆後續的未定義行為（undefined behavior, UB）。

---

## 1. 基本概念

- **修改器（mutator / setter）**：負責修改物件內部狀態的公開成員函式。既然建構子的職責是「建立」類別不變式，修改器的職責就是「在每次狀態變更時繼續維護」這個不變式，絕不能只是把參數原封不動塞進欄位。
- **不可變性（immutability）**：如果一個屬性在物件建立後本質上不該改變（例如不同半徑就該是另一個圓），最安全、最乾淨的做法就是**根本不提供修改器**——少了修改入口，就少了破壞不變式的可能。
- **知識重複（knowledge duplication）與 DRY 原則（Don't Repeat Yourself）**：DRY 的核心並不是機械地消滅重複的程式碼行數，而是避免「同一條業務規則或合法範圍知識」散落在建構子與修改器兩處。一旦規則分散，日後調整邊界條件時極易只改一邊、漏改另一邊，導致同一個類別對同一條不變式有兩套標準。
- **四種修改器設計模式比較**：

| 設計方式 | 不變式保障 | 知識重複風險 | 物件可變性 | 評價 |
| --- | --- | --- | --- | --- |
| 無驗證平凡修改器（Listing 8.3） | **無**（接受任意非法值） | 無（因為根本沒驗證） | 全面可變 | **反模式**：直接破壞類別不變式 |
| 建構子與修改器各自手寫 `if` 驗證（Listing 8.4） | 有（目前一致） | **高**（合法範圍寫了兩份，易分歧） | 仍全面可變 | 過渡寫法：違反 DRY，尚未檢視是否該可變 |
| 單一 `private static` 驗證函式＋必要修改器（Listing 8.5） | **強**（單一守門點，異常即拒） | **零**（單一真理來源） | 僅必要欄位可變 | **可變物件的標準解法** |
| 單一驗證函式＋完全移除修改器（不可變設計） | **最強**（出生即合法，終生不變） | **零** | 不可變（需新值就建新物件） | **預設首選**：盡可能減少可變狀態 |

> "While trivial accessors are distracting but relatively harmless, trivial mutators may be dangerous. A mutator is responsible for maintaining the class invariant that the constructor established. Any wrong value introduced into a class will render the instance inconsistent and possibly contribute to undefined behavior." — Ch8 §8.3 Mistake 52 / Analysis

---

## 2. 錯誤長什麼樣（全景）

![Mistake 52：修改器設計的三階段演進（Listing 8.3 → 8.4 → 8.5）](figs/m052-mutator-evolution.png)

- **辨識特徵（code smell）**：
  - 類別裡充斥 `void setFoo(T f) { foo = f; }` 這種一行直接賦值、沒有任何範圍檢查的平凡修改器。
  - 類別明明表達一個值物件（value object，如 `Circle`、`Point`、`Date`），卻把所有成員變數都設計成可任意修改，而不思考「是否該建新物件」。
  - 建構子與 `setFoo()` 裡面貼了兩份幾乎一樣的 `if (val < 0) throw ...;` 驗證程式碼（知識重複）。
  - 編譯器警告：平凡修改器在語法上完全合法，`-Wall -Wextra` 與 sanitizer 都**不會發出任何警告**，錯誤會以「邏輯狀態錯亂」的形式潛伏到後續運算才爆發。
- **出事層級**：**執行期（runtime）**（非法數值悄悄污染物件狀態，造成錯誤結果或 UB）與**維護期（maintenance）**（驗證規則重複導致日後修改分歧、過多無用 setter 稀釋類別核心介面）。

### 2.1 相關語言規則地圖

```text
C++98  成員初始化清單（member initializer list）---- 在進入建構子本體前直接用 validateRadius(r) 完成初始化
C++98  private static 輔助驗證函式              ---- 不依賴 this（避免誤讀未初始化成員），供建構子與修改器共用
C++98  <stdexcept>（std::invalid_argument）     ---- 標準例外型別，用來在參數違反不變式時立刻通知呼叫端
C++11  delegating constructors / explicit       ---- 進一步避免重複初始化與意外隱式轉型（搭配 Mistake 68）
C++11  std::isfinite（<cmath>）                 ---- 浮點數驗證可額外擋下 NaN 與 ±Infinity（筆者補充）
```

---

## 3. 判斷與修正流程

入口：在設計類別或 code review 時，看到一個 `setX()` 修改器，或考慮替某個實例變數新增修改器。

```text
步驟 1：先問「這個實例變數在建構之後真的需要被修改嗎？」
    不需要（多數情境，例如不同半徑代表不同的圓）->
        直接不要寫 mutator（若已存在就移除），改由呼叫端建立新物件              ## 4.2 / 4.3
    確實需要可變 ->
        步驟 2：定義這個變數在類別不變式下的合法值範圍（例如 radius >= 0）       ## 4.1 / 4.2
            將驗證邏輯抽成單一 private static 輔助函式（例如 validateRadius）    ## 4.3
                輸入不合法時怎麼處理？
                    專案允許例外（預設首選）-> 拋出 std::invalid_argument        ## 4.3 / 4.4
                    專案禁用例外 -> 忽略無效修改（注意：建構子無法只靠忽略，
                                   必須另採工廠函式或錯誤碼，詳見 §4.2／§4.5）    ## 4.2 / 4.5
                建構子（成員初始化清單）與 mutator 一律呼叫同一個驗證函式        ## 4.3 / 4.4
                （浮點數欄位額外注意 NaN／Inf 邊界與 0 是否合法）                ## 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：無驗證修改器帶來的三大問題（Listing 8.3）

> "Trivial mutators significantly affect correctness by permitting unrestricted modification of instance variables. Clients should not be responsible for knowing a variable’s proper range of values. The class must maintain this part of the class invariant and alert the client of improper values." — Ch8 §8.3 Mistake 52 / Problem

原書 `Listing 8.3` 示範了教科書最常見、也最危險的寫法：`Circle` 類別直接替 `radius` 寫了無檢查的 `setRadius()`，結果 `c1.setRadius(-1)` 毫不費力就把一個合法的圓改成了半徑為 `-1` 的畸形物件：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 8.3，補上 #include <iostream> 以便編譯）
#include <iostream>

class Circle {
private:
    double radius;
public:
    Circle() : radius(1) {}
    // ⚠ 建構子同樣沒有驗證輸入值
    Circle(double radius) : radius(radius) {}
    double getRadius() { return radius; }
    // ⚠ 關鍵錯誤：無任何範圍檢查，直接把任意數值寫入成員變數
    void setRadius(double radius) { this->radius = radius; }
};

int main() {
    Circle c1(2);
    std::cout << c1.getRadius() << '\n';
    // ⚠ 傳入無意義的負半徑，物件默默接受而不報錯
    c1.setRadius(-1);
    std::cout << c1.getRadius() << '\n';
}
```

原書點出這種「教科書式修改器」背後暗藏的**三個核心問題**：
1. **未驗證輸入值（Nonvalidated input values）**：把「確保參數合法」的責任推卸給呼叫端，完全放棄類別維護不變式的義務。
2. **強迫所有實例變數都可變（Insisting that all instance variables be mutable）**：許多類別的屬性在建構後本就不該改變，硬加 setter 只會憑空擴大出錯面積並製造介面噪音。
3. **建構子與修改器之間的知識重複（Duplicated knowledge between mutators and constructors）**：當大家想到要補驗證時，常常把同一段檢查複製貼上到兩個地方，埋下日後邏輯分歧的隱患。

### 4.2 Analysis：寫任何修改器前必須先回答兩個問題

> "Before a mutator is written, two essential steps must be taken. First, determine whether the instance variable should be mutable. Second, determine what the range of legitimate values is." — Ch8 §8.3 Mistake 52 / Analysis

原書給出一套非常清楚的思考順序：
1. **第一問：這個欄位真的應該可變嗎？**
   在許多情況下答案其實是「否」。以 `Circle` 為例，如果需要不同半徑的圓，呼叫端直接建立一個新的 `Circle` 物件往往比就地修改現有物件更清晰、更安全。既然不需要修改，就根本不該存在 `setRadius()`。
2. **第二問：如果確實必須可變，合法值範圍是什麼？違規時如何處置？**
   - 修改器在把參數寫入實例變數之前，**必須先驗證範圍**。
   - **最佳處理方式是拋出例外**（如 `std::invalid_argument`），立刻中止非法操作並讓呼叫端知道問題所在（除非專案規範明令禁止使用例外）。
   - 若專案禁用例外，退而求其次的做法是在修改器中**忽略（ignore）無效值並維持原狀**——但原書特別提醒：**「忽略無效值」只對已經合法初始化後的修改器有效，對建構子行不通**（因為建構子若忽略無效參數，成員變數就會處於未初始化狀態！）。

### 4.3 Solution：從「各自驗證」演進到「單一驗證知識來源」（Listing 8.4 → 8.5）

> "Misreading the don’t repeat yourself (DRY) principle might lead one to focus on code duplication; developers should focus on knowledge duplication instead." — Ch8 §8.3 Mistake 52 / Solution

> "The private validateRadius method isolates the knowledge of proper radius values, the constructor initializes the instance variable by referring to this method, and circles with different radii are instantiated separately. Each immutable instance variable must have no mutator; eliminate any existing ones." — Ch8 §8.3 Mistake 52 / Solution

原書分兩步展示修正過程。第一步（`Listing 8.4`）先把驗證加進建構子與 `setRadius()`，雖然擋住了負數，但還留著「驗證規則重複寫了兩遍」與「未檢視可變性」的缺點：

```cpp
// △ 過渡寫法（節錄自原書 Listing 8.4，補上標頭檔）：已驗證，但驗證知識重複兩次
class Circle {
private:
    double radius;
public:
    Circle() : radius(1) {}
    Circle(double radius) {
        // ⚠ 規則副本 A：若日後改為 radius <= 0，這裡和 setRadius 必須同步改
        if (radius < 0)
            throw std::invalid_argument("radius is negative");
        this->radius = radius;
    }
    double getRadius() const { return radius; }
    void setRadius(double radius) {
        // ⚠ 規則副本 B：知識重複（違反 DRY）
        if (radius < 0)
            throw std::invalid_argument("radius is negative");
        this->radius = radius;
    }
};
```

第二步（`Listing 8.5`）一次解決全部三個問題：把合法半徑的驗證規則獨立成一個 `private static` 輔助函式 `validateRadius()`，建構子在成員初始化清單直接呼叫它，`setRadius()` 也呼叫同一個函式（若決定讓 `Circle` 不可變，直接把 `setRadius()` 整行刪掉即可，完全不影響建構子！）：

```cpp
// 正確寫法（節錄自原書 Listing 8.5，補上標頭檔）
class Circle {
private:
    double radius;
    // 單一驗證知識來源（private static：不依賴未初始化的物件狀態）
    static double validateRadius(double radius) {
        if (radius < 0)
            throw std::invalid_argument("radius is negative");
        return radius;
    }
public:
    Circle() : radius(1) {}
    // 直接於成員初始化清單驗證並初始化
    Circle(double radius) : radius(validateRadius(radius)) {}
    double getRadius() const { return radius; }
    // 共用同一驗證來源；若設計為不可變類別，直接移除此方法
    void setRadius(double r) { radius = validateRadius(r); }
};
```

這樣一來，「什麼是合法的半徑」這份知識全類別只存在 `validateRadius()` 這一個地方：未來無論要把規則改成 `radius <= 0`、加上最大值上限，或是過濾 `NaN`，都只需要修改一處，建構子與修改器就能百分之百同步生效。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 搭配 `-fsanitize=address,undefined` 實際編譯執行（完整程式碼見 [`notes/ch08/code/m052-trivial-mutator.cpp`](code/m052-trivial-mutator.cpp) 與 [`notes/ch08/code/m052-validated-mutator.cpp`](code/m052-validated-mutator.cpp)）。

**1. 錯誤版（Listing 8.3）：無任何警告或錯誤，直接接受並印出 `-1`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m052-trivial-mutator.cpp -o /tmp/m052-bad && /tmp/m052-bad
2
-1
```

**2. 修正版（Listing 8.5 ＋ 不可變類別與 `NaN` 防護）：非法修改與非法建構皆被攔截，原物件維持合法狀態**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m052-validated-mutator.cpp -o /tmp/m052-good && /tmp/m052-good
=== 1. 原書 Listing 8.5（單一驗證來源）===
c1 初始半徑：2
c1.setRadius(-1) 拋出例外：radius is negative
攔截後 c1 半徑仍為：2
Circle c2(-1) 拋出例外：radius is negative

=== 2. 筆者補充：不可變類別 + NaN 防護 ===
ic1 半徑：5
ImmutableCircle(NaN) 拋出例外：radius must be a finite non-negative number
```

可以看到：`c1.setRadius(-1)` 拋出 `std::invalid_argument` 並被攔截後，`c1` 的半徑依然完好保留為 `2`（符合強例外保證，strong exception guarantee）；`Circle c2(-1)` 在建構期即失敗，根本不會誕生出非法物件。

### 4.5 筆者補充：原書文字落差、浮點數 `NaN` 陷阱、不可變成員寫法與勘誤

*(筆者補充)* 以下四點是閱讀本節與在實務專案落地時值得注意的細節：

1. **為什麼 `Listing 8.5` 的 `private static validateRadius()` 比「建構子呼叫修改器」更好**：原書 §8.3 Solution 第 204 行正文曾提到「*This duplication can be eliminated by having the constructor call the mutator.*」，但緊接著在 `Listing 8.5` 與文末 Recommendations 第 4 條改為「建構子與修改器共同呼叫一個私有的 `static validateRadius()` 輔助函式」。`Listing 8.5` 的做法在 C++ 中明顯更優良：(a) 建構子能在**成員初始化清單**直接初始化，避免先預設初始化再賦值；(b) `static` 函式沒有 `this` 指標，不可能意外讀到尚未初始化的成員變數；(c) 日後決定移除 `setRadius()` 讓類別變成不可變時，建構子完全不受影響。
2. **浮點數驗證的隱藏陷阱：`NaN` 會繞過 `radius < 0`**：依據 IEEE 754，任何數與 `NaN` 做 `<`、`>`、`==` 比較結果一律為 `false`，因此 `if (radius < 0)` **攔不住 `std::nan("")`**（也不會攔住 `+Infinity`）！若處理浮點數，建議寫成 `if (!std::isfinite(r) || !(r >= 0.0))`（若是嚴格正半徑則為 `!(r > 0.0)`），一次把負數、`NaN` 與無窮大全部擋在門外。
3. **實現不可變類別時，為什麼不建議把成員寫成 `const double radius;`**：只要移除 `setRadius()`，外部就已經無法修改 `radius`（邏輯不可變性）。如果在類別內把成員宣告為 `const double radius;`，會導致編譯器隱式刪除 copy/move assignment operator（`operator=`），使該類別無法被重新賦值，也難以與標準演算法或部分容器操作配合。一般值類別只需「不提供修改器」即可，不必把資料成員本身標成 `const`。
4. **原書小註記／勘誤**：
   - `Listing 8.3` 省略了 `#include <iostream>`，且 `double getRadius()` 漏寫了 `const`（`Listing 8.4` 與 `8.5` 已補回 `const`）。
   - `Listing 8.4` 與 `Listing 8.5` 省略了 `#include <iostream>` 與 `#include <stdexcept>`；此外兩段 `main()` 都直接呼叫會拋出例外的語句而未加 `try/catch`，實際執行時會因未捕獲例外（uncaught exception）觸發 `std::terminate` 中止程式（本機範例已加上 `try/catch` 以便完整展示執行流程）。
   - 如第 1 點所述，Solution 正文中段文字（"having the constructor call the mutator"）與實際 `Listing 8.5` 及 Recommendations 第 4 條（抽取共用 `validateRadius` 函式）略有出入，應以 `Listing 8.5` 與 Recommendations 為準。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 修改器（mutator / setter） | 修改物件內部狀態的公開成員函式，必須負責驗證參數以維護類別不變式 |
| 平凡修改器（trivial mutator） | 不做任何檢查、只直接將參數賦值給實例變數的修改器，容易破壞類別不變式 |
| 不可變性（immutability） | 物件建立後其狀態不再改變的設計特性，可透過不提供修改器達成 |
| 知識重複（knowledge duplication） | 同一條規則（如有效值範圍）散落在多處實作，日後修改極易不同步 |
| DRY 原則（Don't Repeat Yourself） | 軟體設計原則：每一份系統知識都應該有單一、明確、權威的表達來源 |
| 單一驗證來源（single source of validation） | 將不變式驗證集中於單一私有輔助函式，供建構子與修改器共同呼叫 |
| 強例外保證（strong exception guarantee） | 操作若因拋出例外而失敗，物件狀態會維持在操作之前的合法狀態，不留半成品 |

---

## 6. 重點整理

**原書 Recommendations**
- 盡可能讓更多實例變數維持**不可變（immutable）**，並直接移除它們的修改器。
- 對每一個輸入參數進行**驗證**，確保其數值落在類別不變式定義的合法範圍內。
- 面對不合法的值，若環境允許應優先**拋出例外**通知呼叫端；否則（在已建構物件的修改器中）至少應忽略該無效值。
- 讓建構子與修改器共同呼叫**單一共用驗證函式**（如 `private static validateRadius`），把驗證知識隔離在唯一一處。
- 確保每一個實例變數都被初始化為有意義的合法值。

**筆者實務補充**
- 驗證浮點數不變式時，用 `!std::isfinite(r) || !(r >= 0.0)` 取代單純的 `r < 0`，才能連 `NaN` 與無窮大一起攔截；同時避免把值類別成員標成 `const`，改以「不提供 mutator」保有良好的值語意與容器相容性。

- **See also**：
  - [Mistake 51：Writing nonessential accessors](m051-writing-nonessential-accessors.md)（本篇的姊妹篇：不隨手寫非必要存取器與冗餘衍生欄位）
  - [Mistake 53：Overusing protected instance variables](m053-overusing-protected-instance-variables.md)（即使刪光了 public 平凡修改器，把欄位宣告成 `protected` 仍會讓衍生類別從後門破壞不變式）
  - [Mistake 74：Not throwing exceptions from constructors](../ch10/m074-not-throwing-exceptions-from-constructors.md)（為何建構子遇到無效參數時應該拋出例外）
- **所以呢**：把 public 介面的非必要存取器（Mistake 51）與無驗證修改器（Mistake 52）都關緊之後，是不是就高枕無憂了？還沒——下一篇 **Mistake 53** 要揭開繼承體系裡的隱藏後門：**為什麼把實例變數設為 `protected` 會讓衍生類別繞過你的驗證，悄悄瓦解基底類別的不變式？**
