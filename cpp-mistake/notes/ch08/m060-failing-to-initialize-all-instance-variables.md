# Mistake 60：沒有初始化所有成員變數（Failing to initialize all instance variables）

> 原書：Ch8 §8.11（Part 3 Classic (premodern) C++ ／ 第 8 章 Maintaining the class invariant）｜分類：正確性（correctness）、有效性（effectiveness）、效能（performance）｜最低標準：C++98

C++ 不像 Java 或 C# 會替你把所有欄位自動歸零；只要建構子漏掉任何一個內建型別（built-in type，如 `int`、`double`、指標）成員變數的初始化，該欄位就會殘留記憶體裡的隨機垃圾位元，讀取它直接構成未定義行為（undefined behavior, UB）。同時，如果把類別型別成員放到建構子本體 `{ ... }` 裡才用 `=` 指定，還會多做一次「先預設建構、再複製指定」的白工，既傷效能又無法建立強健的類別不變式（class invariant）。

---

## 1. 基本概念

- **建構子的核心職責**：建立類別不變式——讓物件在建構完成的瞬間，所有成員變數都已經處於合法且有意義的狀態，而**不依賴**呼叫端事後記得再補呼叫 `setXxx()`。
- **C++ 建構子的兩階段執行**：
  1. **階段一（進入 `{` 之前）**：先依成員在類別中的宣告順序，執行**成員初始化串列（member initializer list）**。沒寫在串列裡的類別型別成員會呼叫其預設建構子；沒寫在串列裡的內建型別成員則**什麼都不做**（殘留不確定值）。
  2. **階段二（進入 `{ ... }` 之後）**：執行建構子本體。此時所有成員都已經存在了，你在本體裡寫 `this->name = name;` 其實是**指定（assignment）**，而不是初始化（initialization）。
- **四種成員變數在建構子未明確初始化時的下場**：

| 成員型別 | 未寫在初始化串列（且無類別內初始值）時 | 寫在建構子本體 `=` 的後果 | 正確做法 |
| --- | --- | --- | --- |
| 內建型別（`int`、`double`、`bool`、原生指標） | **完全不初始化**（殘留隨機垃圾位元；讀取即 UB） | 若漏寫則永遠未初始化；補寫則延遲建立不變式 | 在初始化串列給參數值／預設值（或 C++11 類別內初始值） |
| 具預設建構子的類別型別（`std::string`、`std::vector`） | 隱式呼叫預設建構子（如空字串 `""`） | **做兩次工**：先預設建構，進本體再複製指定 | 直接在初始化串列以參數建構（1 步到位） |
| `const` 成員與參考成員（`T&`） | **編譯直接失敗** | 無法在建構子本體重新指定 | **必須**在初始化串列（或類別內初始值）初始化 |
| 沒有預設建構子的類別型別 | **編譯直接失敗** | 根本進不到本體 | **必須**在初始化串列顯式傳參建構 |

> "With classes, initialization is the responsibility of a constructor; its primary job is the initialization of variables, establishing the class invariant. The constructor must receive argument values for each parameter and use them to initialize instance variables or have a default value to assign to them. If it does not in every case, undefined behavior could result." — Ch8 §8.11 Mistake 60

---

## 2. 錯誤長什麼樣（全景）

![C++ 建構子兩階段執行時序：本體指定漏初始化 vs 成員初始化串列＋驗證](figs/m060-ctor-init-timeline.png)

- **辨識特徵（code smell）**：
  - 建構子沒有使用成員初始化串列（`: a(a), b(b)`），而是把一堆 `this->x = x;` 寫在 `{ ... }` 裡面。
  - 建構子參數刻意省略某些必要欄位，寄望呼叫端之後自己記得呼叫 `setAge()` 之類的 setter（所謂「兩段式初始化」反模式）。
  - **編譯器警告**：在 `g++ 11.4.0` 下，即使開啟 `-Wall -Wextra` 甚至 `-O2`，對漏初始化 `Person::age` 依然**零警告**！唯有開啟 `-Weffc++`（或使用靜態分析器 `clang-tidy` 的 `cppcoreguidelines-pro-type-member-init`）才會發出 `warning: 'Person::age' should be initialized in the member initialization list [-Weffc++]`。
  - **Sanitizer 訊息**：更危險的是，AddressSanitizer（ASan）與 UndefinedBehaviorSanitizer（UBSan）都**不會**攔截未初始化 `int` 的讀取（這屬於 MemorySanitizer `-fsanitize=memory` 或 Valgrind 的職責），而且在 Debug／ASan 下堆疊記憶體甚至常常「剛好為 0」，造成「在我電腦上好好的，上線就印亂碼」的經典悲劇。
- **出事層級**：**執行期（runtime）**（讀取未初始化記憶體造成 UB 與非確定性亂碼；外加多餘建構／指定造成的效能損耗）。

### 2.1 相關語言規則地圖

```text
C++98  成員初始化串列（member initializer list）        ---- 單次直接初始化＋唯一能初始化 const／參考成員（本篇核心）
C++98  [dcl.init] 內建型別預設初始化（indeterminate）   ---- 非靜態內建型別不自動歸零，讀取屬 UB
C++98  建構子拋出例外（搭配私有驗證函式）               ---- 阻止無效物件誕生，維護類別不變式（見 Mistake 74）
C++11  類別內成員初始值（default member initializer）   ---- int age{0}; 為多建構子提供安全底線（見 Mistake 5）
```

---

## 3. 判斷與修正流程

入口：在 code review 看到類別的建構子定義（尤其是有新增成員變數，或把賦值寫在建構子本體 `{ ... }` 中）。

```text
檢查類別中的每一個建構子 ->
    有把成員設值寫在建構子本體 { ... } 裡嗎？
        有 -> 改移到成員初始化串列（避免類別型別先預設建構再指定）           ## 4.2 / 4.3 / 4.4
    類別裡的所有成員變數（特別是 int / double / bool / 指標）都有初始化嗎？
        沒有（漏了某個成員，或寄望呼叫端補呼叫 setXxx）->
            ⚠ 讀取未初始化的內建型別屬 UB！                                 ## 4.1 / 4.2
            該欄位應由呼叫端提供，還是有合理的預設值？
                必須由呼叫端提供 -> 加進建構子參數，由編譯器強制傳入          ## 4.3
                有固定安全預設值 -> 在初始化串列或 C++11 類別內給預設初始值   ## 4.3 / 4.5
    參數值是否需要範圍或格式檢查（例：age >= 0）？
        需要 -> 寫私有 static 驗證函式（不合法即 throw 例外），在初始化串列呼叫 ## 4.3 / 4.4
        不需要 -> 直接於初始化串列完成初始化，保持建構子本體精簡              ## 4.3
```

---

## 4. 詳細分析

### 4.1 Problem：建構子漏掉內建型別初始化又在函式體內指定（Listing 8.21）

> "The developer should have insisted on an age being supplied in the constructor (ignored variables are bad form). The intent was for the client code to initialize the age data by a call to the setAge method, which ensures the age instance variable will be valid. When a programmer needs to remember to do this, problems likely ensue." — Ch8 §8.11 Mistake 60 / Problem

原書 `Listing 8.21` 寫了一個看起來無害的 `Person` 類別，包含一個類別型別 `std::string name` 與一個內建型別 `int age`，但建構子只收 `name`、期待使用者自己呼叫 `setAge()`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 8.21，補上標頭檔以便編譯）
#include <iostream>
#include <string>

class Person {
private:
    std::string name; // 類別型別：進入建構子本體前會先呼叫預設建構子
    int age;          // ⚠ 內建型別：未被初始化時為不確定垃圾值
public:
    // ⚠ 既漏掉 age 的初始化，又在函式體內才對 name 進行指定
    Person(const std::string& name) { this->name = name; }
    void setAge(int age) { this->age = age; }
    friend std::ostream& operator<<(std::ostream&, const Person&);
};

std::ostream& operator<<(std::ostream& o, const Person& p) {
    // ⚠ 若呼叫端沒先呼叫 setAge()，這裡讀取 p.age 直接是未定義行為（UB）
    o << p.name << " is " << p.age << " years old";
    return o;
}

int main() {
    Person joey("Joey");
    std::cout << joey << '\n'; // 印出完全不可預測的垃圾整數！
    return 0;
}
```

只要呼叫端忘記在建立 `joey` 之後立刻呼叫 `joey.setAge(...)`，`joey` 就是一個違反類別不變式的半成品，而且編譯器不會給你任何提醒。

### 4.2 Analysis：兩項隱藏代價——類別型別白做工、內建型別留垃圾

> "A constructor ensures all class instance variables are initialized before the constructor body is called. This means the default std::string constructor is called before entry to the Person constructor body. Then, in the constructor body, the assignment binds a copy of the parameter value to the instance variable." — Ch8 §8.11 Mistake 60 / Analysis

這段短短幾行的建構子其實同時犯了兩個錯：

1. **對類別型別 `name` 做了兩次工（效能損耗）**：進入 `{` 之前，編譯器已經替 `name` 呼叫過一次 `std::string()` 預設建構子；進到 `{ this->name = name; }` 時，再呼叫一次複製指定運算子（copy assignment operator）把它覆蓋掉。原本一個步驟（直接複製建構）就能解決的事，白白變成了兩個步驟；而且若參數忘了傳參考（pass by reference），還會再多一次參數複製！
2. **對內建型別 `age` 什麼都沒做（正確性災難）**：承襲自 C 語言「不為沒用到的東西付代價」的傳統，C++ 不會替區域或物件內的內建型別變數清零。進入建構子本體前，`age` 裡裝的只是那塊記憶體原本殘留的任意位元樣式。更陰險的是，有些編譯器或除錯環境會幫忙清零堆疊記憶體，導致 Debug 版看起來沒事、一上 Release 版立刻印出荒謬數值。

### 4.3 Solution：一律使用成員初始化串列，並搭配私有驗證函式（Listing 8.22／8.23）

> "The proper way to write a constructor is to ensure every instance variable is initialized explicitly. Provide a parameter value for each instance variable or supply a meaningful default value in the initialization list. Adhering to this approach will ensure every instance variable is initialized every time." — Ch8 §8.11 Mistake 60 / Solution

原書分兩步改進：
1. **強制所有成員都在初始化串列中顯式初始化（Listing 8.22）**：把 `age` 加進建構子參數，寫成 `Person(const std::string& name, int age) : name(name), age(age) {}`。從此只要有人忘了傳 `age`，編譯器就會直接報錯，同時 `name` 也只做一次直接建構。
2. **在初始化串列中呼叫私有驗證函式（Listing 8.23）**：如果欄位有合法範圍限制（例如年齡不能為負），不要等進到建構子本體才檢查，可以寫一個私有的 `static` 驗證函式，合法就回傳原值、不合法就直接拋出例外（`std::invalid_argument`），讓不合法的物件根本無法誕生：

```cpp
// 正確寫法（節錄自原書 Listing 8.23，補上標頭檔）
#include <iostream>
#include <stdexcept>
#include <string>

class Person {
private:
    std::string name;
    int age;
    // 私有靜態驗證函式：將年齡規則封裝在單一位置，不合法即拋例外
    static int validateAge(int age) {
        if (age < 0)
            throw std::invalid_argument("negative age");
        return age;
    }
public:
    // 每個成員都在初始化串列中完成驗證與初始化，建構子本體保持空白
    Person(const std::string& name, int age)
        : name(name), age(validateAge(age)) {}
    friend std::ostream& operator<<(std::ostream&, const Person&);
};
```

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch08/code/m060-uninit-bad.cpp`](code/m060-uninit-bad.cpp) 與 [`notes/ch08/code/m060-init-fixed.cpp`](code/m060-init-fixed.cpp)）。

**1. 錯誤版（`-Wall -Wextra` 在 `-O0` 與 `-O2` 下皆無警告，每次印出不同垃圾值！）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch08/code/m060-uninit-bad.cpp -o /tmp/m060-bad && /tmp/m060-bad
Joey is -2052943672 years old

$ g++ -std=c++20 -Wall -Wextra -O2 notes/ch08/code/m060-uninit-bad.cpp -o /tmp/m060-bad-o2 && /tmp/m060-bad-o2
Joey is -1021145464 years old
```

而且最能體現「在我電腦上看起來沒事」的現象——開了 `-fsanitize=address,undefined` 後，堆疊剛好被清成 `0`，竟然安靜通過：

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m060-uninit-bad.cpp -o /tmp/m060-asan && /tmp/m060-asan
Joey is 0 years old
```

唯有加上 `-Weffc++` 才會當場揪出兩個成員都沒寫進初始化串列：

```text
$ g++ -std=c++20 -Wall -Wextra -Weffc++ -O0 -g notes/ch08/code/m060-uninit-bad.cpp -o /tmp/m060-bad-eff && /tmp/m060-bad-eff
notes/ch08/code/m060-uninit-bad.cpp: In constructor ‘Person::Person(const string&)’:
notes/ch08/code/m060-uninit-bad.cpp:11:5: warning: ‘Person::name’ should be initialized in the member initialization list [-Weffc++]
   11 |     Person(const std::string& name) { this->name = name; }
      |     ^~~~~~
notes/ch08/code/m060-uninit-bad.cpp:11:5: warning: ‘Person::age’ should be initialized in the member initialization list [-Weffc++]
Joey is 1463980232 years old
```

**2. 修正版（Listing 8.23＋驗證攔截＋效能步驟實測，加上 ASan／UBSan）：0 警告、0 洩漏**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m060-init-fixed.cpp -o /tmp/m060-fixed && /tmp/m060-fixed
=== 1. 原書 Listing 8.23：合法參數 ===
Joey is 27 years old
=== 2. 驗證函式攔截無效參數（維護類別不變式）===
捕捉到例外：negative age
=== 3. 效能對照：本體指定（2 步）vs 初始化串列（1 步）===
建構子本體指定：
  [TrackedString] 預設建構
  [TrackedString] 指定運算子("Alice")
成員初始化串列：
  [TrackedString] 直接建構("Alice")
```

從第 3 段輸出可以清楚驗證：寫在建構子本體時真的跑了「預設建構 + 指定運算子」兩次；改寫在成員初始化串列時只做了一次「直接建構」。

### 4.5 筆者補充：C++ 標準精確語意、C++11 類別內初始值與原書勘誤

*(筆者補充)* 以下四點在現代 C++ 實務上特別重要：

1. **讀取未初始化 `int` 在標準上直接是 UB**：原書 Analysis 寫道 `"Access to the value is permissible, but its contents are unknown—its meaning and use are undefined."` 嚴格來說，依 C++ 標準 `[basic.indet]`，對未初始化的 `int` 進行讀取（lvalue-to-rvalue 轉換）本身**直接構成未定義行為（UB）**，而非「允許讀取只是值未知」（編譯器在最佳化時甚至有權假設該分支永不執行而直接刪掉程式碼）。
2. **為什麼驗證函式宣告成 `static` 很重要**：在 `Listing 8.23` 中，`validateAge(int)` 宣告為 `static` 成員函式，這有個隱藏的重大好處——在成員初始化串列執行期間，`*this` 尚未完整建構，`static` 函式沒有 `this` 指標，從語法層面就保證驗證邏輯不可能誤讀其他還沒初始化完畢的成員變數！
3. **C++11 類別內成員初始值（in-class member initializer）**：當一個類別有多個重載建構子，或日後有人在類別裡新增一個內建型別欄位（例如 `int score = 0;` 或 `bool active{false};`），C++11 起可以直接在宣告處給安全預設值（詳見 Mistake 5），降低某個建構子漏寫初始化的風險；同時也要留意成員初始化串列的實際執行順序永遠依照**類別內的宣告順序**，而非初始化串列裡寫的順序（詳見 Mistake 41）。
4. **原書小註記／勘誤**：
   - `Listing 8.21`、`8.22`、`8.23` 皆省略 `#include <iostream>` 與 `#include <string>`；`Listing 8.23` 另省略 `#include <stdexcept>`（`std::invalid_argument` 所需）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 成員初始化串列（member initializer list） | 緊接在建構子參數列冒號（`:`）後方的初始化語法，於進入建構子本體 `{}` 前直接建構各成員 |
| 內建型別（built-in / primitive type） | 語言原生型別（如 `int`、`double`、`bool`、指標），未顯式初始化時不會自動清零 |
| 類別型別（class type） | 使用者或標準函式庫定義的 `class`/`struct`（如 `std::string`），未寫於初始化串列時會隱式呼叫預設建構子 |
| 不確定值（indeterminate value） | 未經初始化的內建型別記憶體中殘留的任意位元內容；讀取它屬未定義行為 |
| 私有驗證函式（private validator） | 封裝單一欄位合法性檢查的類別私有（建議 `static`）函式，合法時回傳值、不合法時拋出例外 |
| 類別內成員初始值（in-class / default member initializer） | C++11 起允許於成員變數宣告處直接寫 `int age{0};`，當建構子初始化串列未指定時自動生效 |

---

## 6. 重點整理

**原書 Recommendations**
- 確保**每一個建構子**都把**每一個成員變數**明確初始化（無論是來自呼叫端傳入的參數，還是明確給定的預設值）。
- 牢記內建型別在進入建構子本體前**不會**被隱式初始化。
- 不要指望呼叫端「記得」事後補呼叫 setter 來初始化成員；把必要資料列為建構子參數，讓編譯器強制提醒呼叫端提供每個必要引數。
- 在成員初始化串列中呼叫私有的參數驗證函式以建立並守住類別不變式——將欄位規則局部化，合法就回傳原值、不合法就拋出例外。

**筆者實務補充**
- `g++ -Wall -Wextra` 甚至 ASan／UBSan 都可能放過漏初始化的整數欄位；實務上建議搭配 C++11 類別內成員初始值（`int age{0};`）當安全底線，並在 CI 加入 `clang-tidy`（`cppcoreguidelines-pro-type-member-init`）或 `-Weffc++` 檢查。

- **See also** *(筆者依書中關聯章節補充，原書本節未另列 See also)*：
  - [Mistake 5：Not using in-class initializers](../ch02/m005-not-using-in-class-initializers.md)（C++11 類別內預設成員初始值，避免多建構子漏初始化）
  - [Mistake 41：Incorrect class initialization order](../ch06/m041-incorrect-class-initialization-order.md)（成員初始化串列的實際執行順序以宣告順序為準）
  - [Mistake 74：Not throwing exceptions from constructors](../ch10/m074-not-throwing-exceptions-from-constructors.md)（為何應從建構子拋出例外阻止無效物件誕生）
- **所以呢**：第 8 章「維護類別不變式」到此告一段落——我們已經把 `name(name)` 與 `this->name = name` 用得很順手，但如果建構子或一般函式裡把參數與成員變數取成同名，什麼時候會悄悄發生「改到區域變數卻沒改到成員變數」的悲劇？第 9 章第一篇 [Mistake 61：Misunderstanding variable shadowing](../ch09/m061-misunderstanding-variable-shadowing.md) 就要揭開變數遮蔽（variable shadowing）的陷阱！
