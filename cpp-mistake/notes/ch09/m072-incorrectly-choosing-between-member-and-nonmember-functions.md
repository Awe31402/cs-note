# Mistake 72：錯誤選擇成員函式與非成員函式（Incorrectly choosing between member and nonmember functions）

> 原書：Ch9 §9.12（Part 3 Classic (premodern) C++ ／ 第 9 章 Class operations）｜分類：正確性（correctness，語意層面）與有效性（effectiveness）｜最低標準：C++98

許多人誤以為「把所有相關函式都塞進類別裡當成員函式或 `friend`，封裝就會更好」；但恰恰相反，**能直接碰觸 `private` 實例變數的函式越多，封裝其實越薄弱**——只要哪天需求變更、必須改寫底層資料結構，那些原本可以只靠公開介面運作的格式化與輸出函式全都會跟著遭殃、被迫大規模重寫。

---

## 1. 基本概念

- **封裝（encapsulation）的真正衡量指標**：封裝的目的是把實作細節（私有變數與方法實作）隱藏在公開介面之後，好讓未來抽換底層結構時，受影響的程式碼越少越好。因此衡量封裝強度的最佳指標，就是**直接存取私有實例變數的函式數量**——越少代表封裝越強。
- **基底方法集合（basis set）**：一組最小化的成員函式集合，負責直接讀寫私有狀態並對外提供必要能力；其餘便利功能（如各種地區日期格式、`operator<<`）則應建立在這組基底介面之上，成為非成員、非 `friend` 函式。
- **四種函式形式對封裝的影響比較** *(筆者補充：整合原書三分類與 `static` 成員)*：

| 函式類型 | 能否直接存取 `private` 成員？ | 底層資料改動時是否受波及？ | 對封裝的影響 | 典型用途 |
| --- | --- | --- | --- | --- |
| 非靜態成員函式（member） | **可以** | **會** | 擴大受影響集合（僅保留最小基底） | 建構子、存取子、修改器、需多型或語言要求必為成員的運算子（`=`、`[]`、`()`、`->`） |
| 靜態成員函式（`static` member） | **可以**（可碰傳入物件的 `private` 與 `static` 欄位） | 若存取 `private` 則**會** | 同上，具私有存取權 | 工廠函式、類別層級共用純計算（見 Mistake 71） |
| 非成員 `friend` 函式（friend） | **可以** | **會** | **等同成員函式**，甚至多出意外改寫 `private` 的風險 | 極少數確實無法靠公開介面實作、又須對左運算元做隱式轉換的二元運算子 |
| 非成員、非 `friend` 函式（nonmember） | **不可以**（只能走 `public` 介面） | **不會（0 修改！）** | **封裝最強**，降低耦合、易擴充 | `operator<<`、各國格式轉換（`formatUS` 等）、可由公開介面組合出的便利函式 |

> "Functions come in three types: member, nonmember, and nonmember friend (hereafter called friend). Object-oriented programming stresses the three pillars of encapsulation, inheritance, and polymorphism. Encapsulation is the idea of hiding implementation details—instance variables and method bodies—from client code to ensure it uses only the class’s public interface." — Ch9 §9.12 Mistake 72

---

## 2. 錯誤長什麼樣（全景）

![Date 底層改動時的封裝衝擊半徑比較](figs/m072-encapsulation-blast-radius.png)

- **辨識特徵（code smell）**：
  - 類別裡塞滿了各種僅做格式轉換或組合查詢的成員函式（如 `formatUS()`、`formatISO()`、`toJson()`），而它們其實完全可以用既有的公開 getter 完成。
  - 習慣性地把 `operator<<` 宣告成 `friend`，只為了少打幾個 `d.getYear()` 而直接寫 `d.year`——即使類別早就有公開存取子。
  - 只要想重構類別的一個 `private` 欄位名稱或儲存格式，編譯錯誤就一口氣炸出十幾個成員與 `friend` 函式。
- **出事層級**：**維護期（maintainability）**（剛寫完時程式完全能動、零警告，但一旦需求演進需要更改底層實作，耦合代價與回歸測試成本立刻成倍爆發）。

### 2.1 相關語言規則地圖

```text
C++98  member vs nonmember vs friend          ---- 非成員非 friend 函式提升封裝強度（本篇主角）
C++98  ADL (Argument-Dependent Lookup)        ---- 與類別放在同一命名空間的非成員函式（如 operator<<）可自動被找到
C++98  operator= / [] / () / ->               ---- C++ 語法硬性規定只能宣告為非靜態成員函式的四個運算子
C++20  std::chrono::year_month_day (<chrono>) ---- 實務上表示日期請直接使用標準庫，避免手刻日曆算術
```

---

## 3. 判斷與修正流程

入口：準備替既有類別新增一個操作（函式或運算子），或在 code review 看到新的成員函式／`friend` 宣告。

```text
檢查這個操作是否受 C++ 語法限制必須是成員函式（如建構子、解構子、virtual、=、[]、()、->）？
    是 -> 必須寫成成員函式
    否 -> 這個操作能否只透過類別既有的 public 基底介面完成？
        可以 -> 優先寫成「非成員、非 friend 函式」（放在同一命名空間）  ## 4.2 / 4.3
                ※ 尤其是 operator<<、各類格式化／序列化／便利輔助函式    ## 4.4
        不行 -> 它是否真的需要直接存取 private 實例變數（或出於關鍵效能需求）？
            是 -> 需支援左運算元隱式型別轉換（如 2 * rational）嗎？
                需要 -> 謹慎考慮 friend（且絕不在 friend 內修改私有資料）  ## 4.1 / 4.5
                不需要 -> 納入類別的最小基底成員集合（basis set）          ## 4.3
```

---

## 4. 詳細分析

### 4.1 Problem：把 `formatUS` 寫成成員、把 `operator<<` 寫成 `friend`（Listing 9.30）

> "A friend function can directly access private data members; they are considered function members for this analysis. The best practice is that friends never alter data. Observe the function members of the class, and count how many of them directly access instance variables: there are five." — Ch9 §9.12 Mistake 72 / Problem

原書 `Listing 9.30` 的 `Date` 類別原本以 `year`、`month`、`day` 三個 `int` 儲存日期。作者當時照直覺把 `formatUS()` 寫成成員函式，並把 `operator<<` 宣告成 `friend` 直接讀取 `d.year`、`d.month`、`d.day`：

```cpp
// ⚠ 封裝弱化示範（節錄自原書 Listing 9.30，補齊標頭檔）
#include <iostream>
#include <sstream>
#include <string>

class Date {
private:
    int year;
    int month;
    int day;
public:
    Date(int year, int month, int day) : year(year), month(month), day(day) {}
    // ⚠ 1. 成員函式直接碰觸私有成員
    std::string formatUS();
    // ⚠ 2. friend 函式同樣直接碰觸私有成員
    friend std::ostream& operator<<(std::ostream&, const Date&);
    // 3~5. 三個存取子（原書此處亦漏標 const）
    int getYear() { return year; }
    int getMonth() { return month; }
    int getDay() { return day; }
};
std::ostream& operator<<(std::ostream& o, const Date& d) {
    o << d.year << '/' << d.month << '/' << d.day;
    return o;
}
std::string Date::formatUS() {
    std::stringstream ss;
    ss << month << '/' << day << '/' << year;
    return ss.str();
}
```

此時一切看似正常——直到緊急需求來到：**`Date` 底層必須改成以 1970/01/01 起的秒數（epoch seconds）來儲存**。

### 4.2 Analysis：為什麼「直連私有變數的函式數量」決定重構成本

> "Therefore, the better metric to measure encapsulation is to count the number of methods that access instance variables. The reasoning is simple: if a method does not access instance variables, it cannot expose encapsulated data. The fewer methods that can affect them, the better they are hidden, and the less changing implementation details will affect other methods." — Ch9 §9.12 Mistake 72 / Analysis

這其實與 Scott Meyers 在《*Effective C++*》中著名的「Prefer non-member non-friend functions to member functions」論點不謀而合：
- 在 `Listing 9.30` 中，共有 **5 個函式**（`getYear`、`getMonth`、`getDay`、`formatUS`、`friend operator<<`）直接綁死了 `year/month/day` 的私有佈局；一旦底層改成 `long seconds`，5 個函式全數損壞、必須逐一改寫。
- 如果真實專案裡還有 `formatISO()`、`formatEU()`、`formatJP()`、`toSqlDate()` 等二十個格式方法全都寫成成員函式，一次底層重構就得動到二十多個函式！
- 更關鍵的是：**`friend` 函式在封裝計算上與成員函式等價**——它同樣能穿透 `private` 邊界，甚至還增加意外修改私有狀態的風險。既然 `operator<<` 與 `formatUS` 完全可以透過三個公開存取子完成，根本沒理由給予它們私有存取權。

### 4.3 Solution：縮小成最小基底成員集合，將輔助操作改為非成員非 `friend` 函式（Listing 9.31）

> "To minimize the number of instance methods, make as many methods nonmembers as possible. Implement these in terms of the few remaining member methods to reduce the amount of modification when changes must occur." — Ch9 §9.12 Mistake 72 / Solution

重構後的設計（對應原書 `Listing 9.31`，並修正原書 `getDay()` 的算術筆誤，詳見 §4.5）只保留三個 `const` 計算型存取子作為類別的最小基底（basis set），徹底移除 `friend` 宣告，將 `operator<<` 與 `formatUS` 全部移到類別之外成為非成員非 `friend` 函式：

```cpp
// 正確設計（改寫自原書 Listing 9.31，並修正 getDay() 的取餘數算術）
class Date {
private:
    static const long sec_in_year = 31536000;
    static const long sec_in_mon  = 2592000;
    static const long sec_in_day  = 86400;
    long seconds;
public:
    Date(int year, int month, int day) {
        seconds  = (year  - 1970L) * sec_in_year;
        seconds += (month - 1L)    * sec_in_mon;
        seconds += (day   - 1L)    * sec_in_day;
    }
    // 最小基底集合：僅此 3 個成員函式需要隨底層實作調整
    int getYear() const  { return static_cast<int>(seconds / sec_in_year + 1970); }
    int getMonth() const { return static_cast<int>((seconds % sec_in_year) / sec_in_mon + 1); }
    int getDay() const   { return static_cast<int>(((seconds % sec_in_year) % sec_in_mon) / sec_in_day + 1); }
};

// 非成員、非 friend：只依賴公開介面，未來無論底層如何改寫都 0 行修改
std::ostream& operator<<(std::ostream& o, const Date& d) {
    o << d.getYear() << '/' << d.getMonth() << '/' << d.getDay();
    return o;
}

std::string formatUS(const Date& d) {
    std::stringstream ss;
    ss << d.getMonth() << '/' << d.getDay() << '/' << d.getYear();
    return ss.str();
}
```

日後就算 `Date` 再度把內部結構換成 `std::chrono::sys_days` 或儒略日（Julian Day Number），`operator<<`、`formatUS` 以及未來任何新增的 `formatISO` 全部**一行都不用改**，也不會污染 `Date` 類別本身的定義。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch09/code/m072-member-and-friend.cpp`](code/m072-member-and-friend.cpp) 與 [`notes/ch09/code/m072-nonmember-basis.cpp`](code/m072-nonmember-basis.cpp)）。

**1. 改寫前（`Listing 9.30`：`year/month/day` + 成員 `formatUS` + `friend operator<<`）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m072-member-and-friend.cpp -o /tmp/m072-bad && /tmp/m072-bad
1970/1/1  (US: 1/1/1970)
2025/3/15  (US: 3/15/2025)
```

**2. 改寫後（`Listing 9.31` 修正版：`seconds` + 最小基底 + 非成員非 `friend` 函式，並實測原書 `getDay()` 筆誤）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m072-nonmember-basis.cpp -o /tmp/m072-good && /tmp/m072-good
1970/1/1  (US: 1/1/1970)
2025/3/15  (US: 3/15/2025)
對照原書 getDay() 寫法對 2025/3/15 的回傳值: 1（正確應為 15）
```

### 4.5 筆者補充：命名空間打包、編譯相依性與原書勘誤

*(筆者補充)* 進一步把這套原則落實到大型 C++ 專案時，有幾點實務好處與原書勘誤值得補充：

1. **命名空間與 ADL（Argument-Dependent Lookup）**：把非成員函式（例如 `operator<<` 與 `formatUS`）放在與 `Date` **相同的命名空間**（例如 `namespace calendar`）裡，使用者呼叫 `std::cout << d` 或 `formatUS(d)` 時，C++ 的 ADL 規則會自動幫你找到它們。更棒的是，這些非成員便利函式還可以拆分到不同標頭檔（如 `date_format.h`、`date_io.h`），不需要該功能的呼叫端就不必承受額外的編譯相依性（例如 `<sstream>`）。
2. **什麼時候才真的需要 `friend`？** 原書也點出 `friend` 很誘人卻容易破窗。真正合理使用 `friend` 的少數場景是：需要支援左運算元隱式轉換的二元運算子（例如 `2 * rational`），且為了效能或無對應公開存取子而必須讀取私有成員（或者透過公開的複合指定運算子 `operator*=` 來實作非 `friend` 的 `operator*`，連 `friend` 都省了！）。
3. **原書勘誤**：
   - **重要算術 bug（`Listing 9.31` `getDay()`）**：原書 `Listing 9.31` 的 `getDay()` 寫作 `int sec = seconds/sec_in_year/sec_in_mon; return sec/sec_in_day + 1;`——誤把兩個取餘數運算子 `%` 寫成了整數除法 `/`！因為 `main()` 只測了 `Date birthday(1970, 1, 1)`（此時 `seconds == 0`，碰巧回傳 `1`），沒發現對任何非 1 號的日期（如 `2025/3/15`）都會錯誤回傳 `1`（如 §4.4 實測所示）。正確算式應為 `(seconds % sec_in_year) % sec_in_mon`。另外原書亦已附註提醒本例的簡易秒數換算（未計閏年與大小月）僅供示範，實務請改用 C++20 `<chrono>`。
   - `Listing 9.30` 中 `formatUS()`、`getYear()`、`getMonth()`、`getDay()` 皆漏標 `const`（已在 `Listing 9.31` 補上）。
   - `Listing 9.30` 與 `Listing 9.31` 皆省略了 `#include <iostream>`、`#include <sstream>` 與 `#include <string>`（本機範例已補齊）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 封裝（encapsulation） | 隱藏類別內部資料結構與實作細節、僅透過穩定公開介面與外部互動的設計原則 |
| 基底方法集合（basis set） | 構成類別核心能力所需的最小成員函式集合，其餘便利功能皆建立在它們之上 |
| 友元函式（friend function） | 非類別成員、但經 `friend` 宣告授予直接存取該類別 `private`／`protected` 成員權限的函式 |
| 非成員非友元函式（nonmember non-friend function） | 位於類別外部、完全透過公開介面操作物件的函式，對封裝的保護最強 |
| 參數相依查找（ADL, Argument-Dependent Lookup） | 呼叫未限定名稱的函式或運算子時，C++ 自動在其參數型別所屬命名空間中搜尋匹配函式的規則 |

---

## 6. 重點整理

**原書 Recommendations**
- 透過減少成員函式與 `friend` 函式的數量，盡可能壓低直接存取實例變數的函式總數。
- 善用「依賴最小基底成員集合的非成員函式」是維護封裝的最佳做法——直接存取私有變數的函式越少，封裝就越完整、底層重構的成本也越低。
- 雖然 `friend` 函式用起來很方便，但它既是意外修改私有變數的潛在破口，也會實質削弱封裝，應謹慎避免濫用。

**筆者實務補充**
- 在實作 `operator<<` 或各種格式化／序列化函式前，先檢查能否只靠公開的 `const` 介面實作；若可以，直接寫成同命名空間的非成員非 `friend` 函式即可，連帶還能拆分標頭檔降低編譯相依。
- 寫測試別只測全零邊界值（像 `1970/1/1`），否則連把 `%` 寫成 `/` 的 bug 都會漏網！

- **See also**：
  - [Mistake 46：Not establishing a basis for methods](../ch07/m046-not-establishing-a-basis-for-methods.md)（原書指定對照：如何挑選類別的最小核心方法集合）
  - [Mistake 51：Writing nonessential accessors](../ch08/m051-writing-nonessential-accessors.md)（避免無腦為所有欄位開存取子）
  - [Mistake 71：Not properly marking class methods static](m071-not-properly-marking-class-methods-static.md)（必須留在類別內的純輔助計算，應標記為 `static`）
- **所以呢**：把非必要操作移出類別後，類別裡留下的多半是精簡的基底成員與存取子（例如 `getName()`）；下一篇 Mistake 73 要緊接著解決一個高頻陷阱——**當存取子需要回傳 `std::string` 成員時，該怎麼兼顧零複製效能，又不讓外部偷偷竄改私有字串？**
