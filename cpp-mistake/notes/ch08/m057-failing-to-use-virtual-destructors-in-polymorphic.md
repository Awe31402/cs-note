# Mistake 57：多型基底類別忘記宣告虛擬解構子（Failing to use virtual destructors in polymorphic base classes）

> 原書：Ch8 §8.8（Part 3 Classic (premodern) C++ ／ 第 8 章 Maintaining the class invariant）｜分類：正確性（correctness）｜最低標準：C++98

透過基底類別指標刪除衍生類別物件時，若基底類別的解構子（destructor）不是 `virtual`，程式不會在編譯期報錯，甚至看起來還會「正常跑完」；但實際上衍生類別的解構子完全不會執行，不只會悄悄洩漏記憶體或系統資源，在 C++ 標準下更直接屬於未定義行為（undefined behavior, UB）。

---

## 1. 基本概念

- **多型基底類別（polymorphic base class）**：至少擁有一個虛擬函式（virtual function）的基底類別。物件在記憶體中會隱含一個虛擬表指標（`vptr`），指向該型別的虛擬函式表（`vtable`），讓呼叫端能透過基底指標或參考在執行期進行動態派發（dynamic dispatch）。
- **靜態型別（static type）與動態型別（dynamic type）**：宣告 `Shape* s = new Square(...)` 時，`s` 的靜態型別是 `Shape*`（編譯期已知），實際指向物件的動態型別是 `Square`（執行期決定）。非虛擬函式看靜態型別（靜態繫結，static dispatch）；虛擬函式看動態型別（動態派發）。
- **建構與解構順序**：建構由最上層基底類別往下到最衍生類別；解構則嚴格相反——必須先執行最衍生類別的解構子，再一路往基底類別連鎖清理。
- **類別解構子的四種常見設計** *(筆者補充：整合原書原則與 C++ Core Guidelines C.35)*：

| 類別用途 | 解構子宣告方式 | 會多出 `vptr` 開銷嗎？ | 透過基底指標 `delete` 的結果 |
| --- | --- | --- | --- |
| 多型基底類別（含虛擬函式） | `public: virtual ~Base()` | 已有 `vptr`，無額外物件大小開銷 | 正確動態派發，完整解構衍生與基底 |
| 非多型基底類別（如 CRTP／mixin） | `protected: ~Base() = default;` | 不會（無虛擬函式） | 編譯期直接禁止透過 `Base*` 呼叫 `delete` |
| 獨立具體類別（不打算被繼承） | `public: ~Concrete()`（非 `virtual`） | 不會 | 不存在衍生類別；可加 `final` 防止誤繼承 |
| 錯誤的多型基底類別（本篇主角） | `public: ~Base()`（漏寫 `virtual`） | 已有 `vptr`，但 `vtable` 無解構子槽位 | **未定義行為（UB）**，跳過衍生解構子 |

> "If a class is designed to be a base class, it should conform to some rules. One of these is that a base class should provide a virtual destructor, since it should have at least one virtual function. Said backward, do not provide virtual destructors without having any virtual functions." — Ch8 §8.8 Mistake 57 / Problem

---

## 2. 錯誤長什麼樣（全景）

![Square 物件記憶體佈局與 delete s 派發機制](figs/m057-vtable-layout.png)

- **辨識特徵（code smell）**：
  - 類別裡已經寫了 `virtual` 函式（甚至是純虛擬函式 `= 0`），卻把解構子寫成 `~Base()`（或完全沒宣告解構子，讓編譯器自動產生一個 `public` 非虛擬的預設解構子）。
  - 編譯器警告：開啟 `-Wall`（或 `-Wdelete-non-virtual-dtor`）時，`g++` 會對 `delete s;` 發出警告：`deleting object of abstract class type 'Shape' which has non-virtual destructor will cause undefined behavior`。
  - Sanitizer 訊息：開啟 `-fsanitize=address,undefined` 執行時，AddressSanitizer（ASan）會立刻以 `ERROR: AddressSanitizer: new-delete-type-mismatch` 中止程式（偵測到配置 24 bytes 卻以 16 bytes 歸還）；即使關閉型別大小檢查，LeakSanitizer（LSan）也會抓出衍生類別獨佔的動態資源發生 `Direct leak`。
- **出事層級**：**執行期（runtime）**（靜默資源洩漏與 UB；若團隊未把 `-Wdelete-non-virtual-dtor` 升級成 `-Werror`，短時間執行的測試往往完全看不出異狀）。

### 2.1 相關語言規則地圖

```text
C++98  virtual ~Base() / [expr.delete]        ---- 透過非虛擬基底指標 delete 衍生類別屬 UB（本篇核心）
C++11  override / final / = default           ---- 衍生解構子可標 override；不給繼承的類可標 final
C++11  std::unique_ptr<Base>                  ---- 預設 deleter 仍是 delete ptr，一樣需要 virtual ~Base()
C++14  sized deallocation operator delete     ---- delete s 會傳入靜態型別大小 sizeof(Shape)，ASan 立刻抓包
```

---

## 3. 判斷與修正流程

入口：在 code review 看到一個類別宣告了 `virtual` 成員函式，或看到有人繼承某個既有類別並透過基底指標管理生命週期。

```text
檢查該類別是否打算當作基底類別被繼承？
    不是（獨立具體類別）->
        不要加 virtual 解構子（避免白加 vptr 成本）；必要時在類別加上 final       ## 4.3
    是（當作基底類別）->
        類別內是否有至少一個 virtual 函式（多型使用）？
            有 -> 基底類別必須宣告 public virtual ~Base()（否則 delete basePtr 為 UB） ## 4.1 / 4.2 / 4.3
                衍生類別有管理資源或自訂解構子嗎？
                    有 -> 建議在衍生解構子標上 ~Derived() override（實測驗證無洩漏）   ## 4.4
                    無 -> 仍須由基底類別提供 virtual ~Base() = default;（注意 Rule of 5）## 4.5
            沒有（非多型基底／mixin，不應透過基底指標 delete）->
                將基底解構子改為 protected 非 virtual（編譯期擋掉誤用 delete）          ## 4.5
```

![delete s 呼叫流程比較](figs/m057-dtor-flow.png)

---

## 4. 詳細分析

### 4.1 Problem：透過基底指標刪除衍生類別物件（Listing 8.15）

> "Try deleting a derived class using a base class pointer or reference. It seems all should be fine, but the results are anyone’s guess; worse, it is undefined behavior." — Ch8 §8.8 Mistake 57 / Problem

原書 `Listing 8.15` 設計了一個抽象基底類別 `Shape` 與衍生類別 `Square`，兩者各自持有動態配置的資源（`Point* location` 與 `double* side`）。`Shape` 有純虛擬函式 `area()`，卻忘了把 `~Shape()` 宣告為 `virtual`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 8.15，補上 #include <iostream> 以便編譯）
#include <iostream>

class Point {
private:
    double x;
    double y;
public:
    Point(double x, double y) : x(x), y(y) {}
};

class Shape {
private:
    Point* location;
public:
    Shape(double x, double y) : location(new Point(x, y)) {}
    // ⚠ 關鍵錯誤：非虛擬解構子，透過 Shape* delete 時只會呼叫到這裡
    ~Shape() { delete location; std::cout << "~Shape\n"; }
    // 有純虛擬函式，明確意圖作為多型基底類別
    virtual double area() const = 0;
};

class Square : public Shape {
private:
    double* side;
public:
    Square(double side, double x, double y)
        : Shape(x, y), side(new double(side)) {}
    ~Square() { delete side; std::cout << "~Square\n"; }
    double area() const { return *side * *side; }
};

int main() {
    Shape* s = new Square(2.5, 0, 0);
    std::cout << s->area() << '\n';
    // ⚠ 透過基底類別指標刪除衍生類別物件 -> 未定義行為（UB）
    delete s;
    return 0;
}
```

這段程式在未開警告與 sanitizer 時能順利編譯執行，並印出 `6.25` 與 `~Shape`——唯獨不見 `~Square`，`Square::side` 指向的那塊 `double` 記憶體從此遺失。

### 4.2 Analysis：為什麼看起來「正常執行」其實是未定義行為

> "The destruction of the derived class through the base class pointer will likely delete only the part that defines the base class. The destructor of the base class will be called and perform its duties. The base class does not know (nor should it) that a derived class portion of the object should be deleted." — Ch8 §8.8 Mistake 57 / Analysis

為什麼會這樣？因為 `Shape` 雖然有虛擬函式 `area()`，物件裡也已經有 `vptr`，但由於 `~Shape()` **沒有**標記 `virtual`，編譯器並不會在 `vtable` 裡為解構子保留槽位。當編譯器看到 `delete s;` 時，只知道 `s` 的靜態型別是 `Shape*`，於是直接在編譯期寫死呼叫 `Shape::~Shape()`（靜態繫結），完全不會經過 `vtable` 去找 `Square::~Square()`。

這種錯誤最具欺騙性的地方在於：
1. **平時操作一切正常**：`s->area()` 走的是虛擬函式，所有多型呼叫都如預期運作，直到最後 `delete s;` 才默默出錯。
2. **短命程式看不出徵兆**：程式很快就結束、作業系統回收全部行程記憶體，單純洩漏幾個 bytes 往往神不知鬼不覺；但只要換成長期執行的服務，或衍生類別持有的是檔案控制代碼（file handle）、資料庫連線、mutex 鎖，就會釀成嚴重資源耗盡或死鎖。
3. **跨編譯器與組態行為不定**：Debug 與 Release 建置、不同編譯器或記憶體配置器下，可能表現為「只漏資源」「堆積損毀（heap corruption）」甚至直接當機。

### 4.3 Solution：為多型基底類別加上 `virtual` 解構子（Listing 8.16）

> "The fix is simple: always provide a virtual destructor for base classes with one or more virtual functions. Further, do not have base classes without virtual methods or classes with virtual methods that are not base classes." — Ch8 §8.8 Mistake 57 / Solution

修正非常單純：在基底類別的解構子前加上 `virtual`。只要基底類別宣告了 `virtual ~Shape()`，所有衍生類別的解構子都會自動成為虛擬函式（即使衍生類別沒寫 `virtual`；C++11 起建議加上 `override` 讓編譯器幫忙檢查）：

```cpp
// 正確寫法（節錄自原書 Listing 8.16，補上 #include <iostream>）
class Shape {
private:
    Point* location;
public:
    Shape(double x, double y) : location(new Point(x, y)) {}
    // 加上 virtual：delete s 時會透過 vtable 先動態派發到最衍生類別的解構子
    virtual ~Shape() {
        delete location;
        std::cout << "~Shape\n";
    }
    virtual double area() const = 0;
};
```

加上 `virtual` 之後，建構與解構的對稱關係就會恢復正常：
- 建構順序：`Shape::Shape()` → `Square::Square()`（基底先於衍生，因為衍生可能依賴基底狀態）。
- 解構順序：`Square::~Square()` → `Shape::~Shape()`（衍生先於基底，確保衍生資源先清理完畢，最後交給 `operator delete` 以完整 `Square` 大小歸還記憶體）。

同時也要記得反向原則：**如果類別沒有任何虛擬函式（不打算作多型基底類別），就不要多此一舉把解構子設為 `virtual`**，否則會平白替每個物件塞進一個 `vptr`（在 64 位元平台平白多佔 8 bytes），也會誤導閱讀者以為這個類別設計來被多型繼承。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch08/code/m057-nonvirtual-dtor.cpp`](code/m057-nonvirtual-dtor.cpp) 與 [`notes/ch08/code/m057-virtual-dtor.cpp`](code/m057-virtual-dtor.cpp)）。

**1. 錯誤版（無 sanitizer）：編譯器已警告，執行時跳過 `~Square`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch08/code/m057-nonvirtual-dtor.cpp -o /tmp/m057-bad && /tmp/m057-bad
notes/ch08/code/m057-nonvirtual-dtor.cpp: In function ‘int main()’:
notes/ch08/code/m057-nonvirtual-dtor.cpp:44:5: warning: deleting object of abstract class type ‘Shape’ which has non-virtual destructor will cause undefined behavior [-Wdelete-non-virtual-dtor]
   44 |     delete s; // 透過基底類別指標刪除衍生類別物件 -> 未定義行為 (UB)
      |     ^~~~~~~~
6.25
~Shape
```

**2. 錯誤版（開啟 ASan／UBSan）：立即抓出 24 bytes vs 16 bytes 尺寸不符**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m057-nonvirtual-dtor.cpp -o /tmp/m057-bad-asan && /tmp/m057-bad-asan
6.25
~Shape
=================================================================
==39==ERROR: AddressSanitizer: new-delete-type-mismatch on 0x503000000040 in thread T0:
  object passed to delete has wrong type:
  size of the allocated type:   24 bytes;
  size of the deallocated type: 16 bytes.
    #0 0x7f713c2b724f in operator delete(void*, unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:172
    #1 0x55f5417c57c0 in main notes/ch08/code/m057-nonvirtual-dtor.cpp:44
SUMMARY: AddressSanitizer: new-delete-type-mismatch ../../../../src/libsanitizer/asan/asan_new_delete.cpp:172 in operator delete(void*, unsigned long)
==39==ABORTING
```

若暫時關閉型別大小檢查讓程式跑完，LeakSanitizer 立刻補抓到 `Square::side` 的 8 bytes 記憶體洩漏：

```text
$ ASAN_OPTIONS=new_delete_type_mismatch=0 /tmp/m057-bad-asan
6.25
~Shape

=================================================================
==34==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 8 byte(s) in 1 object(s) allocated from:
    #0 0x7f6dd28b61e7 in operator new(unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:99
    #1 0x5569e3e2af89 in Square::Square(double, double, double) notes/ch08/code/m057-nonvirtual-dtor.cpp:33
    #2 0x5569e3e2a405 in main notes/ch08/code/m057-nonvirtual-dtor.cpp:42
SUMMARY: AddressSanitizer: 8 byte(s) leaked in 1 allocation(s).
```

**3. 修正版（`virtual ~Shape()` + ASan／UBSan）：0 警告、0 洩漏、順序正確**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m057-virtual-dtor.cpp -o /tmp/m057-good && /tmp/m057-good
=== 1. 原書 Listing 8.16：raw pointer + delete ===
6.25
~Square
~Shape
=== 2. Modern C++：std::unique_ptr<Shape> ===
9
~Square
~Shape
```

### 4.5 筆者補充：C++ 標準條文、C.35 規則與原書勘誤

*(筆者補充)* 以下四點原書未深入展開，但在現代 C++ 實務上很常碰到：

1. **為什麼「不只是記憶體洩漏」而是標準定義的 UB**：依據 C++ 標準 `[expr.delete]/3`，對單一物件執行 `delete` 時，若指標的靜態型別與動態型別不同且基底類別沒有虛擬解構子，行為就是未定義（UB）。特別從 C++14 引入 sized deallocation（`operator delete(void*, std::size_t)`）後，非虛擬 `delete s` 會把 `sizeof(Shape)`（16 bytes）傳給配置器，與當初 `new Square` 配置的 `sizeof(Square)`（24 bytes）不符，這正是上面 ASan 立刻抓出 `new-delete-type-mismatch` 的原因。
2. **C++ Core Guidelines C.35 與 Rule of Five**：若你寫了一個非多型基底類別（例如 CRTP 基底或政策類別，沒有任何虛擬函式），C.35 建議把解構子宣告為 `protected: ~Base() = default;`——不需負擔 `vptr`，又能在編譯期徹底阻止外部透過 `Base*` 呼叫 `delete`。另外，若為多型基底類別補寫了 `virtual ~Shape() = default;`，請記得**使用者宣告解構子會抑制編譯器自動產生 move 建構子與 move 指定運算子**（Rule of Five），必要時要明確宣告或 `= delete` 複製／移動操作（避免物件切片，object slicing）。
3. **`std::unique_ptr` 與 `std::shared_ptr` 的差異**：`std::unique_ptr<Shape>` 的預設刪除器只是呼叫 `delete ptr`，因此基底類別**仍然必須**有 `virtual` 解構子。`std::shared_ptr<Shape>(new Square(...))` 會在控制區塊（control block）裡記錄建構當下 `Square*` 的型別抹除刪除器（type-erased deleter），因此標準**保證**會正確呼叫 `~Square()`——但**只限直接以 `new Square` 建構**的情況；若是先轉成 `Shape*` 再交給 `std::shared_ptr<Shape>`，仍然只會呼叫 `~Shape()`（UB）。因此絕不能把 `shared_ptr` 當成省略 `virtual ~Shape()` 的藉口。
4. **原書小註記／勘誤**：
   - 原書 `Listing 8.15` 與 `Listing 8.16` 省略了 `#include <iostream>`（本機範例已補齊）。
   - 原書本節文末 *See also* 寫道 `"See Mistake 74 for a discussion on using exceptions in destructors."`，實際上討論**解構子拋例外**的是 **Mistake 75**（`Throwing exceptions from destructors`），Mistake 74 談的是建構子拋例外。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 虛擬解構子（virtual destructor） | 宣告為 `virtual` 的解構子，讓 `delete basePtr` 能透過 `vtable` 動態派發到最衍生類別的解構子 |
| 多型基底類別（polymorphic base class） | 含有至少一個 `virtual` 函式、設計來透過基底指標或參考操作衍生類別的基底類別 |
| 虛擬表指標／虛擬函式表（`vptr` / `vtable`） | 編譯器為多型類別隱含產生的執行期查表結構，用來實作動態派發 |
| 靜態繫結（static dispatch） | 編譯期僅依據指標或參考的靜態型別決定呼叫哪個函式，不查 `vtable` |
| 動態派發（dynamic dispatch） | 執行期依據物件實際動態型別透過 `vptr` 查 `vtable` 決定呼叫哪個覆寫函式 |
| 未定義行為（undefined behavior, UB） | C++ 標準不對結果做任何保證的錯誤行為，可能表現為洩漏、資料損毀或當機 |
| 物件切片（object slicing） | 將衍生類別以傳值（by value）指派給基底類別物件，導致衍生類別成員被截斷遺失 |

---

## 6. 重點整理

**原書 Recommendations**
- 多型行為必須透過指標或參考搭配虛擬函式才能成立；用值型別（value object）承接衍生類別會發生切片（slicing）。
- 只要類別含有任何虛擬函式，就代表它被設計為多型基底類別，**務必宣告 `virtual` 解構子**，避免透過基底指標 `delete` 時只解構基底、洩漏衍生資源並觸發 UB。
- 反過來說，若類別沒有任何虛擬函式（不打算被多型繼承），就**不要**宣告虛擬解構子，以免平白增加 `vptr` 開銷與語意誤導。
- 避免去繼承一個原本沒有 `virtual` 解構子的既有類別（若真的需要多型繼承，應先修正該基底類別）。

**筆者實務補充**
- 務必開啟 `-Wall -Wextra`（含 `-Wdelete-non-virtual-dtor`）並在測試階段加上 `-fsanitize=address,undefined`，把這類「表面能跑、暗中 UB」的 bug 在第一時間攔下。

- **See also**：
  - [Mistake 58：Calling virtual functions in constructors and destructors](m058-calling-virtual-functions-in-constructors-and-destructors.md)（在建構子／解構子內呼叫虛擬函式為何不會動態派發）
  - [Mistake 75：Throwing exceptions from destructors](../ch10/m075-throwing-exceptions-from-destructors.md)（解構子拋出例外的風險；註：原書此處誤植為 [Mistake 74](../ch10/m074-not-throwing-exceptions-from-constructors.md)）
- **所以呢**：幫多型基底類別加上 `virtual` 解構子，確保了「誰的解構子該被呼叫」；下一篇 Mistake 58 要看的是另一個容易搞混的陷阱——**在建構子與解構子「裡面」呼叫虛擬函式，會發生什麼事？**
