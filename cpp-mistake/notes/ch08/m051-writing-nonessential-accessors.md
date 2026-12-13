# Mistake 51：撰寫非必要的存取器（Writing nonessential accessors）

> 原書：Ch8 §8.2（Part 3 Classic (premodern) C++ ／ 第 8 章 Maintaining the class invariant）｜分類：正確性（correctness）／可讀性（readability）／有效性（effectiveness）｜最低標準：C++98

把所有私有（`private`）成員變數一律配上 `getX()` 存取器（accessor），表面上看起來遵循了「資料設為 private」的封裝形式，實際上卻打破了類別與呼叫端之間的知識邊界（knowledge barrier）。不僅讓呼叫端耦合到類別的內部實作細節、妨礙日後重構，還會用大量無用方法稀釋真正重要的介面，甚至為了無謂的預先計算而浪費記憶體與效能。

---

## 1. 基本概念

- **存取器（accessor / getter）**：用來向外部提供物件資訊的成員函式。良好的存取器提供的是「呼叫端所需的抽象資訊」，而不必直接一對一映照到某個內部成員變數。
- **封裝邊界（encapsulation barrier）**：`public` 介面與 `private` 實作之間的隔離牆。如果每個 `private` 欄位都自動附上直接回傳值的存取器與修改器，在語意上就幾乎等同於把變數宣告成 `public`，封裝名存實亡。
- **衍生狀態（derived state）與即時計算（on-demand computation）**：像圓形的 `area` 可以直接由 `radius` 算出來；把它額外存成實例變數不只多佔物件空間，還會強迫類別承擔同步成本（一旦忘記更新就會違反不變式）。
- **`const` 成員函式**：在存取器宣告尾端加上 `const`（例如 `double getArea() const`），由編譯器強制保證不修改物件狀態，並讓 `const` 物件與 `const` 參考也能呼叫。
- **四種資料暴露與計算策略比較**：

| 設計方式 | 封裝程度 | 物件空間開銷 | 維護與同步風險 | 適用情境 |
| --- | --- | --- | --- | --- |
| 直接設為 `public` 成員變數 | 無封裝 | 最小 | 極高（外部任意改寫、完全耦合） | 僅限純資料結構（aggregate / POD struct，無不變式） |
| `private` 變數＋全面平凡 getter＋預存衍生欄位（本篇反例） | 假封裝（細節全漏） | 多出冗餘欄位 | 高（衍生欄位易與原欄位不同步、日後難改實作） | 應避免的舊式教科書反模式 |
| 僅暴露必要介面＋廉價衍生值即時計算（`const` 存取器） | 完整封裝 | 最小 | 最低（單一資料來源，零同步問題） | **預設首選**：如 `Circle::getArea() const` |
| 必要介面＋昂貴計算首次存取延遲快取（`mutable` + cache） | 完整封裝 | 多一個快取欄位 | 中（若物件可變需記得失效快取；多執行緒須同步） | 計算成本高（大資料、磁碟 I/O、網路請求）且會重複讀取 |

> "Nonessential accessors break the knowledge barrier between a class and client code. These unnecessary accessors take time to write but little to maintain; they present an extra cognitive load with little to no benefit." — Ch8 §8.2 Mistake 51 / 導言

---

## 2. 錯誤長什麼樣（全景）

![Mistake 51：非必要存取器與冗餘衍生狀態（Listing 8.1 vs Listing 8.2）](figs/m051-encapsulation-vs-computed.png)

- **辨識特徵（code smell）**：
  - 類別宣告裡每出現一個 `private` 欄位，底下就機械式地出現一個對應的 `getX()`，即使整個專案裡沒有任何呼叫端需要它（甚至只有建構子把值傳進去）。
  - 類別裡同時存了「原始欄位（如 `radius`）」與「可廉價推導的衍生欄位（如 `area`）」，並在建構子裡不論用不用都先算好。
  - 存取器函式沒有修改物件狀態，卻忘了標記 `const`（無法對 `const Circle&` 呼叫）。
  - 編譯器警告：這類設計錯誤通常**完全不會觸發任何編譯器警告**，也不會被 sanitizer 抓到，全靠設計審查與程式碼使用量掃描（dead code / unused member analysis）揪出。
- **出事層級**：**維護期（maintenance）**與**設計正確性（correctness）**為主（呼叫端依賴內部實作導致難以重構、類別膨脹與認知負擔上升），並附帶**執行期空間與計算浪費**（每個物件多佔冗餘欄位，且在不需要時白做預先計算）。

### 2.1 相關語言規則地圖

```text
C++98  const 成員函式（double getArea() const）   ---- 由編譯器保證存取器不改狀態，且支援 const 物件（本篇重點）
C++98  mutable 關鍵字                              ---- 允許在 const 存取器內更新內部快取而不破壞邏輯 const 性
C++11  constexpr / C++17 inline static constexpr  ---- 取代舊式 const static double PI 的類別外定義繁文縟節
C++17  std::optional<T>                            ---- 乾淨表達「尚未快取 vs 已快取」的延遲計算狀態
C++20  <numbers>（std::numbers::pi）               ---- 標準庫內建高精準度數學常數，免手寫 3.1415927
```

---

## 3. 判斷與修正流程

入口：在設計新類別或 code review 既有類別時，看到某個 `private` 成員準備加上（或已經有）對應的 `getX()` 存取器。

```text
檢查該存取器 getX() 是否為呼叫端真正必要？
    程式碼庫裡沒人呼叫，或只是「先寫起來以防萬一」->
        直接不要寫（或從既有類別刪除），避免製造噪音與封裝破口              ## 4.1 / 4.3
    有人呼叫 ->
        再追問：呼叫端拿這個值是在「替物件做判斷／運算」嗎？
            是（越權接管類別責任）-> 改成由類別提供高階行為方法，移除 getter ## 4.2 / 4.5
            否（確實屬於公開資訊，如繪圖程式需要圓半徑）-> 保留並標上 const  ## 4.3
                這個回傳值是「可由其他成員推導的衍生值」嗎？
                    不是（原生狀態）-> 直接提供 const 存取器                 ## 4.3
                    是（衍生值，如 area）->
                        計算成本低廉（例如加減乘除）->
                            刪除冗餘成員變數，改在 getArea() const 即時計算  ## 4.3 / 4.4
                        計算成本高昂（例如大資料、DB、網路）->
                            首次呼叫才計算並快取（mutable + std::optional）  ## 4.3 / 4.4 / 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：暴露非必要存取器並預存衍生狀態（Listing 8.1）

> "Nothing differs between public variables and private variables using simple accessors and mutators. Revealing implementation details of state variables suggests that client code should be responsible for understanding and managing them. This flaw is a direct violation of maintaining the class invariant." — Ch8 §8.2 Mistake 51 / Problem

原書 `Listing 8.1` 展示了一個經典的舊式教材寫法：`Circle` 類別除了儲存 `radius`，還額外存了一個 `area` 成員變數，在建構子裡不論呼叫端需不需要就一律算好；同時又隨手替 `radius` 寫了 `getRadius()`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 8.1，補上 #include <iostream> 以便編譯）
#include <iostream>

class Circle {
private:
    const static double PI;
    double radius;
    // ⚠ 冗餘衍生狀態：多佔 8 bytes，且日後若可修改 radius 還容易不同步
    double area;
public:
    Circle() : radius(1), area(PI) {}
    // ⚠ 不管呼叫端會不會問面積，建構時一律先算完
    Circle(double radius) : radius(radius),
        area(radius * radius * PI) {}
    // ⚠ 平凡存取器：只是原封不動回傳預先存好的衍生變數
    double getArea() const { return area; }
    // ⚠ 非必要存取器：main() 根本沒用到，卻平白把內部表示攤開給外部
    double getRadius() const { return radius; }
};
const double Circle::PI = 3.1415927;

int main() {
    Circle c1(3);
    std::cout << c1.getArea() << '\n';
    return 0;
}
```

這段程式碼雖然完全合法、能正常印出面積，但埋下了三個問題：
1. `getRadius()` 是沒人需要的程式碼膨脹（code bloat），一旦放上公開介面，未來外部程式碼就可能開始依賴它。
2. 物件明明只需要一個 `double`（8 bytes），卻因為存了 `area` 變成 16 bytes。
3. 如果未來某天想把內部表示改成「儲存直徑（diameter）」或「兩個點（圓心＋圓周點）」，就必須被迫繼續相容當初多寫的 `getRadius()`。

### 4.2 Analysis：公開介面應隱藏「如何儲存與如何計算」

> "Properly written classes reveal only essential state information and not necessarily in the form used in the class. Their public interface defines how the client can access that information but not how it is implemented, whether it is cached or directly computed, or any other implementation details." — Ch8 §8.2 Mistake 51 / Analysis

原書從兩個面向剖析為什麼 `Listing 8.1` 的習慣不可取：
1. **不要預設立場幫呼叫端暴露內部欄位**：呼叫端建立 `Circle c1(3)` 時自己早就知道傳進去的半徑是 `3`；若呼叫端的用途只是計算圓形地磚的重量（只在乎面積），`getRadius()` 就完全多餘。只有在「確實確認呼叫端需求」（例如繪圖系統必須根據半徑畫圖與排版）時，才應該提供對應的存取器。
2. **善用電腦的本質——即時計算（compute on demand）**：預先計算並快取雖然在少數情境下有用，但把「先算好存成欄位」當成預設習慣是本末倒置。原書一句話點醒核心：*"The machine is called a computer because it computes—class designers should work with the machine’s intent and let it do its job."*（電腦本來就是拿來計算的，類別設計者應該讓它發揮本職）。

### 4.3 Solution：移除非必要存取器，改用即時計算的 `const` 存取器（Listing 8.2）

> "Nonessential accessors should be removed as a policy. Clients may need these values, but it should not be assumed they do. A scan of the code base can reveal if the accessor is used in existing code. If not, remove it altogether." — Ch8 §8.2 Mistake 51 / Solution

原書 `Listing 8.2` 的修正非常乾脆：把沒必要的 `getRadius()` 砍掉、把冗餘的 `area` 成員刪掉，改在 `getArea() const` 被呼叫時直接計算回傳：

```cpp
// 正確寫法（節錄自原書 Listing 8.2）
class Circle {
private:
    const static double PI;
    double radius;
public:
    Circle() : radius(1) {}
    Circle(double radius) : radius(radius) {}
    // 僅在需要時即時計算，並加上 const 表明絕不修改物件狀態
    double getArea() const { return radius * radius * PI; }
};
const double Circle::PI = 3.1415927;
```

針對「什麼時候該即時計算、什麼時候該快取」，原書也給出了務實的平衡原則：
- **廉價計算（inexpensive）**：每次呼叫直接算（如 `radius * radius * PI`），零額外記憶體、零快取同步風險。
- **昂貴計算（expensive）**：例如需掃描龐大資料、存取資料庫或進行網路通訊，則應採**延遲快取（lazy caching）**——在**首次存取時**才計算並把結果快取起來，後續存取直接回傳快取，避免建構時白算、也避免重複高昂開銷。
- **一律標記 `const`**：只要存取器不改動物件的邏輯狀態，就應該標上 `const`，既由編譯器強制把關，也是最清楚的意圖文件。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 搭配 `-fsanitize=address,undefined` 實際編譯執行（完整程式碼見 [`notes/ch08/code/m051-nonessential-accessors.cpp`](code/m051-nonessential-accessors.cpp) 與 [`notes/ch08/code/m051-computing-accessor.cpp`](code/m051-computing-accessor.cpp)）。

**1. 錯誤版（Listing 8.1）：每個 `Circle` 物件膨脹為 16 bytes**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m051-nonessential-accessors.cpp -o /tmp/m051-bad && /tmp/m051-bad
sizeof(Circle) = 16 bytes
c1.getArea()   = 28.2743
```

**2. 修正版（Listing 8.2 ＋ 延遲快取示範）：物件減半為 8 bytes，昂貴計算僅在首次呼叫時執行一次**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m051-computing-accessor.cpp -o /tmp/m051-good && /tmp/m051-good
=== 1. 原書 Listing 8.2：即時計算（on-demand）===
sizeof(Circle) = 8 bytes
c1.getArea()   = 28.2743

=== 2. 昂貴計算：首次存取才快取（lazy caching）===
尚未呼叫前計算次數：0
第 1 次呼叫：5.31736（計算次數：1）
第 2 次呼叫：5.31736（計算次數：1）
```

兩組輸出對比非常直觀：`Listing 8.2` 立刻把物件大小從 16 bytes 縮減成 8 bytes（放進大型 `std::vector<Circle>` 時能省下一半記憶體並提升 CPU 快取命中率）；而在第二段 `HeavyCircle` 示範中，即便物件本身宣告為 `const HeavyCircle hc(3.0)`，透過 `mutable std::optional<double>` 仍可在首次呼叫時延遲計算、第二次直接命中快取。

### 4.5 筆者補充：現代 C++ 實作細節、Tell Don't Ask 與原書註記

*(筆者補充)* 以下四點是原書簡略帶過、但現代 C++ 實務上很實用的延伸：

1. **延遲快取的兩個實務地雷**：用 `mutable std::optional<T>` 在 `const` 存取器做延遲快取時，務必留意兩件事：(a) 若類別允許修改底層狀態（例如有 `setRadius`），修改後**必須重置快取**（`cachedExpensiveMetric.reset()`），否則快取會過期並破壞不變式；(b) 從 C++11 起，標準庫與慣例預期 `const` 成員函式具備**執行緒安全（thread-safe）**，若 `const` 物件會被多執行緒並發讀取，改寫 `mutable` 快取必須搭配 `std::mutex` 或 `std::atomic` 保護，以免產生資料競爭（data race，屬 UB）。
2. **現代 C++ 取代 `const static double PI`**：原書屬於 Part 3 Classic C++，使用 `const static double PI;` 並在類別外定義。現代 C++（C++17 起）可用 `inline static constexpr double PI = 3.14159265358979323846;` 直接在類別內完成定義；C++20 更直接提供 `<numbers>` 的 `std::numbers::pi`，無須手寫近似值。
3. **「告知，而非詢問」（Tell, Don't Ask）原則**：當你發現呼叫端寫出 `if (c.getRadius() > maxR) { ... }` 來替 `Circle` 做業務判斷時，通常不是「需要 `getRadius()`」，而是 `Circle` 少了一個語意清楚的行為方法（例如 `bool fitsInside(double maxDiameter) const`）。把行為放回擁有資料的類別裡，才能真正守住封裝邊界。
4. **原書小註記／勘誤**：原書 `Listing 8.1` 的 `main()` 使用了 `std::cout`，但省略了 `#include <iostream>`（本機範例已補齊）；另外 `Listing 8.2` 的 `Circle(double radius)` 尚未驗證負數半徑，這正是下一篇 Mistake 52 要接手解決的問題。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 存取器（accessor / getter） | 向呼叫端提供物件資訊的成員函式，通常應標記為 `const` |
| 知識邊界（knowledge barrier） | 類別封裝所建立的隔離層，防止呼叫端知曉或依賴內部實作細節 |
| 衍生狀態（derived state） | 可由其他既有實例變數計算推導而來的值（如圓面積由半徑推導） |
| 即時計算（on-demand computation） | 不預先儲存結果，而是在存取器被呼叫時才實際計算回傳的策略 |
| 延遲快取（lazy caching） | 針對昂貴計算，延遲到首次被讀取時才計算並快取結果以供後續重用 |
| `mutable` 成員 | 允許在 `const` 成員函式內被修改的欄位，常用於內部快取或互斥鎖（`std::mutex`） |
| 程式碼膨脹（code bloat） | 充斥無實際用途的樣板函式（如沒人用的 getter），稀釋核心介面並增加閱讀負擔 |

---

## 6. 重點整理

**原書 Recommendations**
- 在確認呼叫端**確實必要**之前，不要隨手撰寫存取器；只有對呼叫端真正必要的存取器才該存在。
- 只要某個值能由其他實例變數計算出來，就**不要**額外維護一個實例變數來存它，除非該計算成本相當高昂。
- 針對計算成本高昂的操作，應基於效能考量**快取**計算結果（首次存取時計算並保存）。
- 將不修改物件狀態的存取器標記為 `const`，明確傳達其不可變語意並讓編譯器把關。

**筆者實務補充**
- 若因昂貴計算而使用 `mutable` 延遲快取，務必記得在任何狀態變更時清掉快取，並在多執行緒環境下加上同步保護；C++20 專案寫圓周率直接用 `<numbers>` 的 `std::numbers::pi`。

- **See also**：
  - [Mistake 52：Providing trivial mutators](m052-providing-trivial-mutators.md)（本篇的姊妹篇：討論無驗證平凡修改器為何比非必要存取器更危險）
  - [Mistake 70：Failing to mark nonmutating methods constant](../ch09/m070-failing-to-mark-nonmutating-methods-constant.md)（未將不修改狀態的成員函式標記為 `const` 的後果）
  - [Mistake 73：Incorrectly returning strings from accessor methods](../ch09/m073-incorrectly-returning-strings-from-accessor-methods.md)（從存取器回傳字串時的效能與生命週期考量）
- **所以呢**：非必要存取器主要傷害的是封裝邊界與可維護性，還不至於立刻把物件狀態改壞；下一篇 **Mistake 52** 要看的「平凡修改器（trivial mutators）」則危險得多——**它會讓非法數值長驅直入，直接把你的類別不變式砸個粉碎！**
