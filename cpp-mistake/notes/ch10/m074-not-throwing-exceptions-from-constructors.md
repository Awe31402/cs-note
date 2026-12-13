# Mistake 74：建構子失敗時沒有拋出例外（Not throwing exceptions from constructors）

> 原書：Ch10 §10.2（Part 3 Classic (premodern) C++ ／ 第 10 章 Exceptions and resources）｜分類：正確性與有效性（correctness and effectiveness）｜最低標準：C++98

建構子（constructor）沒有回傳值；如果因為怕拋出例外而改用「部分初始化建構子（partial-default constructor）＋事後檢查 `isValid()` 旗標」的妥協做法，就等於容許半成品或非法狀態的「殭屍物件（zombie object）」誕生。只要呼叫端有一次忘記呼叫 `isValid()`，未初始化的垃圾值或非法資料就會長驅直入，直接破壞類別不變式（class invariant）並引發未定義行為（undefined behavior, UB）。

---

## 1. 基本概念

- **建構子與類別不變式的關係**：建構子的首要任務，就是為新誕生的物件建立成立的類別不變式。由於建構子沒有回傳型別，無法像一般函式那樣回傳錯誤碼，**拋出例外是建構子回報失敗並阻止無效物件存在的標準語言機制**。
- **建構子中途拋出例外的清理保證**：當建構子在成員初始化清單（member initializer list）或函式體中途拋出例外時，C++ 保證所有**已經建構完成**的基底類別與成員子物件（例如已完成建構的 `std::string name`）都會自動依逆序呼叫其解構子；而該類別本身的解構子（例如 `~Person()`）**不會**被執行，因為這個物件從未完整誕生。
- **四種處理建構資料不全或非法輸入的策略比較** *(筆者補充)*：

| 策略 | 做法 | 能否保證存活物件 100% 合法？ | 常見問題／適用時機 |
| --- | --- | --- | --- |
| 部分初始化＋`isValid()` 旗標（本篇反例） | 提供缺參數建構子，靠呼叫端每次先驗 `isValid()` | **否**（呼叫端易漏檢，且未初始化成員即 UB） | 反模式（兩階段初始化／殭屍物件），應避免 |
| 建構子驗證並拋出例外（本篇正解） | 拒絕缺參數建構子，在初始化清單驗證失敗即 `throw` | **是**（不合法的物件根本無法誕生） | 標準做法；搭配 `try/catch` 強制呼叫端處理失敗 |
| 公開工廠函式回傳 `std::optional<T>`（C++17） | 建構子設為 `private`，由 `static create()` 驗證後回傳 `optional` | **是**（有效物件才存在於 `optional` 內） | 適合預期內高頻失敗（如解析外部表單）或 `-fno-exceptions` 環境 |
| 忽略非法值並靜默夾緊（clamping） | 把 `age < 0` 悄悄改成 `0` | 表面符合範圍，但掩蓋呼叫端邏輯錯誤 | 除非需求明定容錯規則，否則常讓 bug 延後爆發 |

> "Since maintaining the class invariant is essential, throwing exceptions from constructors that fail is the best means to prevent using partially initialized objects. Exceptions make the code that creates objects cleaner, but more importantly, any construction failures are signaled and must be handled." — Ch10 §10.2 Mistake 74

---

## 2. 錯誤長什麼樣（全景）

![Mistake 74：部分初始化殭屍物件 vs 建構子驗證並拋出例外](figs/m074-ctor-invariant.png)

- **辨識特徵（code smell）**：
  - 類別提供了預設建構子或「只給部分欄位」的建構子，把某些必要成員（尤其是內建型別 `int`、`double`、指標）留到「之後再設定」，或完全漏掉初始化。
  - 類別被迫額外維護一個 `bool valid` 成員或 `isValid()`／`isInitialized()` 方法，而且每個呼叫端在使用物件前都得反覆寫 `if (obj.isValid())`。
  - 建構子對外部傳入參數照單全收，毫不檢查邊界條件（如空字串、負數年齡）。
  - 編譯器警告與 Sanitizer：讀取未初始化的內建型別成員屬 UB，但在 `-O0` 下 `g++ -Wall -Wextra` 甚至可能完全不警告，ASan／UBSan 也抓不到未初始化堆疊記憶體（需靠 MSan 或 Valgrind），極具隱蔽性。
- **出事層級**：**執行期（runtime）**（讀取未初始化成員屬 UB；遺忘 `isValid()` 讓非法資料擴散）與**維護期（maintenance）**（到處充斥重複的有效性檢查與脆弱的兩階段初始化順序假設）。

### 2.1 相關語言規則地圖

```text
C++98  constructor exceptions / member initializer list ---- 建構失敗拋例外＋自動解構已建構成員（本篇主角）
C++98  <stdexcept> (invalid_argument / out_of_range)    ---- 表達參數語意與範圍違反的標準例外型別
C++11  = delete / in-class member initializers          ---- 明確禁止不合理的預設建構、防範漏初始化
C++17  std::optional + static factory                   ---- 預期內輸入驗證失敗時的非例外替代設計（筆者補充）
```

---

## 3. 判斷與修正流程

入口：在 code review 看到類別有 `isValid()`／`init()`、部分參數建構子，或建構子未檢查參數就寫入成員變數。

```text
審查一個類別的建構子設計 ->
    呼叫端此刻是否已掌握建立「類別不變式」所需的全部必要資料？
        還沒 -> 延後到資料齊全時再建立物件，不要為了提前宣告而硬寫部分建構子        ## 4.1 / 4.3
        已經齊全 ->
            是否還有「少給欄位」或「無參數」的建構子會留下未初始化／半成品狀態？
                有 -> 移除（或 = delete）部分初始化建構子，在編譯期擋掉殘缺建構     ## 4.1 / 4.3
            所有必要參數在成員初始化清單中是否都經過驗證？
                沒有 -> 抽出 static validateXxx() 驗證函式，不合法立即 throw 例外   ## 4.2 / 4.3
                有 ->
                    類別還保留著多餘的 isValid() 嗎？-> 可移除，存活物件必 100% 合法 ## 4.5
                    呼叫端有準備對應的 try/catch 恢復點嗎？-> 確認可正常攔截並恢復   ## 4.4
                    建構子內還有手動 new 原始指標嗎？-> 改用 RAII 避免中途拋例外洩漏 ## 4.5（見 Mistake 76/77）
```

---

## 4. 詳細分析

### 4.1 Problem：部分初始化與容易漏檢的 `isValid()`（Listing 10.1）

> "This mistaken approach often uses default constructors or those that take a subset of the initialization data. When initialization data is missing, a valid bit is reset to indicate that the object is incomplete or partially initialized. When the missing data is provided, the valid bit is set, indicating complete initialization. This approach works if consistently applied but likely indicates poor decisions and design." — Ch10 §10.2 Mistake 74 / Problem

原書 `Listing 10.1` 的 `Person` 類別同時踩中兩個典型陷阱：一是提供了只傳 `name` 的部分初始化建構子，把內建型別 `age` 留在未初始化狀態；二是雙參數建構子完全不驗證 `age`，期待呼叫端自己記得呼叫 `isValid()`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 10.1，補上標頭檔以便編譯）
#include <iostream>
#include <string>

class Person {
private:
    std::string name;
    int age;
public:
    // ⚠ 錯誤 1：部分初始化建構子，完全沒有初始化 age -> 殘留記憶體垃圾值（UB）
    Person(const std::string& name) : name(name) {}
    // ⚠ 錯誤 2：未驗證 age 是否合理，直接放行 -1
    Person(const std::string& name, int age) : name(name), age(age) {}
    int getAge() { return age; } // 註：原書此處漏標 const
    const std::string& getName() const { return name; }
    bool isValid() const { return age > -1; }
};

int main() {
    // sally 的 age 未初始化：讀取它屬於未定義行為
    Person sally("Sally");
    std::cout << sally.getName() << " is " << sally.getAge()
              << " years old\n";

    // brian 帶入非法值 -1
    Person brian("Brian", -1);
    std::cout << brian.getName();
    if (brian.isValid()) // 這次呼叫端記得檢查
        std::cout << " is " << brian.getAge() << " years old\n";
    else
        std::cout << " is invalid\n";
    // ⚠ 緊接著下一行呼叫端就忘了檢查 isValid()，直接把非法狀態當正常使用
    std::cout << brian.getName() << " is " << brian.getAge()
              << " years old\n";
    return 0;
}
```

對 `sally` 而言，`age` 讀取到的是該塊堆疊記憶體原本殘留的隨機值——只要那個垃圾數字剛好大於 `-1`，連 `sally.isValid()` 都會回傳 `true`，讓一個根本沒初始化完的物件「偽裝成合法」。對 `brian` 而言，雖然第一次有檢查 `isValid()`，但緊接在後的第二行忘了檢查，程式依然面不改色地印出 `Brian is -1 years old`。

### 4.2 Analysis：為什麼靠 `isValid()` 永遠不可靠

> "The code that uses these objects has no guaranteed way to know that these objects are valid and that the class invariant has been honored. Although the validity check is introduced to give that guarantee, it might not be invoked—this would be another good idea that was incompletely thought through." — Ch10 §10.2 Mistake 74 / Analysis

這個錯誤的本質在於**責任歸屬錯置**與**缺乏強制力**：
1. **把不變式的守門責任外包給每個呼叫端**：類別自己把非法物件放出來，卻寄望專案裡數十個甚至數百個使用點每次都記得先問一句 `if (obj.isValid())`。只要有一個人、有一條分支忘記檢查，整個防線就破功。
2. **「能檢查」不等於「強制檢查」**：語言與編譯器不會強迫呼叫端呼叫 `isValid()`；相較之下，建構子拋出例外具有「不可忽略性」（詳見 [10.1 Using exceptions](10.1-using-exceptions.md)），呼叫端不可能拿到一個無效的 `Person` 物件繼續往下跑。

### 4.3 Solution：移除部分建構子，於建構子驗證並拋出例外（Listing 10.2）

> "The class should validate both parameter values to ensure that the state can be guaranteed, and if anything is amiss, it should throw an exception to clearly state that the object cannot be created in a meaningful state. The calling code should always be clear about the object’s validity; the class is responsible for ensuring and enforcing it." — Ch10 §10.2 Mistake 74 / Solution

修正分為兩道防線（對應原書 `Listing 10.2`）：
1. **編譯期防線**：直接移除只收 `name` 的部分初始化建構子，讓 `Person sally("Sally");` 連編譯都過不了，強迫呼叫端湊齊所有必要資訊後再建立物件。
2. **執行期防線**：透過私有的靜態驗證輔助函式 `validateName()` 與 `validateAge()`，在成員初始化清單中就地驗證；若 `name` 為空拋出 `std::invalid_argument`，若 `age < 0` 拋出 `std::out_of_range`：

```cpp
// 正確寫法（節錄自原書 Listing 10.2，補上標頭檔；實際使用時 main() 須加上 try/catch）
#include <iostream>
#include <stdexcept>
#include <string>

class Person {
private:
    std::string name;
    int age;

    // 靜態驗證函式：在成員初始化階段就能先攔截非法資料
    static const std::string& validateName(const std::string& name) {
        if (name.empty())
            throw std::invalid_argument("name must not be empty");
        return name;
    }
    static int validateAge(int age) {
        if (age < 0)
            throw std::out_of_range("age must be non-negative");
        return age;
    }
public:
    // 僅保留完整建構子，直接於初始化清單建立類別不變式
    Person(const std::string& name, int age)
        : name(validateName(name)), age(validateAge(age)) {}
    int getAge() const { return age; }
    const std::string& getName() const { return name; }
};
```

這麼做之後，任何在程式中成功存活下來的 `Person` 物件都**無條件保證**符合類別不變式——呼叫端再也不必提心吊膽猜測物件是否有效，只需要在建構點外圍提供適當的恢復點（`try/catch`）處理建構失敗即可。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch10/code/m074-partial-init-bad.cpp`](code/m074-partial-init-bad.cpp) 與 [`notes/ch10/code/m074-ctor-throw-good.cpp`](code/m074-ctor-throw-good.cpp)）。

**1. 錯誤版（`Listing 10.1`）：`sally` 讀出隨機垃圾值且 `isValid()` 竟然誤判為 `true`！**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch10/code/m074-partial-init-bad.cpp -o /tmp/m074-bad && /tmp/m074-bad
Sally is 1105366664 years old (isValid=true)
Brian is invalid
Brian is -1 years old
```

換成 `-O2` 編譯後，`sally` 的 `age` 又變成截然不同的負數垃圾值（`g++ 11.4` 甚至未給任何警告），完美展示 UB 的不可預測性：

```text
$ g++ -std=c++20 -Wall -Wextra -O2 notes/ch10/code/m074-partial-init-bad.cpp -o /tmp/m074-bad-o2 && /tmp/m074-bad-o2
Sally is -880632224 years old (isValid=false)
Brian is invalid
Brian is -1 years old
```

**2. 修正版（`Listing 10.2`＋恢復點＋子物件自動解構追蹤，搭配 ASan／UBSan）：0 警告、0 洩漏**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch10/code/m074-ctor-throw-good.cpp -o /tmp/m074-good && /tmp/m074-good
=== 1. 合法資料：建構成功，物件必符合類別不變式 ===
Sally is 27 years old

=== 2. 非法資料：建構子拋出例外，由恢復點捕獲 ===
捕獲建構失敗（out_of_range）：age must be non-negative
捕獲建構失敗（invalid_argument）：name must not be empty

=== 3. 驗證中途拋出例外時的子物件清理順序 ===
  [TrackedName] 已建構: Ghost
  [TrackedName] 自動解構: Ghost
捕獲例外：age must be non-negative（注意：TrackedName 已自動解構，AuditedPerson 解構子未呼叫）
```

請特別留意第 3 段的輸出：當 `validateAge(-5)` 在成員初始化清單中途拋出例外時，已經先建構完成的 `TrackedName` 成員會被 C++ 執行期自動解構（不會洩漏資源），而 `AuditedPerson` 自身的解構子完全不會執行——因為這個非法物件從未誕生。

### 4.5 筆者補充：兩階段初始化、半建構洩漏陷阱與原書勘誤

*(筆者補充)* 實務上把「建構子拋例外」用到生產環境時，務必一併掌握以下四件事：

1. **為什麼「建構子拋例外」需要搭配 RAII（預告 Mistake 76 & 77）**：從 §4.4 第 3 段可以看到，建構子拋例外時「**已建構成員的解構子會跑，但類別自己的解構子不會跑**」。因此若建構子裡用的是 `std::string`、`std::unique_ptr` 這類 RAII 成員，它們會自動清理；但如果你在建構子裡直接手動 `new` 兩塊原始指標，第二個 `new` 拋例外時第一個指標就不會被 `~Class()` 釋放，立刻造成記憶體洩漏！這正是後續 Mistake 76 與 Mistake 77 的核心主題。
2. **成員初始化清單與 function-try-block**：若需要在建構子捕捉成員初始化清單拋出的例外（例如記錄日誌或轉譯例外型別），C++ 提供建構子函式級 try 區塊（`Person(...) try : name(...), age(...) {} catch (...) { ... }`）；但請注意，建構子的 function-try-block 結束時**一定會自動重新拋出原例外**（你無法吞掉例外假裝建構成功）。
3. **移除冗餘的 `isValid()`**：在原書 `Listing 10.2` 裡，雖然建構子已驗證所有欄位且類別沒有任何 mutator，但第 192 行仍留著 `bool isValid() const { return age > -1; }`。既然類別不變式已確保每個存活物件的 `age >= 0`，這支 `isValid()` 已永遠回傳 `true`，實務上應一併刪除以免誤導呼叫端以為物件還可能無效。
4. **原書小註記／勘誤**：
   - `Listing 10.1` 省略 `#include <iostream>` 與 `<string>`，且 `Person::getAge()` 漏標 `const`（`Listing 10.2` 已補上 `const`）。
   - `Listing 10.2` 省略 `#include <iostream>`、`<string>`、`<stdexcept>`，且 `main()` 呼叫 `Person brian("Brian", -1);` 時未包 `try/catch`（直接執行會因未捕獲例外呼叫 `std::terminate()`）。
   - `Solution` 首段文字 `"This point is yet another argument for overusing default constructors."` 屬小筆誤，依文意應為 `"against overusing default constructors"`（反對過度使用預設建構子）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 部分初始化建構子（partial-default constructor） | 僅接收部分必要資料、把其餘成員留待事後補齊（或未初始化）的建構子 |
| 有效旗標（valid bit / `isValid()`） | 用來標記半成品物件是否已完成初始化的狀態旗標，常伴隨兩階段初始化反模式 |
| 殭屍物件（zombie object） | 雖然建構子已返回、但內部狀態不完整或違反類別不變式的無效物件 |
| 成員初始化清單（member initializer list） | 建構子標頭冒號後的初始化語法，於進入建構子函式體前直接建構各基底與成員子物件 |
| 兩階段初始化（two-phase initialization） | 先以預設建構子造出空殼物件、再要求呼叫端手動呼叫 `init()` 才算有效的設計反模式 |
| 函式級 try 區塊（function-try-block） | 包裹整個建構子（含成員初始化清單）的 `try/catch` 語法，用於記錄或轉譯初始化階段例外 |

---

## 6. 重點整理

**原書 Recommendations**
- 在掌握所有必要資訊之前，絕不要提前建構物件；資訊不足就無法建立類別不變式。
- 當建構參數不合法，或其他失敗導致建構子無法正確完成時，務必從建構子**拋出例外**。
- 呼叫端應預期建構可能失敗，並事先規劃與實作對應的錯誤處理（恢復點）。

**筆者實務補充**
- 建構子改採驗證並拋出例外後，記得一併刪除多餘的 `isValid()` 介面，並把類別內的所有資源成員改成 RAII（如智慧指標／標準容器），確保中途拋例外也不漏資源。

- **See also**：
  - [Mistake 44：Failing to maintain the class invariant](../ch07/m044-failing-to-maintain-the-class-invariant.md)（理解類別不變式及其重要性）
  - [Mistake 49：Overusing default constructors](../ch07/m049-overusing-default-constructors.md)（為何許多情境下不該濫用預設建構子）
  - [Mistake 60：Failing to initialize all instance variables](../ch08/m060-failing-to-initialize-all-instance-variables.md)（必須初始化所有實例變數的原因）
  - [Mistake 76：Allowing resource leaks when using exceptions](m076-allowing-resource-leaks-when-using-exceptions.md)（建構子拋出例外時如何避免已配置的動態資源洩漏）
- **所以呢**：既然建構子遇到錯誤就應該果斷拋出例外，那反過來看，**解構子遇到錯誤時也能比照辦理嗎？** 下一篇 **Mistake 75** 將揭曉為什麼「從解構子往外拋例外」不但不能提升正確性，反而幾乎保證讓整個程式直接呼叫 `std::terminate()` 墜毀。
