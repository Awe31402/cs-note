# Mistake 70：未將不修改狀態的成員函式標記為 const（Failing to mark nonmutating methods constant）

> 原書：Ch9 §9.10（Part 3 Classic (premodern) C++ ／ 第 9 章 Class operations）｜分類：正確性（correctness）與有效性（effectiveness）｜最低標準：C++98

如果一個只負責讀取或計算狀態的成員函式忘了在宣告尾端加上 `const`，編譯器就會認定它「被允許修改實例變數」，不但無法在編譯期幫你攔截夾雜在複雜邏輯裡的意外改動（進而悄悄破壞類別不變式），還會導致任何透過 `const` 物件、指標或參考操作該類別的程式碼通通編譯不過。

---

## 1. 基本概念

- **常數成員函式（const member function）**：在成員函式參數列表之後加上 `const` 修飾詞（例如 `int getAge() const`），本質上是把該函式隱含接收的 `this` 指標型別從 `T* const` 改為 `const T* const`。如此一來，函式體內只要嘗試修改任何非 `mutable` 實例變數，或呼叫同類別的非 `const` 成員函式，編譯器都會立刻報錯。
- **直接存取子與計算型存取子（accessor / computing accessor）**：原書將不修改物件狀態的查詢方法分成兩種——直接回傳成員變數的存取子（如 `getName()`），以及透過成員變數推算結果再回傳的計算型存取子（如 `area()`、`getYear()`）；兩者皆應標記 `const`。
- **成員函式周邊的 `const` 與 `mutable` 常見形式** *(筆者補充：整理 C++ 實務上常混淆的四種寫法)*：

| 寫法範例 | `const` 修飾對象 | 隱含 `this` 指標型別 | 能否修改成員／能否被 `const` 物件呼叫 |
| --- | --- | --- | --- |
| `int getAge()` | 無（非 `const` 成員函式） | `Person* const` | 可修改任何成員；**不可**被 `const Person` 呼叫 |
| `int getAge() const` | 成員函式本身（修飾 `this`） | `const Person* const` | 不可修改非 `mutable` 成員；**可**被 `const` 與非 `const` 物件呼叫 |
| `const std::string& getName() const` | 回傳型別＋成員函式兩處皆 `const` | `const Person* const` | 函式內唯讀，且呼叫端也無法透過回傳參考修改內部狀態 |
| 成員宣告為 `mutable int cache;` | 允許特定成員在 `const` 函式中改寫 | `const Person* const`（例外開放該成員） | 僅用於快取、mutex 等不改變「邏輯常數性（logical constness）」的輔助狀態 |

> "A const method never modifies the instance variables; it only directly or indirectly returns those state variables. The direct approach is called an accessor, and the indirect approach is a computing accessor." — Ch9 §9.10 Mistake 70

---

## 2. 錯誤長什麼樣（全景）

![const 成員函式與隱含 this 指標型別比較](figs/m070-const-this-ptr.png)

- **辨識特徵（code smell）**：
  - 函式名稱明顯是查詢性質（`get*`、`is*`、`has*`、`size`、`empty`、`area`、`print`、`format*`），參數列表後方卻沒有 `const`。
  - 函式簽章回傳 `const std::string&`（看起來很像唯讀），但函式尾端仍漏寫 `const`（原書 `Listing 9.25` 的 `getName()` 正是如此）。
  - 編譯器訊息：
    - 漏標 `const` 又誤改成員時：`-Wall -Wextra` **零警告**，因為編譯器無從得知修改是否出於本意。
    - 呼叫端傳入 `const Person&` 時：`g++` 報錯 `error: passing 'const Person' as 'this' argument discards qualifiers [-fpermissive]`。
- **出事層級**：**執行期（runtime）**（靜默破壞物件狀態與類別不變式）與**維護期／編譯期（compile-time）**（一旦上游改成以 `const&` 傳遞物件，下游立刻爆發連鎖編譯失敗，即所謂 `const`-correctness 傳染效應）。

### 2.1 相關語言規則地圖

```text
C++98  const member function / const this     ---- 尾端 const 讓 this 成為 const T* const（本篇主角）
C++98  const overloading                      ---- 同名函式可依物件是否為 const 各自提供 const / 非 const 版本
C++98  mutable data member                    ---- 區分位元常數性（bitwise const）與邏輯常數性（logical const）
C++11  const constexpr member function        ---- C++11 constexpr 成員隱含 const；C++14 起解除隱含，須顯式標 const
```

---

## 3. 判斷與修正流程

入口：在撰寫或 code review 類別的每一個非靜態成員函式時。

```text
檢視這個非靜態成員函式是否需要修改物件的可觀察狀態（實例變數）？
    需要修改（mutator / 指定運算子 / 改變狀態的業務動作）->
        不要加 const（加了會編譯失敗）                           ## 4.3
    不需要修改（accessor / 計算型 accessor / 格式化 / 查詢）->
        是否連實例變數都完全沒讀到？
            是（純函式）-> 改考慮宣告為 static 類別方法           -> 見 Mistake 71
            否（有讀取實例變數）-> 務必在函式尾端加上 const       ## 4.1 / 4.3
                加完後編譯失敗（error: read-only object）？
                    檢查報錯行：是手誤／意外改寫嗎？
                        是 -> 立刻移除該錯誤改寫，成功抓出 bug！  ## 4.2 / 4.4
                        否（例如快取／mutex 鎖）-> 評估 mutable   ## 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：未標 `const` 的存取子悄悄修改狀態（Listing 9.25）

> "These methods can easily—and perhaps wrongly—modify state variables. The compiler cannot prevent unintended modifications to the state. When this happens, the object may violate the class invariant, and if unintended, the object ends up in an incorrect state." — Ch9 §9.10 Mistake 70 / Problem

原書 `Listing 9.25` 將大型專案中常見的「冗長且帶複雜邏輯的存取子」簡化到只剩骨幹：`Person::getAge()` 原本只該讀取年齡，卻因為沒有標記 `const`，不小心夾雜了一行 `++age;` 也能安然通過編譯（此外 `getName()` 雖回傳 `const std::string&`，本身同樣漏寫了尾端 `const`）：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 9.25，補齊標頭檔以便編譯）
#include <iostream>
#include <string>

class Person {
private:
    std::string name;
    int age;
public:
    Person(const std::string& name, int age) : name(name), age(age) {}
    // ⚠ 漏標 const：對 const Person 物件將無法呼叫
    const std::string& getName() { return name; }
    // ⚠ 漏標 const：編譯器無法察覺這行 ++age 是意外修改
    int getAge() {
        ++age;  // oops, unintentional
        return age;
    }
};

int main() {
    Person amy("Aimee", 26);
    std::cout << amy.getName() << " is " << amy.getAge() << " years old\n";
    return 0;
}
```

結果 `amy` 明明是以 `26` 歲建構的，光是在輸出敘述裡呼叫一次 `amy.getAge()` 就印出 `27`，若再讀一次更會變成 `28`——單純的讀取操作竟然成了破壞物件狀態的元兇。

### 4.2 Analysis：為什麼編譯器無法靠警告幫你抓包

> "As noted, the compiler cannot suggest a warning because it cannot know if the modification is correct or an error—it must assume that the change is correct. What is needed is some means to prevent inadvertent modification to state variables." — Ch9 §9.10 Mistake 70 / Analysis

在只有十幾行的示範裡，`++age;` 一眼就看得出不對勁；但在真實程式碼庫裡，存取子往往混雜條件分支、邊界檢查或輔助計算，誤把 `==` 寫成 `=`、或在無意間更動某個實例變數（例如呼叫了另一個會改狀態的私有方法）非常容易發生。只要函式沒有宣告為 `const`，編譯器就**必須假設你本來就要修改成員**，因此連 `-Wall -Wextra` 都不會發出任何警告。唯一能把這類「意圖與實作不符」交由編譯器把關的方式，就是明確在函式簽章上宣告 `const` 契約。

### 4.3 Solution：所有不修改狀態的成員函式一律加上 `const`（Listing 9.26）

> "It is recommended to mark every method const that can be done so. There is no downside to wrongly marking a method const aside from its correctly modifying code being flagged as an error." — Ch9 §9.10 Mistake 70 / Solution

原書提出一個既省力又安全的開發策略：**預設把能標 `const` 的成員函式全部標上 `const`**。這麼做完全沒有風險——最壞情況也只是「原本確實該修改狀態的函式」在編譯時被標記為錯誤，檢視後移除 `const` 即可；反過來說，凡是不該修改狀態的方法，只要有人不小心動到任何成員變數，編譯器就會第一時間抓出來：

```cpp
// 正確寫法（節錄自原書 Listing 9.26，補齊標頭檔）
class Person {
private:
    std::string name;
    int age;
public:
    Person(const std::string& name, int age) : name(name), age(age) {}
    // 加上 const：保證不修改任何實例變數，且 const 物件亦可呼叫
    const std::string& getName() const { return name; }
    // 加上 const：若殘留 ++age;，編譯期即報錯並迫使修正
    int getAge() const {
        return age;
    }
};
```

標上 `const` 之後不只堵住了意外修改狀態的破口，也讓函式簽章本身成為可由編譯器驗證的文件（self-documenting interface），呼叫端一看就知道呼叫 `getAge()` 安全無副作用。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch09/code/m070-nonconst-accessor.cpp`](code/m070-nonconst-accessor.cpp) 與 [`notes/ch09/code/m070-const-accessor.cpp`](code/m070-const-accessor.cpp)）。

**1. 錯誤版：`-Wall -Wextra` 零警告通過，每讀一次年齡就多一歲**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m070-nonconst-accessor.cpp -o /tmp/m070-bad && /tmp/m070-bad
Aimee is 27 years old
Aimee is 28 years old
```

**2. 錯誤版搭配 `const Person&` 參數：立刻編譯失敗**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -DDEMO_CONST_OBJ_ERROR notes/ch09/code/m070-nonconst-accessor.cpp -o /tmp/m070-err1
notes/ch09/code/m070-nonconst-accessor.cpp: In function ‘void printPerson(const Person&)’:
notes/ch09/code/m070-nonconst-accessor.cpp:26:27: error: passing ‘const Person’ as ‘this’ argument discards qualifiers [-fpermissive]
   26 |     std::cout << p.getName() << " is " << p.getAge() << " years old\n";
      |                  ~~~~~~~~~^~
notes/ch09/code/m070-nonconst-accessor.cpp:14:24: note:   in call to ‘const string& Person::getName()’
   14 |     const std::string& getName() { return name; }
      |                        ^~~~~~~
notes/ch09/code/m070-nonconst-accessor.cpp:26:51: error: passing ‘const Person’ as ‘this’ argument discards qualifiers [-fpermissive]
   26 |     std::cout << p.getName() << " is " << p.getAge() << " years old\n";
      |                                           ~~~~~~~~^~
notes/ch09/code/m070-nonconst-accessor.cpp:17:9: note:   in call to ‘int Person::getAge()’
   17 |     int getAge() {
      |         ^~~~~~
```

**3. 修正版若仍誤寫 `++age;`：編譯器立刻攔截**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -DDEMO_MUTATION_ERROR notes/ch09/code/m070-const-accessor.cpp -o /tmp/m070-err2
notes/ch09/code/m070-const-accessor.cpp: In member function ‘int Person::getAge() const’:
notes/ch09/code/m070-const-accessor.cpp:18:11: error: increment of member ‘Person::age’ in read-only object
   18 |         ++age;  // 編譯失敗：read-only object 中不可修改成員
      |           ^~~
```

**4. 修正版正常執行：支援 `const Person&`，多次讀取狀態完全一致**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m070-const-accessor.cpp -o /tmp/m070-good && /tmp/m070-good
Aimee is 26 years old
Aimee is 26 years old
```

### 4.5 筆者補充：常數正確性、`mutable` 與原書勘誤

*(筆者補充)* 實務開發與閱讀原書本節時，還有三點值得留意：

1. **`const`-correctness 的連鎖效應**：在現代 C++ 中，函式參數傳遞物件幾乎都優先用 `const T&`（見 Mistake 86）。只要底層類別有一個存取子忘記標 `const`，所有接收 `const T&` 的上層函式就會被迫二選一——要麼放棄 `const&` 改傳值／非 `const` 參考，要麼回頭修改底層類別甚至祭出危險的 `const_cast`。從一開始就落實「非修改方法一律 `const`」遠比事後補救輕鬆得多。
2. **位元常數性（bitwise constness）與邏輯常數性（logical constness）**：C++ 編譯器檢查的是位元常數性（不改動任何非 `mutable` 成員位元）。但如果你的 `const` 函式需要在執行緒安全讀取時鎖上 `std::mutex`，或是延遲計算並快取昂貴結果（lazy caching），可以將該內部輔助欄位標記為 `mutable`（注意：在多執行緒環境下，標記 `mutable` 的快取欄位仍須搭配 `std::mutex` 或 `std::atomic` 確保無資料競爭，遵守 Herb Sutter 強調的「`const` 意味著執行緒安全讀取」原則）。另外，如果成員是指標 `T* ptr`，在 `const` 函式中 `ptr` 本身不可重指，但 `*ptr` 仍可被改寫——這是位元常數性的盲點，設計類別時需特別當心。
3. **原書小勘誤**：
   - 原書 `Listing 9.26` 的標題誤印為 `"Listing 9.26 Marking the method static to prevent modifying state"`，其中的 **`static`** 顯然是受到下一節 Mistake 71 影響的筆誤，正確應為 **`const`**。
   - 原書 `Solution` 正文寫道 `"The code in listing 9.26 modifies the getAge method and emits an error message, due to the inadvertent modification code."`，實際上 `Listing 9.26` 展示的是**已移除 `++age;` 後可順利編譯的版本**（編譯錯誤發生在移除 `++age;` 之前，詳見本篇 §4.4 第 3 項實測）。
   - `Listing 9.25` 與 `Listing 9.26` 省略了 `#include <iostream>` 與 `#include <string>`（本機範例已補齊）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 常數成員函式（const member function） | 在參數列表後加上 `const` 的成員函式，其隱含 `this` 指標為 `const T* const`，編譯期禁止修改非 `mutable` 成員 |
| 直接存取子（accessor） | 直接回傳物件內部狀態變數而不修改狀態的成員函式 |
| 計算型存取子（computing accessor） | 不修改物件狀態、但需依據成員變數進行計算後再回傳結果的查詢方法 |
| 常數正確性（const-correctness） | 在整個程式庫中一致使用 `const` 修飾唯讀參數、回傳值與成員函式，讓編譯器協助驗證不變性 |
| 邏輯常數性（logical constness） | 物件對外可觀察狀態保持不變，但內部可能為了快取或同步而改動標記為 `mutable` 的輔助成員 |

---

## 6. 重點整理

**原書 Recommendations**
- 所有不會修改物件狀態的成員函式一律標記為 `const`，以防止無意間竄改實例變數；這個習慣的撰寫成本極低，但換來的編譯期安全性遠超其成本。

**筆者實務補充**
- 在函式宣告與定義兩處都必須一致寫上尾端 `const`（因為 `const` 屬於函式簽章的一部分），並且別忘了 `const` 正確性是會往呼叫端傳染的——從類別設計第一天就養成「先加 `const`，確定要改狀態才拿掉」的習慣。
- 類別內若含有指標成員，切記 `const` 成員函式只保證不重指指標本身，不自動阻止透過指標修改所指資料。

- **See also**：
  - [Mistake 51：Writing nonessential accessors](../ch08/m051-writing-nonessential-accessors.md)（在幫存取子加 `const` 之前，先檢視這個存取子本身是否必要）
  - [Mistake 73：Incorrectly returning strings from accessor methods](m073-incorrectly-returning-strings-from-accessor-methods.md)（`const` 成員函式搭配回傳 `const std::string&` 才算完整保護）
  - [Mistake 86：Incorrect use of parameter types](../ch11/m086-incorrect-use-of-parameter-types.md)（以 `const&` 傳遞參數時，只允許呼叫類別的 `const` 成員函式）
- **所以呢**：幫不改狀態的成員函式加上 `const`，讓編譯器保證它只讀不寫；但如果一個成員函式**連任何實例變數都完全不需要存取**呢？下一篇 Mistake 71 要看的正是如何用 `static` 把它標記為類別方法。
