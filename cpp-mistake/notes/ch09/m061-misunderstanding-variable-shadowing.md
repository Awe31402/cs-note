# Mistake 61：誤解變數遮蔽（Misunderstanding variable shadowing）

> 原書：Ch9 §9.1（Part 3 Classic (premodern) C++ ／ 第 9 章 Class operations）｜分類：可讀性（readability），連帶影響正確性（correctness）與有效性（effectiveness）｜最低標準：C++98

在內層作用域（inner scope）宣告與外層作用域（outer scope）同名的變數時，外層變數會被直接遮蔽而看不見；一旦忘記區分作用域，賦值會變成無意義的自我指派，運算也會抓錯資料。更糟糕的是，這類錯誤預設連 `-Wall -Wextra` 都可能完全不給警告，程式靜默編譯過關卻在執行期算出離譜的結果。

---

## 1. 基本概念

- **變數遮蔽（variable shadowing）**：內層作用域宣告了與外層作用域**同名**（型別不一定相同）的變數，導致內層程式碼在未加限定（unqualified lookup）的情況下，只能看見內層變數而看不到外層變數。
- **作用域解析運算子（scope resolution operator, `::`）**與 **`this` 指標**：存取被遮蔽的全域或命名空間變數時，可用 `::name` 或 `ns::name`；在成員函式內要區分被參數遮蔽的成員變數（instance variable）時，則必須寫 `this->member`。
- **內容遮蔽（shadowing of content）vs 意圖遮蔽（shadowing of intent）**：原書將問題拆為兩層——前者是**語法層面**的同名遮蔽（如全域 `rad`、成員 `rad`、參數 `rad` 撞名）；後者則是**語意層面**的混淆（兩個變數名稱不同，卻代表極相近的概念，例如原始陣列 `values` 與複製後的成員 `array`），編譯器完全抓不到，除錯難度更高。
- **C++ 中常見的六種變數作用域（scope）**：

| 作用域種類 | 宣告位置 | 生命週期／可見範圍 | 遮蔽風險與命名建議 |
| --- | --- | --- | --- |
| 陳述式作用域（statement scope） | `for`、`if`、`switch` 括號內 | 僅在該陳述式與其區塊內 | 範圍極小，短名（如 `i`）可接受 |
| 區域作用域（local scope） | 函式參數或 `{ ... }` 區塊內 | 宣告點至區塊結尾 `}` | 容易遮蔽類別成員或全域變數 |
| 類別作用域（class scope） | 類別定義內的成員變數 | 類別所有成員函式皆可見 | 建議加後綴／前綴（如 `radius_` 或 `m_radius`） |
| 命名空間作用域（namespace scope） | `namespace Name { ... }` 內 | 須以 `Name::var` 存取 | 最推薦用來隔離全域常數與變數 |
| 全域作用域（global scope） | 檔案頂層（未包在 namespace 內） | 宣告點至編譯單元結尾 | 風險最高，應盡量避免或加明確前／後綴 |
| 檔案作用域（file scope） | 檔案頂層加 `static` 或匿名命名空間 | 僅限目前編譯單元（translation unit） | 仍可能與函式內區域變數同名而互相遮蔽 |

> "A variable is shadowed when a later inner scope defines another variable with the same name but not necessarily the same type. The code within the inner scope cannot see the same named variable in the outer scope. In some cases, the scope resolution operator:: can be used for accessing the shadowed outer scope variable." — Ch9 §9.1 Mistake 61

---

## 2. 錯誤長什麼樣（全景）

![變數遮蔽作用域查表比較：Listing 9.1 vs Listing 9.3](figs/m061-scope-shadowing.png)

- **辨識特徵（code smell）**：
  - 檔案頂層出現極短、含糊的全域變數名稱（例如 `double rad = 1.0;`），同時類別成員與函式參數也取名為 `rad`。
  - setter／mutator 內出現看似合理、實際上是參數自我指派的 `rad = rad;`（少寫 `this->`），或在運算式裡誤把同名變數寫兩次（`return rad + rad;`）。
  - 編譯器警告：**僅開 `-Wall -Wextra` 時，`g++ 11.4` 對 `rad = rad;` 與同名遮蔽完全不發任何警告**；必須明確加上 **`-Wshadow`** 才會看到 `warning: declaration of 'rad' shadows a member of 'Circle'`。
  - 若屬於「意圖遮蔽」（如 `Listing 9.2` 的 `values` 與 `array`），連 `-Wshadow` 也無能為力，只能在測試或執行期從錯誤結果反向追查。
- **出事層級**：**維護期（可讀性下降）與執行期（邏輯錯誤、靜默算錯）**。

### 2.1 相關語言規則地圖

```text
C++98  unqualified name lookup / :: / this->  ---- 內層優先遮蔽外層；跨作用域須顯式限定（本篇核心）
C++98  constructor member initializer list    ---- Circle(double rad) : rad(rad) {} 括號外為成員、括號內為參數
C++98  namespace                              ---- 用命名空間隔離全域變數／常數，徹底防止無意遮蔽
C++17  if / switch with initializer           ---- 縮小變數作用域（statement scope），從源頭減少撞名機會
```

---

## 3. 判斷與修正流程

入口：在 code review 看到短變數名跨作用域重複出現，或函式同時持有「輸入參數」與「內部成員副本」。

```text
檢查程式中是否有同名或語意高度重疊的變數？
    全域變數與類別／區域變數同名 ->
        能消滅全域變數嗎？
            能 -> 直接移除全域狀態，改用區域變數或參數傳遞                ## 4.3
            不能（例如共用常數）-> 放進 namespace（如 global::radius）或加明確前／後綴 ## 4.1 / 4.3
    參數與類別成員同名（如 Circle(double rad) / setRadius(double rad)）->
        在成員初始化串列裡？
            是 -> 語法合法但仍會觸發 -Wshadow；建議成員改名（如 radius_）  ## 4.3 / 4.4
            否（在函式體內指派）->
                有寫 this->rad = rad; 嗎？
                    沒有（寫成 rad = rad;）-> 致命自我指派 bug！立刻修正  ## 4.1 / 4.2
                    有 -> 雖正確但易漏寫；改以成員後綴 radius_ 徹底防呆   ## 4.3 / 4.5
    變數名稱不同但語意相近（如外部 values 與複製後的成員 array）->
        核對每個操作（排序、搜尋、釋放）是否針對正確那份資料（避免意圖遮蔽）## 4.1 / 4.4
```

![意圖遮蔽（Shadowing of Intent）：Listing 9.2 的語意誤用](figs/m061-intent-shadowing.png)

---

## 4. 詳細分析

### 4.1 Problem：內容遮蔽與意圖遮蔽（Listing 9.1、Listing 9.2）

> "A content type shadowing error occurs when a mistake is made using the variable name; the scope of the used variable is inner, and the expected variable is in an outer scope." — Ch9 §9.1 Mistake 61 / Problem

原書先以 `Listing 9.1` 示範最典型的**內容遮蔽（shadowing of content）**：全域變數、類別成員變數與函式參數三個作用域全都叫 `rad`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 9.1，補上標頭檔以便編譯）
#include <iostream>
#include <stdexcept>

// 全域變數命名過短，語意不明且極易被遮蔽
double rad = 1.0;

class Circle {
private:
    // 成員變數與全域變數同名
    double rad;
public:
    // 初始化串列裡括號外是成員、括號內是參數（語法可過但易誤導）
    Circle(double rad) : rad(rad) {}

    void setRadius(double rad) {
        if (rad < 0)
            throw std::invalid_argument("negative radius");
        // ⚠ 參數 rad 遮蔽了成員 rad，這行變成無意義的自我指派！
        rad = rad;
    }

    double sum() const {
        // ⚠ 本意是「成員 rad + 全域 ::rad」，但兩個 rad 都解析為成員 rad
        return rad + rad;
    }

    double getRadius() { return rad; }
};
```

這段程式碼藏了兩個因為遮蔽造成的邏輯錯誤：`sum()` 原本想把物件半徑加上全域偏移量 `1.0`（預期 `3 + 1 = 4`），卻算出 `3 + 3 = 6`；呼叫 `setRadius(5)` 時 `rad = rad;` 只是把參數指派回參數自己，成員 `this->rad` 根本沒被更新。

接著，原書用 `Listing 9.2` 展示另一種更陰險的變體——**意圖遮蔽（shadowing of intent）**：

> "Not precisely shadowing, a common mistake occurs when similar variable names are used for the same content. More pernicious than actual shadowing, the code in listing 9.2 is a shadowing of intent, where identically named variables do not contribute to causing a problem; therefore, the simplicity of fixing the shadowing of content does not apply." — Ch9 §9.1 Mistake 61 / Problem

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 9.2 關鍵片段）
class SearchAnalyzer : public Analyzer {
public:
    // 建構子把外部傳入的 values 複製一份存進基底成員 array
    SearchAnalyzer(int* values, int size)
        : Analyzer(cloneValues(values, size), size) {
        // ⚠ 意圖遮蔽：誤把外部參數 values 拿去排序，複製出來的成員 array 仍是亂序！
        selection_sort(values, size);
    }

    std::string analyze() {
        int count = 0;
        for (int i = 0; i < 100; ++i)
            // 對未排序的成員 array 做二分搜尋 -> 幾乎全軍覆沒（找不到）
            if (binary_search(array, rand() % SIZE, size))
                ++count;
        // ...
    }
};
```

在 `Listing 9.2` 裡，`values` 與 `array` 甚至**不同名**，完全沒有語法上的 shadowing，卻因為其他 `Analyzer` 衍生類別都共用輸入陣列，開發者在寫 `SearchAnalyzer` 時腦中把 `values` 當成「要處理的那份陣列」，結果把外部陣列排好序，卻拿著沒排序的複本 `array` 去做二分搜尋，印出「找到 0 筆」而百思不得其解。

### 4.2 Analysis：為什麼編譯器默不作聲、錯誤卻難以察覺

> "When the mutator parameter is named identically to the instance variable, the this keyword must distinguish the instance variable from the parameter variable. Without this distinction, the parameter would be assigned to itself, as in listing 9.1. Some compilers will not warn about this situation but happily compile and generate code that does not do what is expected." — Ch9 §9.1 Mistake 61 / Analysis

變數遮蔽之所以危險，原因有三：
1. **由內而外的名稱查表規則**：C++ 遇到未限定名稱 `rad` 時，會從最內層作用域往外找，只要一找到就立刻停止。因此在 `setRadius(double rad)` 裡，兩個 `rad` 都是參數；在 `sum()` 裡，兩個 `rad` 都是類別成員，全域的 `::rad` 形同隱形。
2. **命名距離原則被違反**：宣告與使用位置相距越遠（尤其是全域變數），名稱越應該長且具描述性；短名 `rad` 出現在全域，讓閱讀者必須跨整個檔案確認它代表什麼。
3. **編譯器預設不報警**：如實測所示，GCC 在 `-Wall -Wextra` 下對 `rad = rad;` 與成員遮蔽**零警告**，必須額外開啟 `-Wshadow` 才會提醒。如果開發者把「參數與成員同名＋寫 `this->`」當習慣，只要有一次忘記寫 `this->`，就會埋下難以察覺的無效指派 bug。

### 4.3 Solution：命名空間隔離＋清楚區分成員與參數（Listing 9.3）

> "Global variables should be named in such a way that makes it obvious they are global variables. This approach prevents inadvertent use or confusion when a different variable is expected." — Ch9 §9.1 Mistake 61 / Solution

原書 `Listing 9.3` 給出標準修法：用 `namespace` 包裝全域變數以強制顯式限定（`global::radius`），在 mutator 中用 `this->radius = radius;` 區分成員與參數，同時在內文進一步建議**替 private 成員變數加上底線前綴或後綴**（例如 `radius_`）以徹底消除同名風險：

```cpp
// 正確示範（節錄自原書 Listing 9.3，並移除原書 namespace 結尾多餘的分號）
namespace global {
    double radius = 1.0;
}

class Circle {
private:
    double radius;
public:
    Circle(double radius) : radius(radius) {}

    void setRadius(double radius) {
        if (radius < 0)
            throw std::invalid_argument("negative radius");
        // 若採用同名參數慣例，必須嚴格加上 this-> 區分成員變數
        // （實務更推薦把成員命名為 radius_，徹底消除漏寫 this-> 的風險）
        this->radius = radius;
    }

    double sum() const {
        // 透過 namespace 限定名稱，一眼就能區分成員與全域變數
        return radius + global::radius;
    }

    double getRadius() const { return radius; }
};
```

對於全域常數或設定值，原書亦提出兩種清晰命名策略：
1. **命名空間封裝（最推薦）**：將全域常數集中放在 `namespace Constants { const double e = ...; }`（或 `enum`／`class` 的靜態成員），每次使用皆寫 `Constants::e`。
2. **統一前／後綴慣例**：若因歷史原因無法放進命名空間，則強制加上 `GLOB_` 前綴或 `_g`／`_global` 後綴，避免與區域變數混淆。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實測（完整程式碼見 [`m061-shadowing-bad.cpp`](code/m061-shadowing-bad.cpp)、[`m061-shadowing-good.cpp`](code/m061-shadowing-good.cpp) 與 [`m061-intent-shadowing.cpp`](code/m061-intent-shadowing.cpp)）。

**1. 錯誤版（`Listing 9.1`）：僅開 `-Wall -Wextra` 竟完全零警告，但結果全錯**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m061-shadowing-bad.cpp -o /tmp/m061-bad && /tmp/m061-bad
initial radius is 3
enlarged radius is 6
after setRadius(5), radius is 3
```

**2. 加上 `-Wshadow` 後，編譯器立刻抓出建構子與 `setRadius` 的成員遮蔽**

```text
$ g++ -std=c++20 -Wall -Wextra -Wshadow -O0 -g notes/ch09/code/m061-shadowing-bad.cpp -o /tmp/m061-bad2
notes/ch09/code/m061-shadowing-bad.cpp: In constructor ‘Circle::Circle(double)’:
notes/ch09/code/m061-shadowing-bad.cpp:14:19: warning: declaration of ‘rad’ shadows a member of ‘Circle’ [-Wshadow]
   14 |     Circle(double rad) : rad(rad) {}
      |            ~~~~~~~^~~
notes/ch09/code/m061-shadowing-bad.cpp:11:12: note: shadowed declaration is here
   11 |     double rad;
      |            ^~~
notes/ch09/code/m061-shadowing-bad.cpp: In member function ‘void Circle::setRadius(double)’:
notes/ch09/code/m061-shadowing-bad.cpp:16:27: warning: declaration of ‘rad’ shadows a member of ‘Circle’ [-Wshadow]
   16 |     void setRadius(double rad) {
      |                    ~~~~~~~^~~
notes/ch09/code/m061-shadowing-bad.cpp:11:12: note: shadowed declaration is here
   11 |     double rad;
      |            ^~~
```

**3. 修正版（`namespace global` ＋ 成員命名 `radius_`）：`-Wall -Wextra -Wshadow` 零警告且輸出正確**

```text
$ g++ -std=c++20 -Wall -Wextra -Wshadow -O0 -g notes/ch09/code/m061-shadowing-good.cpp -o /tmp/m061-good && /tmp/m061-good
initial radius is 3
enlarged radius is 4
after setRadius(5), radius is 5
```

**4. 意圖遮蔽（`Listing 9.2`）：未排序 `array` 導致搜尋 0 筆 vs 修正後找到 40 筆（ASan/UBSan 零洩漏）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch09/code/m061-intent-shadowing.cpp -o /tmp/m061-intent-bad && /tmp/m061-intent-bad
There were 0 random values found.

$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined -DFIX_BUG notes/ch09/code/m061-intent-shadowing.cpp -o /tmp/m061-intent-good && /tmp/m061-intent-good
There were 40 random values found.
```

### 4.5 筆者補充：命名底線規則、`-Wshadow` 與原書勘誤

*(筆者補充)* 以下三點值得在實務開發時一併注意：

1. **成員加底線要避開 C++ 保留識別字**：原書建議為 private 成員加底線前綴或後綴，實務上**強烈建議用後綴底線 `radius_` 或 `m_radius`**，而不是前綴底線 `_radius`——因為 C++ 標準 `[lex.name]` 保留了所有「全域作用域以單底線開頭」、「雙底線 `__`」以及「底線接大寫字母 `_A`」的識別字供編譯器與標準函式庫使用，統一寫後綴 `radius_` 最安全，也能在開啟 `-Wshadow` 時完全零警告（不像 `this->radius = radius;` 仍會觸發 `-Wshadow`）。
2. **善用現代 C++ 縮小作用域與取代裸指標**：C++17 起的 `if (auto x = ...; cond)` 可把變數鎖在 statement scope；而 `Listing 9.2` 若用 `std::vector<int>` 取代裸指標 `int*` 並把輸入參數宣告為 `const std::vector<int>& values`，嘗試呼叫 `std::sort(values.begin(), values.end())` 就會在**編譯期直接報錯**，連「意圖遮蔽」都能靠 `const` 正確性提前攔下！
3. **原書小註記／勘誤**：
   - `Listing 9.1`、`9.2`、`9.3` 皆省略必要標頭檔（`<iostream>`、`<stdexcept>` 等），`Listing 9.2` 亦省略輔助函式並漏掉釋放 `main()` 配置的 `numbers`（會造成記憶體洩漏）；`Listing 9.3` 的 `namespace global { ... };` 結尾多了一個分號（`-Wpedantic` 會警告）。
   - `Analysis` 第二段寫道 `"Consider the setRadius method: the code needs to reference the global rad variable"`，實際上 `Listing 9.1` 需要參考全域 `rad` 的方法是 **`sum()`**（而非 `setRadius()`，`setRadius` 只是要指派成員 `this->rad`）。
   - `Solution` 結尾範例寫 `const double e = 2.7182828283;`，自然常數 $e$ 精確值應為 `2.718281828459...`（小數第 6 位誤植為 `2`；C++20 起標準庫 `<numbers>` 已提供 `std::numbers::e`）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 變數遮蔽（variable shadowing） | 內層作用域宣告與外層作用域同名的變數，使外層變數在內層無法直接以未限定名稱存取 |
| 內容遮蔽（shadowing of content） | 語法層面的同名遮蔽，如全域、成員、參數同名造成讀寫錯對象 |
| 意圖遮蔽（shadowing of intent） | 語意層面的混淆：變數名稱不同但用途高度重疊，開發者誤操作成另一份資料 |
| 作用域解析運算子（scope resolution operator, `::`） | 用來顯式指定全域（`::x`）或命名空間／類別作用域（`ns::x`、`Cls::x`）的運算子 |
| 成員初始化串列（member initializer list） | 建構子標頭後以 `:` 帶出的成員初始化區段，括號外解析為成員名、括號內解析為參數名 |
| 編譯器警告 `-Wshadow` | GCC／Clang 用來偵測內層宣告遮蔽外層變數或成員的編譯選項（不包含在 `-Wall -Wextra` 中） |

---

## 6. 重點整理

**原書 Recommendations**
- 變數的宣告位置距離使用處越遠，名稱就應該越長、越具描述性，並搭配更明確的存取方式（例如封裝進 `namespace`）。
- 盡可能避免使用全域變數，以同時防止設計不良與變數遮蔽問題。
- 牢記重複使用相同變數名稱會嚴重干擾閱讀者理解程式意圖與正確用法。
- 同時提防**內容遮蔽**（語法層面、較易修正）與**意圖遮蔽**（語意層面、名稱不同卻更隱蔽難查，尤其在相似程式碼使用不同變數名時）。

**筆者實務補充**
- 在 CI／建置腳本中開啟 `-Wshadow`（並使用 `radius_` 後綴命名成員變數），搭配 `const` 正確性（如唯讀輸入參數標 `const`），就能把大部分內容遮蔽與一部分意圖遮蔽都在編譯期直接攔下。

- **See also**：
  - [Mistake 10：Failing to use if with initialization](../ch03/m010-failing-to-use-if-with-initialization.md)（用 C++17 `if` 初始化語法縮小變數作用域）
  - [Mistake 60：Failing to initialize all instance variables](../ch08/m060-failing-to-initialize-all-instance-variables.md)（類別成員初始化串列與成員初始化順序）
  - [Mistake 100：Ignoring compiler warnings](../ch12/m100-ignoring-compiler-warnings.md)（善用編譯器警告提早攔截潛在錯誤）
- **所以呢**：搞清楚變數在不同作用域裡的「身分與可見度」後，下一篇 Mistake 62 要把焦點轉向物件本身的身分唯一性——**當一個類別代表世界上獨一無二的實體時，要怎麼徹底阻止它被偷偷複製？**
