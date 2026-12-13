# Mistake 58：在建構子與解構子中呼叫虛擬函式（Calling virtual functions in constructors and destructors）

> 原書：Ch8 §8.9（Part 3 Classic (premodern) C++ ／ 第 8 章 Maintaining the class invariant）｜分類：正確性（correctness）｜最低標準：C++98

在 C++ 的建構子（constructor）或解構子（destructor）裡呼叫虛擬函式（virtual function），程式不會報錯，但完全不會出現你預期的多型（polymorphism）行為——它只會呼叫到「目前正在建構或解構的那一層類別」的版本，而不會動態派發（dynamic dispatch）到最衍生類別（most derived class）。更糟的是，如果呼叫的剛好是尚未實作的純虛擬函式（pure virtual function），程式甚至會在執行期直接崩潰或觸發未定義行為（undefined behavior, UB）。

---

## 1. 基本概念

- **執行期多型（runtime polymorphism）**：基底類別定義共同介面（虛擬函式），衍生類別各自覆寫（override）實作；當透過基底指標或參考呼叫虛擬函式時，執行期會透過物件內的虛擬表指標（`vptr`）查虛擬函式表（`vtable`），由下而上找到最精確的覆寫版本。
- **建構與解構的嚴格順序**：假設有三層繼承 `Person` → `Student` → `GradStudent`。建立 `GradStudent` 時，建構順序一定由最上層基底往下（`Person()` → `Student()` → `GradStudent()`）；銷毀時則嚴格反過來（`~GradStudent()` → `~Student()` → `~Person()`）。
- **建構／解構期間的動態型別（dynamic type）演變**：在 C++ 裡，物件「目前是什麼型別」取決於現在正在執行哪一層的建構子或解構子。每進入一層建構子，編譯器會把 `vptr` 指向該層的 `vtable`；每退回一層解構子，`vptr` 也會同步退回該層的 `vtable`。
- **物件生命週期四個階段中呼叫虛擬函式的行為比較** *(筆者補充：整理自 C++ 標準 `[class.cdtor]/4` 與原書模型)*：

| 物件階段 | `vptr` 指向哪張 `vtable` | 衍生類別成員狀態 | 呼叫虛擬函式（含間接呼叫）的結果 |
| --- | --- | --- | --- |
| 基底建構子執行中 | 當前基底類別的 `vtable` | **尚未建構**（不可存取） | 呼叫基底版本（不會派發到衍生）；若是純虛擬函式則屬 UB／崩潰 |
| 衍生建構子執行中 | 該衍生類別的 `vtable` | 僅建構到該層（更底層仍未建構） | 呼叫該層版本；在建構完畢前類別不變式尚未完全成立 |
| 建構完成後（正常使用期） | 最衍生類別的 `vtable` | 全部成員皆已初始化且合法 | **正確動態派發**至最衍生類別覆寫（多型正常運作） |
| 基底解構子執行中 | 退回該基底類別的 `vtable` | **已經銷毀**（不可存取） | 呼叫基底版本（不再派發到衍生）；若是純虛擬函式則屬 UB／崩潰 |

> "When a constructor or destructor is executing, the object is either in the process of being constructed or destroyed. Since the object still needs to be entirely constructed, it cannot be considered ready, and the class invariant is not guaranteed." — Ch8 §8.9 Mistake 58

---

## 2. 錯誤長什麼樣（全景）

![建構與解構期間 GradStudent 物件的 vptr 切換與成員有效狀態](figs/m058-vptr-transition.png)

- **辨識特徵（code smell）**：
  - 在建構子或解構子內**直接**呼叫 `virtual` 函式，或**間接**呼叫一個非虛擬輔助函式（如 `print()`、`init()`、`log()`），而那個輔助函式裡面又呼叫了 `virtual` 函式。
  - **編譯器警告**：若只是**間接**呼叫（例如 `Person()` 呼叫 `print()`，`print()` 再呼叫 `getHonorific()`），`g++ -Wall -Wextra` **不會發出任何警告**！只有直接從建構子／解構子呼叫「沒有定義的純虛擬函式」時，編譯器／連結器才可能報錯（`undefined reference` 或執行期 `pure virtual method called`）。
  - **Sanitizer 訊息**：呼叫已實作的虛擬函式屬於 C++ 明確定義的行為（只是不符合多型直覺），因此 ASan／UBSan **不會**報錯；但這類邏輯錯誤往往造成輸出異常、初始化漏掉衍生欄位或資源清理不完全。
- **出事層級**：**執行期（runtime）**（邏輯錯誤、靜默呼叫到錯的版本；若涉及純虛擬函式則在連結期失敗或執行期 `SIGABRT` 崩潰）。

### 2.1 相關語言規則地圖

```text
C++98  [class.cdtor]/4 建構與解構期間虛擬呼叫規則 ---- 動態型別為當前建構／解構中之類別（本篇核心）
C++98  [class.abstract] 純虛擬函式於建構／解構被間接呼叫 ---- 未定義行為（GCC 執行期觸發 __cxa_pure_virtual）
C++11  override / final / virtual ~Base() = default  ---- 明確標示覆寫並確保多型基底具虛擬解構子
C++11  std::make_unique + 工廠函式（Factory）          ---- 若建立後必須執行多型初始化的標準解法
```

---

## 3. 判斷與修正流程

入口：在 code review 看到建構子或解構子內直接或間接（透過其他成員函式）呼叫了 `virtual` 函式。

```text
看到建構子或解構子內呼叫成員函式（例：print() / init() / cleanup()）->
    該函式本身是 virtual，或其呼叫鏈中有呼叫任何 virtual 函式嗎？
        不是 -> 安全（仍須確認只存取該層已初始化／尚未銷毀的成員）
        是 -> ⚠ 違反本條規則：建構／解構期間不會動態派發到衍生類別      ## 4.1 / 4.2
            需要執行多型動作的時機是什麼？
                「物件建立後」才需要（例：印出、註冊、啟動）->
                    移出建構子，由呼叫端在建構完成後呼叫                ## 4.3
                    若不願依賴呼叫端記得呼叫 -> 封裝為工廠函式          ## 4.4 / 4.5
                「建構當下」就需要衍生資訊（例：頭銜、設定值）->
                    改由衍生建構子把值當作參數往上傳給基底建構子        ## 4.5
                「解構期間」需要清理資源 ->
                    各層解構子只清理自己擁有的資源（RAII），絕不呼叫 virtual ## 4.3 / 4.5
```

![GradStudent 建構呼叫順序：建構子內呼叫 print() vs 建構完成後呼叫](figs/m058-ctor-flow.png)

---

## 4. 詳細分析

### 4.1 Problem：在建構子中透過非虛擬函式間接呼叫虛擬函式（Listing 8.17）

> "Each constructor initializes its instance variables and then calls the print method. As this method executes, it calls the virtual getHonorific method. The output shows that each call to print outputs a different message." — Ch8 §8.9 Mistake 58 / Problem

原書 `Listing 8.17` 建立了一個三層繼承體系：`Person` → `Student` → `GradStudent`，每一層各自覆寫 `getHonorific()` 回傳不同頭銜。作者在每一層建構子初始化完成後呼叫了 `print()`，而 `print()` 會呼叫虛擬函式 `getHonorific()`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 8.17，補上 #include 並移除印刷殘留的 #A 標記）
#include <iostream>
#include <string>

class Person {
private:
    std::string name;
public:
    // ⚠ 建構子中呼叫 print()，間接呼叫了虛擬函式 getHonorific()
    Person(const std::string& name) : name(name) { print(); }
    void print() const { std::cout << getHonorific() << name << '\n'; }
    const std::string getName() const { return getHonorific() + name; }
    virtual std::string getHonorific() const { return ""; }
};

class Student : public Person {
private:
    std::string year;
public:
    // ⚠ 呼叫 print() 時，GradStudent 層根本還沒開始建構
    Student(const std::string& name, const std::string& year)
        : Person(name), year(year) { print(); }
    std::string getHonorific() const { return year + " "; }
};

class GradStudent : public Student {
private:
    bool candidate;
public:
    // ⚠ 只有到最外層才終於呼叫到 GradStudent::getHonorific()
    GradStudent(const std::string& name, const std::string& year,
                bool candidate)
        : Student(name, year), candidate(candidate) { print(); }
    std::string getHonorific() const {
        return candidate ? "candidate " : "";
    }
};

int main() {
    GradStudent aimee("Aimee", "second year", true);
    return 0;
}
```

如果開發者誤以為建構 `GradStudent` 物件時，`Person()` 與 `Student()` 裡的 `print()` 會多型呼叫到 `GradStudent::getHonorific()`，實際跑出來的結果會完全打破預期——三層建構子各自印出完全不同的頭銜。

### 4.2 Analysis：為什麼 C++ 刻意禁止建構／解構期間的衍生派發

> "The code’s result shows that after each part is constructed, its version of the getHonorific is called, not the actual type’s version because the instance has not yet been fully constructed. Therefore, the version and result of the virtual function depend entirely on which part of the object is calling the method." — Ch8 §8.9 Mistake 58 / Analysis

為什麼 C++ 要這樣設計，而不是直接派發到 `GradStudent::getHonorific()`？只要想想記憶體裡的物件狀態就一清二楚了：

1. **衍生類別的成員根本還沒誕生**：當 `Person::Person()` 執行 `print()` 時，`Student::year`（一個 `std::string`）與 `GradStudent::candidate`（一個 `bool`）都**還沒有被建構**！如果此時 C++ 竟然允許呼叫 `Student::getHonorific()` 去讀取 `year + " "`，或呼叫 `GradStudent::getHonorific()` 去讀取 `candidate`，那等於直接存取未初始化的物件記憶體，立刻釀成嚴重的未定義行為或記憶體崩潰。
2. **`vptr` 隨建構層級逐層更新**：
   - 進入 `Person()`：`vptr` 設為 `Person` 的 `vtable`，因此 `getHonorific()` 呼叫 `Person::getHonorific()`，印出 `Aimee`。
   - 進入 `Student()`：`vptr` 更新為 `Student` 的 `vtable`，因此印出 `second year Aimee`。
   - 進入 `GradStudent()`：`vptr` 更新為 `GradStudent` 的 `vtable`，此時才印出 `candidate Aimee`。
3. **解構時完全鏡像反演**：當 `aimee` 離開作用域開始解構，`~GradStudent()` 執行完畢並銷毀 `candidate` 後，進入 `~Student()` 時 `vptr` 已經退回 `Student` 的 `vtable`；進入 `~Person()` 時 `year` 與 `candidate` 都已銷毀，`vptr` 也退回 `Person` 的 `vtable`。

換句話說，C++ 的這項規則其實是為了**保護程式不要踩到未建構或已銷毀的衍生狀態**；真正錯的是「在物件還沒準備好（或正在拆除）的時候去呼叫需要多型行為的虛擬函式」。

### 4.3 Solution：等到物件完整建構完成後再呼叫虛擬函式（Listing 8.18）

> "The solution is to call virtual functions once the object is entirely constructed. Only then will the virtual function table be initialized appropriately, and the behavior will correctly be polymorphic." — Ch8 §8.9 Mistake 58 / Solution

解構子亦然，原書特別提醒：

> "If a virtual method is called during destruction, state information in the most derived class may be invalid, depending on the behavior of its destructor. However, virtual methods would expect this data to be in a valid state. Since this cannot be guaranteed, virtual methods in a destructor should always be avoided." — Ch8 §8.9 Mistake 58 / Solution

修正方式是把 `print()` 從所有建構子中移除，讓建構子專心初始化各自層級的成員變數；等物件完整建立、類別不變式（class invariant）全部成立後，再呼叫多型函式：

```cpp
// 正確寫法（節錄自原書 Listing 8.18，補上標頭檔、virtual 解構子與 override）
class Person {
private:
    std::string name;
public:
    Person(const std::string& name) : name(name) {}
    virtual ~Person() = default; // 遵守 Mistake 57：多型基底類別提供虛擬解構子
    void print() const { std::cout << getHonorific() << name << '\n'; }
    std::string getName() const { return getHonorific() + name; }
    virtual std::string getHonorific() const { return ""; }
};

class Student : public Person {
private:
    std::string year;
public:
    Student(const std::string& name, const std::string& year)
        : Person(name), year(year) {}
    std::string getHonorific() const override { return year + " "; }
};

class GradStudent : public Student {
private:
    bool candidate;
public:
    GradStudent(const std::string& name, const std::string& year,
                bool candidate)
        : Student(name, year), candidate(candidate) {}
    std::string getHonorific() const override {
        return candidate ? "candidate " : "";
    }
};

int main() {
    GradStudent aimee("Aimee", "second year", true);
    // 建構完畢後再呼叫：此時 vptr 指向 GradStudent vtable，正確多型派發
    aimee.print();
    return 0;
}
```

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch08/code/m058-virtual-in-ctor-dtor.cpp`](code/m058-virtual-in-ctor-dtor.cpp) 與 [`notes/ch08/code/m058-fixed.cpp`](code/m058-fixed.cpp)）。

**1. 錯誤版（同時觀察建構與解構的 `vptr` 切換）：0 編譯警告，但六次印出完全對稱地退化**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch08/code/m058-virtual-in-ctor-dtor.cpp -o /tmp/m058-bad && /tmp/m058-bad
[建構 Person]      Aimee
[建構 Student]     second year Aimee
[建構 GradStudent] candidate Aimee
[解構 ~GradStudent] candidate Aimee
[解構 ~Student]    second year Aimee
[解構 ~Person]     Aimee
```

可以看到，整個過程中編譯器**完全沒有發出任何警告**，且建構與解構兩段輸出呈完美鏡像：在 `Person` 層永遠只看到 `""`，在 `Student` 層永遠只看到 `"second year "`，唯有在最衍生層才看到 `"candidate "`。

**2. 修正版（含基底參考多型呼叫與工廠函式示範，加上 ASan／UBSan）：0 警告、0 洩漏**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m058-fixed.cpp -o /tmp/m058-fixed && /tmp/m058-fixed
=== 1. 原書 Listing 8.18：建構完成後呼叫 print() ===
candidate Aimee
=== 2. 透過基底參考多型呼叫 ===
candidate Aimee
=== 3. 工廠函式（建構完成後立刻多型初始化/印出）===
third year Bob
```

### 4.5 筆者補充：實務替代方案、ABI 實作細節與原書勘誤

*(筆者補充)* 以下四點在實務開發與閱讀原書時特別值得留意：

1. **如果設計上真的需要在「建立物件時」執行多型邏輯怎麼辦？** 業界最常見有兩種解法（參考 *Effective C++* Item 9 與 C++ Core Guidelines C.82）：
   - **由下往上傳遞參數**：把原本想靠虛擬函式取得的資訊，改由衍生類別在初始化串列中以參數（或透過 `static` 輔助函式計算後）往上傳給基底建構子，因為參數求值不依賴尚未建構的成員狀態。
   - **工廠函式（Factory Function）＋二階段初始化**：如 `code/m058-fixed.cpp` 中的 `createAndAnnounce<T>()`，在工廠函式裡先完成 `std::make_unique<T>(...)` 建構，緊接著立刻呼叫多型函式 `obj->print()` 或 `obj->postInit()`，既保證完整建構，又不怕呼叫端忘記呼叫。
2. **間接呼叫純虛擬函式的慘劇**：若把 `Person::getHonorific()` 改成純虛擬函式 `= 0` 且未提供函式體，而在 `Person()` 裡透過 `print()` 間接呼叫它，編譯與連結甚至會全部通過，但在執行期 GCC 會直接呼叫 `__cxa_pure_virtual()`，印出 `pure virtual method called` 並以 `SIGABRT` 中止行程。
3. **關於原書對 `vptr` 的概念性說明**：原書在背景段提到 `"a pointer per virtual function is used to reference the proper virtual function"`，同時也註明這只是概念模型（`"this is not technically true"`）。實際上在主流 C++ ABI（Itanium C++ ABI、MSVC ABI）中，每個多型物件內只存**一個** `vptr`（多重繼承時每個多型基底子物件各有一個），指向編譯期為該類別產生的整張靜態 `vtable`，而不會為每個虛擬函式各自存一個指標。
4. **原書小註記／勘誤**：
   - `Listing 8.17` 與 `Listing 8.18` 皆省略 `#include <iostream>` 與 `#include <string>`。
   - `Listing 8.17` 中 `Person` 建構子行尾多出了一個未移除的排版標記 `#A`（`name(name) { print(); }    #A`），直接複製無法編譯。
   - `Listing 8.17` 與 `Listing 8.18` 的 `Person` 類別宣告了虛擬函式 `getHonorific()`，卻都忘了宣告 `virtual ~Person()`，違反了前一節剛講完的 Mistake 57（本機修正範例已補齊 `virtual ~Person() = default;`）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 執行期多型（runtime polymorphism） | 透過基底類別介面（虛擬函式）在執行期依物件實際動態型別派發到對應實作的機制 |
| 建構順序（construction order） | 繼承體系中由最上層基底類別逐層往下到最衍生類別的初始化順序 |
| 解構順序（destruction order） | 與建構嚴格相反，由最衍生類別逐層往上回到最上層基底類別的銷毀順序 |
| 純虛擬函式（pure virtual function） | 以 `= 0` 宣告的虛擬函式；在建構子或解構子中間接呼叫未定義的純虛擬函式屬 UB（常導致執行期崩潰） |
| 工廠函式（factory function） | 負責建立物件並於建構完成後執行必要後續初始化（如多型呼叫）的封裝函式 |
| 類別不變式（class invariant） | 物件在完整建構後至開始解構前必須恆常成立的內部狀態一致性條件 |

---

## 6. 重點整理

**原書 Recommendations**
- 確保在物件完整建構完成之前，絕不呼叫該類別的任何虛擬函式；**永遠不要在建構子內（直接或間接）呼叫虛擬函式**。
- 牢記建構順序會決定當下成員狀態的有效性以及實際會被呼叫的虛擬函式版本；務必讓建構流程全部跑完後再呼叫虛擬函式。
- 牢記解構順序同樣會影響虛擬函式所能存取的狀態——衍生層成員極可能已被銷毀或處於無效狀態；**一旦開始解構，絕不再呼叫任何虛擬函式**。

**筆者實務補充**
- 在建構子或解構子呼叫任何輔助函式（例如 `print()`、`init()`）前，務必順著呼叫鏈往下查到底，確認整條鏈上沒有藏著任何 `virtual` 函式；若建立後必須執行多型動作，改用工廠函式或由衍生建構子把資料往上傳給基底建構子。

- **See also**：
  - [Mistake 57：Failing to use virtual destructors in polymorphic base classes](m057-failing-to-use-virtual-destructors-in-polymorphic.md)（多型基底類別務必提供虛擬解構子）
- **所以呢**：單一物件的多型靠的是「完整建構後的指標／參考 + 虛擬函式」；但如果你因此以為「基底指標可以指向衍生類別物件，那基底陣列應該也能拿來裝衍生類別陣列吧？」——下一篇 Mistake 59 會展示為什麼這個看似合理的推論會直接引爆靜默的記憶體錯位！
