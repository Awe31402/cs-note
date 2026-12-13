# Mistake 62：允許唯一物件被複製（Allowing duplication of unique objects）

> 原書：Ch9 §9.2（Part 3 Classic (premodern) C++ ／ 第 9 章 Class operations）｜分類：正確性（correctness），並微幅影響可讀性（readability）｜最低標準：C++98（`private` 未定義宣告）；推薦修正 `= delete` 需 **C++11**

有些類別天生代表「獨一無二」的實體（例如一幅藝術品原作、一筆交易憑證、一個系統鎖或檔案控制代碼），複製它會直接破壞類別不變式（class invariant）。但在 C++ 裡，「不寫」複製函式並不等於「禁止複製」——只要沒有明確阻止，編譯器就會默默幫你生成預設的複製建構子與複製指定運算子，讓物件在執行期靜默被「偽造」出來。

---

## 1. 基本概念

- **唯一性類別不變式（uniqueness invariant）**：某些資料型別在語意上絕不允許同時存在兩份相同副本（例如《蒙娜麗莎》在世界上只能有一幅）；允許複製會造成邏輯偽造、雙重釋放（double free）或資源競爭。
- **編譯器隱含生成的特殊成員函式（implicitly-declared special member functions）**：一般成員函式「不寫就沒有」，但**複製建構子（copy constructor）**與**複製指定運算子（copy assignment operator）**例外——只要類別未顯式禁止，編譯器就會自動合成一個逐成員淺複製（memberwise shallow copy）版本。
- **所有權轉移（ownership transfer / move semantics）**：禁止「複製（duplication）」並不代表禁止「搬移（transfer）」。在 Modern C++（C++11 起）裡，可以禁止複製但提供移動建構子與移動指定運算子，讓物件轉手後原物件清空，維持系統中永遠只有一份有效實體（如同 `std::unique_ptr`）。
- **處理唯一物件複製行為的四種寫法比較**：

| 寫法 | 外部呼叫複製／指派 | 類別內部／`friend` 呼叫複製 | 最低標準 | 評價 |
| --- | --- | --- | --- | --- |
| 不寫或只藏其中一個（`Listing 9.4`） | **漏洞**：漏掉的那一個仍會被編譯器生成 | 靜默通過，產生偽造副本 | C++98 | ✘ 錯誤（破壞唯一性） |
| 兩個都放 `private` 且提供函式體 | 編譯期阻擋 | **漏洞**：靜默編譯執行，產生偽造副本 | C++98 | ✘ 有內部漏洞 |
| 兩個都放 `private` 且**不實作**（`Listing 9.5`） | 編譯期阻擋（`is private`） | 編譯期通過，**連結期**才報 `undefined reference` | C++98 | △ C++98 折衷方案 |
| 兩個都放 `public` 並標 **`= delete`**（`Listing 9.6`） | **編譯期立即阻擋**（`use of deleted function`） | **編譯期立即阻擋**（`use of deleted function`） | **C++11** | ✔ 現代 C++ 標準首選 |

> "Some data types, however, represent unique concepts. The idea of copying them violates the class invariant. Classic C++ has no language-specific means to prevent duplicating unique objects, so the programmer must maintain this property." — Ch9 §9.2 Mistake 62

---

## 2. 錯誤長什麼樣（全景）

![禁止複製唯一物件的三種做法比較：攔截階段全景](figs/m062-copy-prevention.png)

- **辨識特徵（code smell）**：
  - 類別代表唯一實體或獨佔資源，卻只寫了建構子、忘了明確禁止複製建構子與複製指定運算子；或像 `Listing 9.4` 只把其中一個移進 `private` 卻遺漏另一個。
  - 在 C++11+ 編譯器上，若像 `Listing 9.4` 只自訂了 `operator=` 而漏掉複製建構子，`g++ -Wall -Wextra` 會發出 **`-Wdeprecated-copy`** 警告：`implicitly-declared 'ArtPiece::ArtPiece(const ArtPiece&)' is deprecated`。
  - 若使用 C++98 的「`private` 且不實作」寫法，當類別內部或 `friend` 誤觸複製時，單獨編譯（`g++ -c`）完全零警告，直到連結期才會爆出 `ld: undefined reference to 'ArtPiece::ArtPiece(ArtPiece const&)'`。
- **出事層級**：
  - 漏寫禁止複製：**執行期（runtime）**（靜默偽造物件、破壞不變式）。
  - C++98 `private` 未實作遭遇內部誤用：**連結期（link time）**。
  - C++11 `= delete`：**編譯期（compile time）**直接攔截。

### 2.1 相關語言規則地圖

```text
C++98  implicitly-declared copy ctor / op=     ---- 未宣告時編譯器自動合成；須同時禁用兩者（本篇核心）
C++98  private unimplemented declarations      ---- 傳統禁止複製慣用法（外部編譯錯、內部連結錯）
C++11  = delete (deleted functions)            ---- 任何位置呼叫皆在編譯期報錯，取代 private 未定義寫法
C++11  Rule of Five / deprecated copy          ---- 自訂其一複製操作會令另一隱含版本被標 deprecated；
                                                    宣告 copy = delete 亦會抑制隱含 move 生成
```

---

## 3. 判斷與修正流程

入口：設計一個類別時，先確認這個型別在業務或資源語意上是否代表「獨一無二的實體」。

```text
這個類別的物件可以被「複製出兩份一樣的個體」嗎？
    可以（值語意，例如 Point / Automobile 型號）->
        遵循 Rule of Zero / Three / Five 實作深複製或使用預設行為           （見 Mistake 55）
    不可以（唯一物件，例如 ArtPiece / 獨佔資源控點）->
        專案可使用 C++11（含）以上標準嗎？
            可以（現代 C++）->
                在 public 區同時宣告：
                  T(const T&) = delete;
                  T& operator=(const T&) = delete;                       ## 4.3 / 4.4
                這個唯一物件需要「轉移所有權（move）」嗎？
                    不需要 -> 完成（既不可複製也不可移動）                ## 4.3
                    需要   -> 明確提供 move ctor / move operator=，
                              並確保移動後來源物件處於「空／無效」狀態     ## 4.4 / 4.5
            不行（僅限 C++98/03 舊專案）->
                在 private 區同時宣告 copy ctor 與 operator= 且不提供定義  ## 4.3 / 4.4
                （注意：類別內部誤用要等到連結期才會報錯）
```

---

## 4. 詳細分析

### 4.1 Problem：只藏起 `operator=`，卻忘記預設複製建構子（Listing 9.4）

> "The code in listing 9.4 defines no means for duplicating an object, ostensibly preserving the invariant property of uniqueness. Initially, the class had a public copy assignment operator, which had to be corrected. The developer (wrongly) thought that moving it to the private section would preclude the possibility of creating a duplicate." — Ch9 §9.2 Mistake 62 / Problem

原書 `Listing 9.4` 用 `ArtPiece` 模擬藝術品目錄。開發者意識到畫作不該被複製，於是把原本寫好的 `operator=` 移進 `private` 區，以為大功告成：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 9.4，補上標頭檔）
#include <iostream>
#include <string>

class ArtPiece {
private:
    int id;
    std::string description;
    // 只把複製指定運算子藏進 private（而且還保留了可執行的函式體）
    ArtPiece& operator=(const ArtPiece& o) {
        this->id = o.id;
        this->description = o.description;
        return *this;
    }

public:
    ArtPiece(int id, std::string d) : id(id), description(d) {}
    std::string getDesc() { return description; }
};

int main() {
    ArtPiece ml(333, "Mona Lisa");
    ArtPiece ts(444, "The Scream");
    std::cout << ml.getDesc() << '\n';

    // ⚠ 編譯器默默生成了 public 預設複製建構子：成功偽造出第二幅《蒙娜麗莎》！
    ArtPiece dup(ml);
    std::cout << dup.getDesc() << '\n';
    // dup = ts; // 只有這行被 private operator= 擋下
    return 0;
}
```

程式印出兩行 `Mona Lisa`——《蒙娜麗莎》就這樣被偷偷複製了一幅，藝術界大亂。

### 4.2 Analysis：為什麼「不寫」反而免費送你一個複製漏洞

> "The programmer’s naïve approach failed to consider that if a class has no programmer-defined copy constructor, the compiler will happily provide a default version for free (in this case, free as in free-fall). The class must be designed to prevent either operation from compiling. Any other kind of undesired functionality can be inhibited by merely not coding the function; these two are not of that kind." — Ch9 §9.2 Mistake 62 / Analysis

開發者常陷入兩個盲點：
1. **忽略編譯器自動合成規則**：其他普通方法「不寫就不存在」，唯獨複製建構子與複製指定運算子在沒被明確宣告（或刪除）時，編譯器會貼心地幫你補齊。在 `Listing 9.4` 裡，即使 `operator=` 移進了 `private`，複製建構子依然由編譯器自動產生為 `public`，所以 `ArtPiece dup(ml);` 或 `ArtPiece dup = ml;` 暢通無阻。
2. **就算兩個都放 `private` 並寫了函式體，內部仍有漏洞**：類別自己的成員函式與 `friend` 函式天生能存取 `private` 成員。只要兩個函式有定義（有函式體），類別內部不小心寫了複製敘述就會照常執行，悄悄破壞唯一性不變式。

### 4.3 Solution：從 C++98 `private` 未實作，進化到 C++11 `= delete`（Listing 9.5、Listing 9.6）

> "The missing part is that the private definition of each operator that supplies a function body is executable code. Therefore, no method body should be specified. The solution is simple: declare but do not define the two operations." — Ch9 §9.2 Mistake 62 / Solution

在 **Classic C++（C++98）** 裡，標準慣用法是在 `private` 區同時宣告複製建構子與複製指定運算子，但**刻意不提供函式體**（`Listing 9.5`）：

```cpp
// C++98 折衷寫法（節錄自原書 Listing 9.5）
class ArtPiece {
private:
    int id;
    std::string description;
    // 宣告在 private 且不提供實作（沒有函式體）
    ArtPiece(const ArtPiece&);
    ArtPiece& operator=(const ArtPiece&);
public:
    ArtPiece(int id, std::string d) : id(id), description(d) {}
    std::string getDesc() { return description; }
    // ⚠ 類別內部誤用：編譯期（-c）完全不會報錯，要到連結期才炸掉！
    void badMethod() { ArtPiece a = *this; }
};
```

這個做法在外部端確實能在編譯期攔截，但對類別內部（如 `badMethod()`）或 `friend` 而言，語法完全合法，單獨編譯毫無錯誤，直到最後連結階段（linker）找不到函式定義才報 `undefined reference`——在大型分散編譯專案中相當拖慢除錯。

因此 **Modern C++（C++11 起）** 提供了更乾淨徹底的機制 **`= delete`**（`Listing 9.6`）：

> "Modern C++ compilers can catch this error if the copy constructor and copy assignment operator are made public and set to =delete." — Ch9 §9.2 Mistake 62 / Solution

```cpp
// Modern C++ 正確寫法（節錄自原書 Listing 9.6）
class ArtPiece {
private:
    int id;
    std::string description;
public:
    ArtPiece(int id, std::string d) : id(id), description(d) {}
    // 放在 public 並標記 = delete：無論外部或內部呼叫，編譯期一律直接報錯
    ArtPiece(const ArtPiece&) = delete;
    ArtPiece& operator=(const ArtPiece&) = delete;
    const std::string& getDesc() const { return description; }
    // void badMethod() { ArtPiece a = *this; } // 編譯期立刻報錯！
};
```

為什麼建議把 `= delete` 放在 **`public`** 區而非 `private`？因為 C++ 編譯器解析函式呼叫時會先做存取權限檢查、再檢查是否已刪除；放在 `public` 能讓編譯器直接報告精準的 `use of deleted function`，而不是模糊的 `is private`。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實測（完整程式碼見 [`m062-duplication-bad.cpp`](code/m062-duplication-bad.cpp)、[`m062-private-unimpl.cpp`](code/m062-private-unimpl.cpp) 與 [`m062-delete-good.cpp`](code/m062-delete-good.cpp)）。

**1. 錯誤版（`Listing 9.4`）：GCC 發出 `-Wdeprecated-copy` 警告，但仍靜默編過並偽造出兩幅蒙娜麗莎**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m062-duplication-bad.cpp -o /tmp/m062-bad && /tmp/m062-bad
notes/ch09/code/m062-duplication-bad.cpp: In function ‘int main()’:
notes/ch09/code/m062-duplication-bad.cpp:29:20: warning: implicitly-declared ‘ArtPiece::ArtPiece(const ArtPiece&)’ is deprecated [-Wdeprecated-copy]
   29 |     ArtPiece dup(ml);
      |                    ^
notes/ch09/code/m062-duplication-bad.cpp:12:15: note: because ‘ArtPiece’ has user-provided ‘ArtPiece& ArtPiece::operator=(const ArtPiece&)’
   12 |     ArtPiece& operator=(const ArtPiece& o) {
      |               ^~~~~~~~
Mona Lisa
Mona Lisa
```

**2. C++98 `private` 未實作版（`Listing 9.5`）：`-c` 編譯零錯誤，連結期才爆 `undefined reference`（且證實呼叫的是複製建構子！）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -c notes/ch09/code/m062-private-unimpl.cpp -o /tmp/m062-priv.o && echo "compile -c succeeded!"
compile -c succeeded!

$ g++ /tmp/m062-priv.o -o /tmp/m062-priv
/usr/bin/ld: /tmp/m062-priv.o: in function `ArtPiece::badMethod()':
notes/ch09/code/m062-private-unimpl.cpp:22: undefined reference to `ArtPiece::ArtPiece(ArtPiece const&)'
collect2: error: ld returned 1 exit status
```

**3. Modern C++ `= delete` 版（`Listing 9.6`）＋ 可移動唯一物件 `MovableArtPiece`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m062-delete-good.cpp -o /tmp/m062-good && /tmp/m062-good
Mona Lisa
moved: id=555, desc="Starry Night"
orig after move: id=0, desc=""
```

若加上 `-DTEST_DELETE_ERROR` 取消註解內部 `badMethod()` 與外部複製，**編譯階段**立刻全面攔截：

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -DTEST_DELETE_ERROR -c notes/ch09/code/m062-delete-good.cpp -o /tmp/m062-err.o
notes/ch09/code/m062-delete-good.cpp: In member function ‘void ArtPiece::badMethod()’:
notes/ch09/code/m062-delete-good.cpp:22:38: error: use of deleted function ‘ArtPiece::ArtPiece(const ArtPiece&)’
   22 |     void badMethod() { ArtPiece a = *this; (void)a; }
      |                                      ^~~~
notes/ch09/code/m062-delete-good.cpp: In function ‘int main()’:
notes/ch09/code/m062-delete-good.cpp:62:20: error: use of deleted function ‘ArtPiece::ArtPiece(const ArtPiece&)’
   62 |     ArtPiece dup(ml);
      |                    ^
notes/ch09/code/m062-delete-good.cpp:63:10: error: use of deleted function ‘ArtPiece& ArtPiece::operator=(const ArtPiece&)’
   63 |     ts = ml;
      |          ^~
```

### 4.5 筆者補充：`= delete` 對 move 的連帶影響與原書勘誤

*(筆者補充)* 實務上寫 `= delete` 時，還需要注意兩個現代 C++ 細節以及三處原書勘誤：

1. **刪除複製操作會一併抑制預設移動操作**：根據 C++11 起特殊成員函式生成規則，只要宣告了 `ArtPiece(const ArtPiece&) = delete;` 與 `operator=(const ArtPiece&) = delete;`，編譯器就**不會**自動生成 move constructor 與 move assignment operator，因此物件變成「既不可複製也不可移動」（無法放進需要搬移的 `std::vector` 或從舊標準函式回傳）。如果業務上允許「轉手（所有權轉移）」而不允許「複製」，就像上方 `MovableArtPiece` 範例一樣，顯式宣告 move 建構子與 move 指定運算子（並用 `std::exchange(other.id, 0)` 與 `std::move` 清空來源物件），即可兼顧唯一性與容器相容性。
2. **C++11 起的「已棄用隱含複製」（`-Wdeprecated-copy`）**：如 §4.4 實測所見，C++11 標準將「自訂了複製指定運算子（或解構子）卻依賴編譯器自動產生複製建構子」標記為棄用行為（deprecated），GCC 開啟 `-Wextra` 就會立刻提醒，這正是 `Listing 9.4` 這種半套寫法的天然偵測器。
3. **原書小註記／勘誤**：
   - `Listing 9.4`、`9.5`、`9.6` 均省略 `#include <iostream>` 與 `#include <string>`；`Listing 9.4`／`9.5` 的 `getDesc()` 未標 `const`（至 `Listing 9.6` 才補齊為 `const std::string& getDesc() const`）。
   - `Listing 9.5` 內 `void badMethod() { ArtPiece a = *this; }` 的 callout ❷ 與 Solution 正文誤稱這行是「指派（assignment）」且連結器會找不到「`copy assignment operator`」的定義——實際上 `ArtPiece a = *this;` 屬於**複製初始化（copy-initialization）**，呼叫的是**複製建構子** `ArtPiece(const ArtPiece&)`（已由上方 `ld` 實測訊息 `undefined reference to ArtPiece::ArtPiece(ArtPiece const&)` 證實；這與 Mistake 54 出現的誤述相同）。此外，`Listing 9.5` 標題 `"declaring defaulted operations"` 與 `Listing 9.6` 標題 `"using delete="` 亦有小筆誤（應為宣告未實作的 `private` 操作與 `=delete`）。
   - 文末 *See also* 寫道 `"See Mistake 20 for a discussion of how modern C++ prevents the problem discussed here by ensuring the source object is emptied—the state of the source is transferred to the target entity."`，但原書 **Mistake 20** 是 `Not using new formatting functionality`（`std::format`），真正討論**移動語意（move semantics）轉移狀態並清空來源物件**的是 **[Mistake 1](../ch02/m001-failing-to-use-move-semantics.md)**（而討論 `= delete`／`= default` 的是 **[Mistake 4](../ch02/m004-writing-simple-or-hiding-unwanted-supplied-class.md)**）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 類別不變式（class invariant） | 物件在其生命週期內必須永遠成立的約束條件（本篇指「唯一性」） |
| 隱含宣告的特殊成員函式（implicitly-declared special member function） | 類別未顯式宣告時由編譯器自動產生的預設建構、複製、移動或解構函式 |
| 已刪除函式（deleted function, `= delete`） | C++11 語法，顯式禁止呼叫某函式，任何（含內部與 `friend`）嘗試呼叫都在編譯期報錯 |
| 複製初始化（copy-initialization） | 以 `T a = b;` 形式宣告並初始化新物件，實際呼叫複製建構子而非複製指定運算子 |
| 連結期錯誤（link-time error） | 各編譯單元各自編譯通過，但連結器（`ld`）找不到被呼叫函式的定義時報出的 `undefined reference` |
| 所有權轉移（ownership transfer） | 透過移動語意（move semantics）將唯一狀態交給目標物件，並將來源物件清空 |

---

## 6. 重點整理

**原書 Recommendations**
- 牢記未實作的複製建構子與複製指定運算子會由編譯器自動產生預設版本，進而引發非預期或有害的複製行為。
- 清楚辨識哪些物件代表唯一實體、絕不允許被複製；若需要轉移物件狀態，前提是來源物件在轉移後被清空。
- 優先使用 Modern C++ 的 **`= delete`** 顯式刪除不想要的複製成員，將錯誤從連結期提前到**編譯期**攔截。

**筆者實務補充**
- 把 `= delete` 宣告在 `public` 區能得到最直覺的編譯錯誤訊息；若唯一物件仍需放進 `std::vector` 或由函式回傳，記得補上 `noexcept` 的 move 建構子與 move 指定運算子（並清空來源）。

- **See also**：
  - [Mistake 1：Failing to use move semantics](../ch02/m001-failing-to-use-move-semantics.md)（現代 C++ 如何透過移動語意轉移所有權並清空來源物件；註：原書此處誤植為 [Mistake 20](../ch04/m020-not-using-new-formatting-functionality.md)）
  - [Mistake 4：Writing simple or hiding unwanted supplied class members](../ch02/m004-writing-simple-or-hiding-unwanted-supplied-class.md)（用 `= default` 與 `= delete` 明確控制編譯器提供的特殊成員函式）
  - [Mistake 54：Mistaking operator= and copy constructor semantics](../ch08/m054-mistaking-operator-and-copy-constructor-semantics.md)（釐清 `T a = b;` 呼叫複製建構子而非 `operator=`）
- **所以呢**：當我們確實需要「傳值回傳」新物件（例如 `c1 + c2`）而不是禁止複製時，又該怎麼避免多餘的暫時物件與複製建構成本？下一篇 Mistake 63 要帶你看懂**回傳值最佳化（RVO）與 C++17 強制複製省略**。
