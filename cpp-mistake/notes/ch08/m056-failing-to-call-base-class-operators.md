# Mistake 56：衍生類別忘記呼叫基底類別運算子（Failing to call base class operators）

> 原書：Ch8 §8.7（Part 3 Classic (premodern) C++ ／ 第 8 章 Maintaining the class invariant）｜分類：正確性（correctness）｜最低標準：C++98（移動指定運算子與 `= default` 需 C++11）

在繼承階層中，衍生類別物件是由基底類別子物件（base subobject）與衍生類別成員共同組成的複合體。一旦你在衍生類別裡**自訂**了複製指定運算子（copy assignment operator）卻忘了主動呼叫基底類別的 `operator=`，編譯器既不會報錯也不會警告，程式還會照常執行——但基底類別的私有成員完全沒有被複製，最後默默拼裝出「前半段是舊物件、後半段是新物件」的半殘資料。

---

## 1. 基本概念

- **組合物件（composite object）與基底子物件（base subobject）**：當 `Student` 繼承自 `Person` 時，每個 `Student` 物件在記憶體中都完整包含一個 `Person` 基底子物件（存有 `name`）以及 `Student` 自己的衍生欄位（存有 `gpa`）。複製或指定一個 `Student`，必須同時處理這兩個部分。
- **預設運算子 vs 自訂運算子的關鍵差異**：如果衍生類別**沒有**自己寫 `operator=`，編譯器自動產生的預設版本會**自動先呼叫基底類別的 `operator=`**，再逐一複製衍生類別成員；但只要你一動手自訂 `Derived::operator=`，編譯器就會把全部責任交給你——你沒寫基底類別的呼叫，它就真的不會執行。
- **封裝與 `private` 限制**：基底類別的成員（例如 `Person::name`）通常是 `private`，衍生類別根本無權直接存取，只能透過呼叫 `Base::operator=(o)` 委派基底類別自己完成複製。
- **繼承階層中五種特殊成員／運算子的基底呼叫規則**：

| 成員函式／運算子 | 編譯器預設產生時會呼叫基底嗎？ | 手寫自訂時會自動呼叫基底嗎？ | 衍生類別手寫時的正確做法 | 執行順序 |
| --- | --- | --- | --- | --- |
| 一般建構子 | 呼叫基底預設建構子 | 若未寫初始化串列，僅隱式呼叫基底預設建構子 | 在初始化串列明確寫 `: Base(args...)` | Base → Derived |
| 複製建構子 | 會（呼叫 `Base(o)`） | **不會呼叫複製版**（會誤呼叫基底預設建構子！） | 初始化串列明確寫 `: Base(o)` | Base → Derived |
| 複製指定運算子 `operator=` | 會（呼叫 `Base::operator=(o)`） | **完全不會**（本篇主角！） | 函式內先呼叫 `Base::operator=(o);` | Base → Derived |
| 移動指定運算子 `operator=(T&&)` | 會（呼叫 `Base::operator=(move(o))`） | **完全不會** | 函式內先呼叫 `Base::operator=(std::move(o));` | Base → Derived |
| 解構子 `~Derived()` | 會（自動連鎖 `~Base()`） | **會**（由編譯器自動安插在結尾） | 不需也不可手動呼叫 `~Base()`（但多型基底須加 `virtual`） | Derived → Base |

> "The respective class constructors, destructors, and operators must correctly manage the individual data parts of each class in the hierarchy. The correct operation of the copy assignment operator is easy to overlook." — Ch8 §8.7 Mistake 56

---

## 2. 錯誤長什麼樣（全景）

![衍生類別組合物件指定（louise = thelma;）的記憶體狀態比較](figs/m056-composite-assign.png)

- **辨識特徵（code smell）**：
  - 衍生類別（`class Derived : public Base`）自行定義了 `Derived& operator=(const Derived& o)`（或移動指定 `operator=(Derived&& o)`、比較運算子 `operator==`），函式本體裡卻只處理了衍生類別自己的欄位，完全看不到 `Base::operator=(...)` 的呼叫。
  - 類別明明沒有管理任何裸資源（像 `Student` 只有一個 `double gpa`），卻手動重寫了 `operator=`，反倒把編譯器原本會自動呼叫基底的功能弄丟了。
  - **編譯器警告**：即使開滿 `-Wall -Wextra`，主流編譯器對「自訂 `operator=` 漏呼叫 `Base::operator=`」**預設完全沒有警告**（不像自訂複製建構子漏寫基底呼叫時 `-Wextra` 會警告）。
  - **Sanitizer 訊息**：AddressSanitizer 與 UBSan **完全抓不到**，因為程式沒有越界存取、也沒有未定義行為——它只是靜靜地產出邏輯錯誤的「混合物件」。
- **出事層級**：**執行期（runtime）**（靜默邏輯錯誤／資料不一致；在 `std::vector` 或陣列元素彼此指定時幾乎沒有明顯破綻，極難除錯）。

### 2.1 相關語言規則地圖

```text
C++98  衍生類別自訂 operator=            ---- 編譯器不會自動呼叫基底類別 operator=，須顯式寫 Base::operator=(o)
C++98  建構／運算子 vs 解構順序對稱原則   ---- 建構、複製、指定一律 Base → Derived；解構一律 Derived → Base
C++11  = default / Rule of Zero         ---- 若無客製資源管理需求，交由編譯器預設產生最不易遺漏基底
C++11  移動指定中的 std::move(o)         ---- 具名右值參考參數 o 是左值，呼叫基底移動指定必須包 std::move(o)
```

---

## 3. 判斷與修正流程

入口：在 code review 看到一個繼承自基底類別的衍生類別，正準備自訂 `operator=`（或其他運算子）。

```text
檢查衍生類別是否真的需要自訂 operator=（例如有動態資源、不變式驗證或自訂語意）？
    不需要（成員皆為普通值型別或 RAII 物件）->
        直接省略不寫，或明確宣告 Derived& operator=(const Derived&) = default;  ## 4.2 / 4.5
    需要自訂 ->
        自訂的是複製指定 operator=(const Derived& o) 嗎？
            是 -> 檢查自身指定後，第一件事先呼叫 Base::operator=(o);              ## 4.1 / 4.3
                  再複製衍生類別自己的成員，最後 return *this;                    ## 4.3 / 4.4
        自訂的是移動指定 operator=(Derived&& o) noexcept 嗎？
            是 -> 檢查自身指定後，先呼叫 Base::operator=(std::move(o));           ## 4.4 / 4.5
                  （不可只寫 o，否則會偷偷退化成呼叫基底的 copy 版本！）          ## 4.5
        是多型基底類別階層（供基底指標／參考多型使用）嗎？
            是 -> 考慮將基底複製／移動指定設為 protected 或 = delete 防物件切片   ## 4.5
```

![louise = thelma; 呼叫流程比較](figs/m056-assign-seq.png)

---

## 4. 詳細分析

### 4.1 Problem：衍生類別只複製自己，把基底類別拋在腦後（Listing 8.13）

> "The developer of the Student class is careful to implement code that addresses the specialized knowledge in that class but might overlook similar knowledge in the base class. The instance variables in the base class are private and inaccessible to the derived class; therefore, the derived class cannot adequately copy those values." — Ch8 §8.7 Mistake 56 / Problem

原書 `Listing 8.13` 定義了基底類別 `Person`（私有成員 `name`）與衍生類別 `Student`（私有成員 `gpa`）。`Student` 自訂了 `operator=` 並乖乖寫了自我指定檢查與 `gpa = o.gpa;`，卻忘了呼叫 `Person::operator=(o)`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 8.13，補上標頭檔以便編譯）
#include <iostream>
#include <string>

class Person {
private:
    std::string name;
public:
    Person(const std::string& name) : name(name) {}
    const std::string& getName() { return name; }
};

class Student : public Person {
private:
    double gpa;
public:
    Student(const std::string& name, double gpa) : Person(name), gpa(gpa) {}
    Student& operator=(const Student& o) {
        if (this == &o)
            return *this;
        // ⚠ 關鍵錯誤：完全沒呼叫 Person::operator=(o)，基底的 name 不會被複製！
        gpa = o.gpa;
        return *this;
    }
    double getGpa() const { return gpa; }
};

int main() {
    Student thelma("Thelma", 3.85);
    Student louise("Louise", 3.75);

    louise = thelma;
    std::cout << thelma.getName() << ' ' << thelma.getGpa() << '\n';
    std::cout << louise.getName() << ' ' << louise.getGpa() << '\n';
}
```

程式編譯與執行全都安然無恙，但印出來的結果卻是：

```text
Thelma 3.85
Louise 3.85
```

`louise` 拿走了 `thelma` 的高分 GPA（`3.85`），名字卻依然停留在 `"Louise"`——正如原書調侃的，對學生來說或許很划算，但對程式正確性而言卻是災難。

### 4.2 Analysis：為什麼「刪掉自訂 `operator=`」反而就對了？

> "The default copy assignment operator written by the compiler ensures the base class copy assignment operator is called before it does the member-wise copy of the data fields of the derived class. This tiny, yet critical, fact is essential for proper operation. Because a derived object is a composite of all base classes and the derived class, when a copy or assignment of one piece of the composite is attempted, it must ensure every piece has its copy or assignment operation performed." — Ch8 §8.7 Mistake 56 / Analysis

這個錯誤之所以隱蔽，背後有兩個語言特性推波助瀾：
1. **建構子強迫你面對基底，運算子卻不會**：寫衍生類別建構子時，只要基底類別沒有預設建構子，你沒寫 `: Person(name)` 就會直接編譯失敗；但寫 `Student::operator=` 時，編譯器不會強迫你呼叫 `Person::operator=`，因此非常容易遺漏。
2. **一自訂就失去自動串接**：如果把 `Student::operator=` 整個刪掉，編譯器合成的預設版本反而會自動先執行 `Person::operator=(o)` 再複製 `gpa`，程式立刻變正確。但只要開發者為了某項需求（例如額外驗證、資源管理或紀錄日誌）自訂了 `operator=`，就必須扛起「負責讓階層裡每一層都完成指定」的責任。

### 4.3 Solution：先明確呼叫基底類別運算子，再處理衍生欄位（Listing 8.14）

> "The copy assignment operator ensures its base class copy assignment operator is called and passes the parameter as an argument to ensure that all instances higher in the hierarchy are handled. The theme established by the construction order of objects is once again manifested: the base class always constructs, copies, or assigns first, followed by the same operation in the derived class." — Ch8 §8.7 Mistake 56 / Solution

修正方式非常明確：在衍生類別的 `operator=` 檢查完自我指定後，**第一件事就先呼叫 `Person::operator=(o);`**（若有多重繼承，則依序呼叫每一個直接基底類別），再複製衍生類別自己的成員：

```cpp
// 正確寫法（節錄自原書 Listing 8.14）
class Student : public Person {
private:
    double gpa;
public:
    Student(const std::string& name, double gpa) : Person(name), gpa(gpa) {}
    Student& operator=(const Student& o) {
        if (this == &o)
            return *this;
        Person::operator=(o); // ① 先呼叫基底類別的複製指定運算子（處理所有上層階層）
        gpa = o.gpa;          // ② 再複製衍生類別自己的成員
        return *this;
    }
    double getGpa() const { return gpa; }
};
```

這套呼叫順序也呼應整個繼承體系的一貫法則：
- **建構、複製、指定**：由**最上層基底類別**一路往下到**最衍生類別**（Base → Derived），因為衍生類別的狀態與不變式可能依賴基底先就位。
- **解構**：嚴格相反，由**最衍生類別**一路往上清理到**最上層基底類別**（Derived → Base）。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch08/code/m056-missing-base-op.cpp`](code/m056-missing-base-op.cpp) 與 [`notes/ch08/code/m056-call-base-op.cpp`](code/m056-call-base-op.cpp)）。

**1. 錯誤版（漏呼叫 `Person::operator=(o)`）：開滿 `-Wall -Wextra` 依然 0 警告，靜默產出混合資料**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch08/code/m056-missing-base-op.cpp -o /tmp/m056-bad && /tmp/m056-bad
Thelma 3.85
Louise 3.85
```

**2. 修正版（原書 Listing 8.14 + C++11 移動指定 + Rule of Zero `= default`）：0 警告、資料完全一致**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m056-call-base-op.cpp -o /tmp/m056-good && /tmp/m056-good
=== 1. 原書 Listing 8.14：明確呼叫 Person::operator=(o) ===
Thelma 3.85
Thelma 3.85
=== 2. 移動指定：Person::operator=(std::move(o)) ===
moved: Thelma 3.85
=== 3. Rule of Zero（= default 自動呼叫基底類別） ===
Alice 4
```

### 4.5 筆者補充：移動指定的 `std::move` 陷阱、Rule of Zero 與原書小註記

*(筆者補充)* 以下四點原書未深入展開，但在現代 C++ 實務上極常踩到：

1. **自訂移動指定運算子時，呼叫基底別漏了 `std::move(o)`**：
   - 在 `Student& operator=(Student&& o) noexcept` 裡面，雖然參數 `o` 的型別是右值參考 `Student&&`，但因為 `o` **有名字**，在表達式中它是一個**左值（lvalue）**！
   - 如果直接寫 `Person::operator=(o);`，編譯器會去呼叫 `Person` 的**複製**指定運算子而不是移動版本，平白多做一次深拷貝。正確寫法必須像 [`m056-call-base-op.cpp`](code/m056-call-base-op.cpp) 那樣寫成 `Person::operator=(std::move(o));`。
2. **沒有特殊資源邏輯時，優先採用 Rule of Zero／`= default`**：
   - 像 `Student` 只有一個 `double gpa`，完全不需要手寫 `operator=`。只要不自訂（或明確寫 `Student& operator=(const Student&) = default;`），編譯器自動產生的版本天生就會先呼叫 `Person::operator=`、也不會漏掉任何未來新增的成員欄位。
3. **別忘了其他運算子與多型基底的切片風險**：
   - 同樣的規則不只適用於 `operator=`——自訂複製建構子時要寫 `: Base(o)`（否則會靜靜呼叫 `Base()` 預設建構子！）、自訂 `operator==` 時也要比對 `Base::operator==(o)`（或 C++20 直接 `= default` 比較整個物件）。
   - 另外，依據 **C++ Core Guidelines C.67**，如果 `Base` 是設計來多型使用的基底類別，透過 `Base&` 執行指定 `b1 = b2;` 會發生**物件切片（object slicing）**（只複製基底部分，切掉衍生部分）。實務上常把多型基底類別的複製／移動指定宣告為 `protected`（只供衍生類別內部呼叫 `Base::operator=(o)`，禁止外部透過 `Base&` 直接指定）或乾脆 `= delete`。
4. **原書小註記／勘誤**：
   - 原書 `Listing 8.13` 與 `Listing 8.14` 省略了 `#include <iostream>` 與 `#include <string>`（本機範例已補齊）。
   - 兩段 listing 中的 `Person::getName()` 漏標了 `const`（對照 `Student::getGpa() const`），實務上存取子應標記 `const`（詳見 Mistake 70）。
   - 原書 `Analysis` 第一句出現印刷連字 `"isassigned"`，且把 `louise = thelma;` 誤述為 `"it isassigned to the thelma object"`（實為把 `thelma` 指定給 `louise`，下一句隨即恢復正確描述）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 組合物件（composite object） | 由基底類別子物件與衍生類別成員共同拼合而成的衍生類別物件實例 |
| 基底子物件（base subobject） | 內嵌在衍生類別物件內部、負責儲存基底類別資料成員的區段 |
| 部分複製（partial copy） | 指定或複製操作只更新了物件的一部分成員（例如只更新衍生欄位而漏掉基底），導致物件狀態不一致 |
| 複製指定運算子（copy assignment operator） | `T& operator=(const T&)`，用來將同型別物件的狀態複製到已存在的目標物件 |
| 移動指定運算子（move assignment operator） | `T& operator=(T&&)`（C++11），用來將右值來源的資源移交給已存在的目標物件 |
| 物件切片（object slicing） | 透過基底類別值或參考進行複製／指定衍生類別物件時，衍生類別部分被截斷遺失的現象 |
| Rule of Zero | 盡可能仰賴 RAII 成員管理資源，讓類別不需自訂任何特殊成員函式的現代 C++ 設計原則 |

---

## 6. 重點整理

**原書 Recommendations**
- 只要在衍生類別中自訂了任何運算子，實作時務必在執行衍生類別自身的資料搬移／複製操作**之前**，先明確呼叫基底類別的對應運算子（如 `Base::operator=(o)`）。
- 牢記繼承階層的固定順序規則：建構子與運算子一律嚴格遵循「**最上層基底類別先、最衍生類別後**」，而解構子則完全相反（最衍生先、最基底後）。

**筆者實務補充**
- 若衍生類別沒有額外的資源管理或客製邏輯，請優先採用 Rule of Zero 或 `= default`，把基底呼叫與欄位複製交給編譯器，從根源杜絕漏寫的風險。
- 若衍生類別也自訂了移動指定運算子，呼叫基底時務必寫 `Base::operator=(std::move(o))`，切勿因為忘了 `std::move` 而退化成複製。

- **See also**：
  - [Mistake 57：Failing to use virtual destructors in polymorphic base classes](m057-failing-to-use-virtual-destructors-in-polymorphic.md)（繼承階層中解構子為何不可遺漏 `virtual`）
  - [Mistake 4：Writing simple or hiding unwanted supplied class members](../ch02/m004-writing-simple-or-hiding-unwanted-supplied-class.md)（善用 `= default` 與 `= delete` 控制編譯器產生的特殊成員）
  - [Mistake 47：Failing to code the big 3](../ch07/m047-failing-to-code-the-big-3.md)（需要手動管理資源時的 Big 3 規則）
  - [Mistake 64：Not returning a reference from copy assignment operators](../ch09/m064-not-returning-a-reference-from-copy-assignment.md)（複製指定運算子為何應回傳 `*this` 參考）
  - [Mistake 65：Forgetting to handle self-assignment](../ch09/m065-forgetting-to-handle-self-assignment.md)（複製指定運算子處理自我指定的注意事項）
- **所以呢**：建構子與運算子都要遵守「基底先、衍生後」才能完整管理組合物件的狀態；那麼到了物件壽命結束時，順序正好反過來——下一篇 Mistake 57 要看的是：**透過基底類別指標刪除衍生類別物件時，忘記把解構子宣告為 `virtual` 會引發什麼嚴重後果？**
