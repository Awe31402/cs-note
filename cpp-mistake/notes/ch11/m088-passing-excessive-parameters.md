# Mistake 88：傳遞過多函式參數（Passing excessive parameters）

> 原書：Ch11 §11.8（Part 3 Classic (premodern) C++ ／ 第 11 章 Functions and coding）｜分類：可讀性（readability），對有效性（effectiveness）略有影響｜最低標準：C++98（指定初始化器為 C++20）

C++ 沒有像 Python 或 JavaScript 那樣的具名參數（named parameters），呼叫端只能嚴格依照位置順序傳入引數（argument）。當一個函式或建構子一口氣要求五、六個以上參數——尤其相鄰參數型別還相同時——呼叫端只要憑直覺把兩個引數顛倒，程式不只不會報錯、連警告都沒有，錯誤資料就會悄悄寫進物件裡。

---

## 1. 基本概念

- **位置參數（positional parameters）與具名參數（named parameters）**：C++ 的函式呼叫只看引數出現的位置來對應形參（parameter）。若連續多個參數都是 `std::string` 或 `int`，編譯器完全無法辨別呼叫端是否把 `month` 和 `day` 寫反。
- **參數物件（parameter object）**：將一組概念相關的參數打包進一個輕量的 `struct`，讓呼叫端透過「欄位名稱」填寫資料，再以單一物件傳給函式或建構子。原書俗稱它為 POD（plain old data）；若依 C++ 標準嚴格區分，含 `std::string` 的結構實為**聚合型別（aggregate type）**（詳見 §4.5）。
- **工作記憶上限與介面直覺性**：原書提醒，人腦短期記憶能輕鬆追蹤的參數數量大約在 **3 個以內**；超過之後，即使作者當下覺得順序「很明顯」，其他呼叫者或三個月後的自己幾乎必然需要反覆查定義。
- **C++ 減少長參數列與模擬具名參數的四種常見作法** *(筆者補充：整理原書與現代 C++ 實務)*：

| 作法 | 最低標準 | 順序是否自由 | 能否擋下漏填欄位 | 適用情境 |
| --- | --- | --- | --- | --- |
| 原書參數物件（`struct personPOD` 逐欄賦值） | C++98 | 自由（任意順序賦值） | 無法自動擋，須搭配預設初值與建構子驗證 | 需相容舊標準、想快速重構長參數列 |
| 概念分組型別（`FullName` ＋ `BirthDate`） | C++98 | 概念間靠型別隔離，內部仍簡短（≤ 3 欄） | 配合建構子或驗證即可在編譯／建構期擋下 | 參數可明確歸類為數個獨立領域概念（最強推薦） |
| 聚合型別 ＋ 指定初始化器（`{.year = 2000, ...}`） | C++20 | 須照欄位宣告順序，但每個欄位皆具名 | 未列欄位會自動值初始化（`0`／`""`），可配合驗證 | 現代 C++20 專案的設定結構（options/config struct） |
| 建造者模式（Builder / fluent interface） | C++98 | 自由（鏈式 `.first(...).year(...)`） | 可在 `.build()` 統一檢查必填項與類別不變式 | 參數眾多、且有多組選填與必填交錯的複雜物件 |

> "The benefit of named parameters has been demonstrated in languages like Python and JavaScript. C++ currently does not have this powerful feature, so parameter lists must be followed precisely. Sometimes, the order of parameters should be more intuitive, but long lists make doing so difficult." — Ch11 §11.8 Mistake 88

---

## 2. 錯誤長什麼樣（全景）

![過多同型別位置參數的靜默錯位與參數物件具名傳遞比較](figs/m088-param-mapping.png)

- **辨識特徵（code smell）**：
  - 函式或建構子參數超過 3～4 個，且出現連續多個相同型別（例如三個 `std::string` 接三個 `int`、或一連串 `bool` 與 `double`）。
  - 參數命名過度簡寫（`f, l, m, y, d, mo`），呼叫點只看到一整排字面常數（literal），例如 `Person("Ann", "Konda", "A.", 2000, 14, 3)`，不跳去看宣告根本猜不出每個數值的意義。
  - **編譯器警告**：**完全沒有任何警告**（`g++ -Wall -Wextra` 靜默通過），因為所有引數型別皆合法匹配；僅在少數靜態分析工具（如 `clang-tidy` 的 `bugprone-easily-swappable-parameters`）啟用時才會提出警示。
- **出事層級**：**維護期（maintainability）與執行期邏輯錯誤（runtime logic bug）**——介面難以正確使用，呼叫端一旦傳反引數，資料默默錯位並破壞類別不變式（class invariant），卻不會產生編譯錯誤。

### 2.1 相關語言規則地圖

```text
C++98  positional arguments / aggregate struct  ---- 無具名參數，靠 struct 參數物件補救（本篇核心）
C++11  in-class member initializers (int y = 0) ---- 避免 struct 漏填欄位時殘留未初始化垃圾值
C++11  explicit single-argument constructor     ---- 防止 personPOD 被意外隱含轉型成 Person
C++20  designated initializers ({.a = 1, .b=2}) ---- 語言原生具名初始化聚合體（須依宣告順序）
C++20  std::is_pod deprecated                   ---- 標準拆分為 is_trivial 與 is_standard_layout
```

---

## 3. 判斷與修正流程

入口：在 code review 看到參數超過 3 個的函式或建構子，或呼叫端出現一連串型別相同、難以辨識順序的引數。

```text
檢查函式／建構子參數列：參數數量是否 > 3，或存在連續多個同型別參數？
    否 -> 保持簡短直覺的參數列，確保參數命名清晰
    是 -> 檢視參數順序是否直覺、呼叫點能否一眼看懂每個引數意義？
        容易混淆／傳錯（如 3 個 string + 3 個 int）->                  ## 4.1 / 4.2
            這些參數能拆成獨立的領域概念嗎（如 FullName + BirthDate）？
                能 -> 拆分為各自內聚的小型別（強烈推薦，連型別都防呆）   ## 4.3 / 4.4 / 4.5
                單純一組設定／傳遞資料 -> 封裝成參數物件（struct）      ## 4.3
                    專案已用 C++20？
                        是 -> 搭配成員預設初值 + 指定初始化器 + 建構子驗證 ## 4.4 / 4.5
                        否 -> 成員給預設初值，並在目標建構子檢查漏填欄位   ## 4.3 / 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：六個順序反直覺的建構子參數（Listing 11.13）

> "Some functions have long parameter lists, and their order may need to be made apparent. The following code demonstrates a class where several parameters had (apparently!) some meaningful order to the developer. However, class users might need clarification on the order, making incorrect use likely." — Ch11 §11.8 Mistake 88 / Problem

原書 `Listing 11.13` 的 `Person` 類別要求呼叫端一次傳入六個參數（三個字串代表姓名、三個整數代表出生年月日），不只參數名稱是單字母縮寫，連排列順序都與多數人的直覺相反：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 11.13，補上標頭檔以便編譯）
#include <iostream>
#include <string>

class Person {
private:
    std::string first;
    std::string middle;
    std::string last;
    int year;
    int month;
    int day;
public:
    // ⚠ 參數多、命名簡略，且順序是 (first, last, middle, year, day, month)
    Person(const std::string& f, const std::string& l, const std::string& m,
           int y, int d, int mo)
        : first(f), middle(m), last(l), year(y), month(mo), day(d) {}
    const std::string& getFirst() const { return first; }
    int getYear() const { return year; }
};

int main() {
    // ⚠ 呼叫端必須死背 6 個引數的位置與反直覺順序
    Person p("Ann", "Konda", "A.", 2000, 14, 3);
    std::cout << p.getFirst() << " is " << 2024 - p.getYear() << " years old\n";
    return 0;
}
```

單看 `Person p("Ann", "Konda", "A.", 2000, 14, 3);`，幾乎沒有讀者會立刻猜到 `"Konda"` 是姓氏排在第二位、`14` 是日期排在月份前面。只要把日期換成 `2000, 5, 3`（五月三日還是三月五日？），連程式碼審查者都完全看不出有沒有傳錯。

### 4.2 Analysis：為什麼編譯器救不了你

> "Since the six parameters are required, the caller must supply each in the proper order. It is easy to mistakenly specify the name in first, middle, and last order (which is intuitive for many developers). Still, the developer arranged them in first, last, and middle order. While this approach is not wrong, per se, it must be clarified." — Ch11 §11.8 Mistake 88 / Analysis

這個設計的致命點在於**型別安全完全失效**：
1. **連續同型別參數讓錯位靜默通過**：三個姓名參數都是 `const std::string&`，三個日期參數都是 `int`。呼叫端若憑常見直覺寫成 `Person("Ann", "A.", "Konda", 2000, 3, 14)`，編譯器會開心地把 `"A."` 存進 `last`、`"Konda"` 存進 `middle`、`14` 存進 `month`、`3` 存進 `day`——產出一個出生在「2000 年 14 月 3 日」的物件。
2. **單字母形參名讓 IDE 提示也失去價值**：即使現代 IDE 會顯示參數名稱提示，看到 `f, l, m, y, d, mo` 仍無法瞬間辨別 `m` 還是 `mo` 才是月份。
3. **高認知負擔**：原書指出，參數一旦超過三個，呼叫者每次呼叫都要回頭翻看標頭檔確認順序，既拖慢開發（effectiveness），也大幅提高日後維護時改錯的風險（readability）。

### 4.3 Solution：改用參數物件作為具名傳輸層（Listing 11.14）

> "Named parameters would make this approach much more manageable. Without support in C++, an alternative is to use a plain old data (POD) structure; some call this a parameter object. The POD is a transfer layer—it allows users to use field names in an order that makes sense to them and carries that data to the constructor." — Ch11 §11.8 Mistake 88 / Solution

原書的解法是定義一個單純承載欄位的結構 `personPOD` 作為**參數物件（parameter object）**，並為 `Person` 提供接收 `const personPOD&` 的建構子：

```cpp
// 正確示範（節錄自原書 Listing 11.14，補上標頭檔）
struct personPOD {
    std::string first;
    std::string middle;
    std::string last;
    int year;
    int month;
    int day;
};

class Person {
private:
    std::string first;
    std::string middle;
    std::string last;
    int year;
    int month;
    int day;
public:
    Person(const std::string& f, const std::string& l, const std::string& m,
           int y, int d, int mo)
        : first(f), middle(m), last(l), year(y), month(mo), day(d) {}
    // 透過參數物件具名取值，不再依賴位置順序
    Person(const personPOD& pp)
        : first(pp.first), middle(pp.middle), last(pp.last),
          year(pp.year), month(pp.month), day(pp.day) {}
    const std::string& getFirst() const { return first; }
    int getYear() const { return year; }
};

int main() {
    // 呼叫端可按自己最順手的順序，以欄位名稱明確賦值
    personPOD pp;
    pp.month = 3;
    pp.day = 14;
    pp.year = 2000;
    pp.last = "Konda";
    pp.first = "Ann";
    pp.middle = "A.";

    Person p(pp);
    std::cout << p.getFirst() << " is " << 2024 - p.getYear() << " years old\n";
    return 0;
}
```

同時原書也特別提醒一個重要前提：**參數物件本身不會強迫呼叫端填完所有欄位**（例如漏寫 `pp.day = 14;` 時，`int day` 會殘留未初始化值）。因此除了使用參數物件，還必須替欄位加上預設初值並在目標類別的建構子裡驗證資料完整性，才能守住類別不變式。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch11/code/m088-excessive-params.cpp`](code/m088-excessive-params.cpp) 與 [`notes/ch11/code/m088-parameter-object.cpp`](code/m088-parameter-object.cpp)）。

**1. 錯誤版（`Listing 11.13` 延伸）：憑直覺傳入 `(first, middle, last, year, month, day)`，0 編譯警告、資料直接錯位**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch11/code/m088-excessive-params.cpp -o /tmp/m088-bad && /tmp/m088-bad
Ann is 24 years old
誤傳結果 -> 姓名: Ann Konda A.，生日: 2000-14-3
```

**2. 修正版（`Listing 11.14` 參數物件 ＋ C++20 概念分組與建構子驗證）：通過 `static_assert` 驗證且能即時攔截漏填欄位**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch11/code/m088-parameter-object.cpp -o /tmp/m088-good && /tmp/m088-good
[Listing 11.14] Ann is 24 years old (birth: 2000-3-14)
[C++20 概念分組] Ann is 24 years old (birth: 2000-3-14)
[防呆攔截] 漏填出生日期已被攔下: 出生日期不合法或漏填
```

### 4.5 筆者補充：C++ 標準中的 POD vs Aggregate、C++20 指定初始化器與原書勘誤

*(筆者補充)* 實務上採用參數物件時，有四個原書未細說但很關鍵的現代 C++ 細節：

1. **`personPOD` 在 C++ 標準下其實不是 POD，而是聚合型別（aggregate）**：原書以口語稱單純裝資料的 `struct` 為 POD，但依 C++11–C++17 標準，POD 必須同時滿足 `is_trivial`（無自訂建構／解構子等）與 `is_standard_layout`。由於 `personPOD` 含有 `std::string` 成員，本機實測 `static_assert(std::is_aggregate_v<personPOD>)` 與 `static_assert(!std::is_trivial_v<personPOD>)` 皆成立——它在標準用語中屬於 **aggregate** 而非嚴格 POD；況且 C++20 已棄用 `std::is_pod`。寫程式時稱它為「參數物件（parameter object）」或「設定結構（config/spec aggregate）」更精準。
2. **拆成內聚的小型別比單一大 `struct` 更好**：正如原書 Recommendations 提到「替不同概念建立獨立結構」，與其把六個欄位全塞進一個 `personPOD`，拆成 `FullName` 與 `BirthDate`（如 [`m088-parameter-object.cpp`](code/m088-parameter-object.cpp) 的 `SafePerson`）不只讓 `Person` 建構子縮成兩個不同型別的參數（編譯期直接禁止對調），還能被其他需要姓名或日期的類別複用——這與 C++ Core Guidelines `I.24`（避免相鄰同型別無關參數）完全一致。
3. **C++20 指定初始化器（designated initializers）與單參數 `explicit`**：C++20 允許寫 `BirthDate{.year = 2000, .month = 3, .day = 14}`，既保留具名可讀性，又會把漏寫的欄位自動值初始化為 `0`，不再留下未初始化垃圾值；但請注意與 C99 不同，**C++20 要求指定初始化器必須照結構體內欄位的宣告順序撰寫**。另建議單參數建構子 `Person(const personPOD&)` 加上 `explicit`（呼應 Mistake 68），避免意外隱含轉型。
4. **原書小註記**：
   - 原書 `Listing 11.13` 與 `Listing 11.14` 省略了 `#include <iostream>` 與 `#include <string>`（本機範例已補齊）。
   - `Listing 11.14` 雖將 `struct personPOD` 稱為 POD，但因包含 `std::string` 成員，在 C++ 標準術語中應屬聚合型別（aggregate）而非 POD；且該範例仍保留原本易誤用的 6 參數建構子，也尚未幫 `int` 欄位補預設初值或建構子驗證（實務上應一併補上）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 位置參數（positional parameters） | 依引數出現的位置順序綁定到對應形參的傳參方式，為 C++ 預設機制 |
| 具名參數（named parameters） | 呼叫時直接寫出參數名稱的語法（如 Python `f(month=3, day=14)`），C++ 尚未原生支援 |
| 參數物件（parameter object） | 把多個相關參數封裝成單一 `struct` 傳遞的重構手法，用來降低參數數量與避免順序混淆 |
| 聚合型別（aggregate type） | 無使用者宣告建構子、無私有非靜態成員等條件的 `struct`／陣列，可用大括號與 C++20 指定初始化器初始化 |
| POD（plain old data） | C++98–C++17 用來指稱相容 C 記憶體佈局且具平凡特殊成員的型別（C++20 已棄用 `std::is_pod`）；常被口語泛指純資料 `struct` |
| 指定初始化器（designated initializers） | C++20 引入的 `{.field = value}` 語法，可在聚合初始化時標明欄位名稱 |

---

## 6. 重點整理

**原書 Recommendations**
- 替函式的參數數量設下明確上限（建議約 3 個以內），超過上限就改用參數物件（原書稱 POD）作為傳輸層；不同概念應各自建立獨立的參數結構，維持概念一致與內聚。
- 確保參數物件的每個欄位都有正確初始化，避免漏填資料而破壞類別不變式（class invariant）。
- 在需要具名參數但語言未提供時，善用參數物件結構來提升呼叫點的可讀性與正確性。

**筆者實務補充**
- 在 C++20 專案中，將 `struct` 成員加上預設初值（如 `int year = 0;`）、呼叫端搭配指定初始化器 `{.year = 2000, ...}`、並在目標建構子做有效性驗證，可一次解決「順序錯位」與「漏填垃圾值」兩大風險；開啟 `clang-tidy` 的 `bugprone-easily-swappable-parameters` 也能在 CI 階段自動揪出危險簽章。

- **See also**：
  - [Mistake 49：Overusing default constructors](../ch07/m049-overusing-default-constructors.md)（避免濫用預設建構子導致物件處於未完整初始化狀態）
  - [Mistake 60：Failing to initialize all instance variables](../ch08/m060-failing-to-initialize-all-instance-variables.md)（確保每個成員變數都確實初始化，守住類別不變式）
  - [Mistake 68：Overusing implicit conversion constructors](../ch09/m068-overusing-implicit-conversion-constructors.md)（單參數建構子 `Person(const personPOD&)` 建議加上 `explicit`）
- **所以呢**：把過長的參數列收拾乾淨之後，函式的「入口」變得清晰可控了；但若函式「本體」把好幾個階段的邏輯全塞在一起越長越肥，該怎麼拆才不會反而把細節推給呼叫端？下一篇 Mistake 89 就要談**如何把過長的多行為函式拆成小函式與編排函式**。
